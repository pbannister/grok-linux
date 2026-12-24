#include "apply/intent_apply.h"

#include "apply/action_executor.h"
#include "apply/intent_lock.h"
#include "apply/intent_secrets.h"
#include "check/constraint_check.h"
#include "check/intent_check.h"
#include "util/clock.h"
#include "util/json.h"

#include <csignal>
#include <set>
#include <string>
#include <vector>

namespace intent {

namespace {

volatile std::sig_atomic_t g_is_interrupted = 0;

void handle_apply_signal(int) {
    g_is_interrupted = 1;
}

std::string json_string_field(const json_value_o& o_object, const std::string& s_key) {
    const json_value_o* p_value = json_object_get(o_object, s_key);
    if (nullptr == p_value || json_value_o::kind_e::string_value != p_value->kind) {
        return std::string();
    }
    return p_value->string_data;
}

bool resolve_secret_references(const std::vector<action_o>& list_actions,
                               const std::string& s_secrets_file,
                               const intent_manifest_o& o_manifest, bool is_allow_insecure,
                               std::vector<action_o>& list_resolved, std::string& s_error) {
    bool has_reference = false;
    for (const action_o& o_action : list_actions) {
        if (std::string::npos == o_action.s_content.find("{{secret:")) {
            continue;
        }
        if (!o_action.is_secret_bearing) {
            s_error = "secret reference in non-secret-bearing action: " + o_action.s_id;
            return false;
        }
        has_reference = true;
    }
    list_resolved = list_actions;
    if (!has_reference) {
        return true;
    }
    if (s_secrets_file.empty()) {
        s_error = "secret reference requires --secrets-file";
        return false;
    }
    const intent_secrets_values_o o_values =
        intent_secrets_load_values(s_secrets_file, o_manifest, is_allow_insecure);
    if (!o_values.is_ok) {
        s_error = o_values.s_error;
        return false;
    }
    for (action_o& o_action : list_resolved) {
        if (std::string::npos == o_action.s_content.find("{{secret:")) {
            continue;
        }
        std::string s_content = o_action.s_content;
        size_t i_position = 0;
        while (std::string::npos !=
               (i_position = s_content.find("{{secret:", i_position))) {
            const size_t i_end = s_content.find("}}", i_position + 9);
            if (std::string::npos == i_end) {
                s_error = "malformed secret reference in action: " + o_action.s_id;
                return false;
            }
            const std::string s_id =
                s_content.substr(i_position + 9, i_end - (i_position + 9));
            const auto o_iter = o_values.map_values.find(s_id);
            if (s_id.empty() || o_values.map_values.end() == o_iter ||
                o_iter->second.empty()) {
                s_error = "missing secret value for action " + o_action.s_id + ": " + s_id;
                return false;
            }
            s_content.replace(i_position, i_end + 2 - i_position, o_iter->second);
            i_position += o_iter->second.size();
        }
        o_action.s_content = s_content;
    }
    return true;
}

void collect_post_check_failures(const json_value_o& o_check_report,
                                 std::vector<std::string>& list_failures) {
    const json_value_o* p_results = json_object_get(o_check_report, "results");
    if (nullptr != p_results && json_value_o::kind_e::array_value == p_results->kind &&
        p_results->array_data) {
        for (const json_value_o& o_result : p_results->array_data->items) {
            if ("FAIL" != json_string_field(o_result, "status")) {
                continue;
            }
            list_failures.push_back("ability " + json_string_field(o_result, "intent") + "/" +
                                    json_string_field(o_result, "ability") + ": FAIL");
        }
    }
    const json_value_o* p_constraints = json_object_get(o_check_report, "constraints");
    if (nullptr != p_constraints && json_value_o::kind_e::array_value == p_constraints->kind &&
        p_constraints->array_data) {
        for (const json_value_o& o_constraint : p_constraints->array_data->items) {
            if ("FAIL" != json_string_field(o_constraint, "status")) {
                continue;
            }
            list_failures.push_back("constraint " + json_string_field(o_constraint, "constraint") +
                                    ": FAIL " + json_string_field(o_constraint, "evidence"));
        }
    }
}

bool has_required_secrets(const intent_manifest_o& o_manifest) {
    for (const intent_secret_o& o_secret : o_manifest.list_secrets) {
        if (o_secret.is_required) {
            return true;
        }
    }
    return false;
}

bool read_resume_completed(const std::string& s_path, const intent_manifest_o& o_manifest,
                           const std::string& s_manifest_checksum, const std::string& s_plan_digest,
                           const std::vector<action_o>& list_actions,
                           std::set<std::string>& set_completed, std::string& s_error) {
    const intent_report_read_o o_read = intent_report_read_file(s_path);
    if (!o_read.is_ok) {
        s_error = o_read.s_error;
        return false;
    }
    if (json_value_o::kind_e::object_value != o_read.json.kind || !o_read.json.object_data) {
        s_error = "report must be a JSON object";
        return false;
    }
    const auto get_string = [&](const std::string& s_key, std::string& s_value) -> bool {
        const json_value_o* p_value = json_object_get(o_read.json, s_key);
        if (nullptr == p_value || json_value_o::kind_e::string_value != p_value->kind) {
            s_error = "report missing string field: " + s_key;
            return false;
        }
        s_value = p_value->string_data;
        return true;
    };
    std::string s_schema;
    std::string s_mode;
    std::string s_report_checksum;
    std::string s_report_plan;
    std::string s_report_host;
    if (!get_string("schema", s_schema) || !get_string("mode", s_mode) ||
        !get_string("manifest_checksum", s_report_checksum) ||
        !get_string("plan_digest", s_report_plan) || !get_string("host", s_report_host)) {
        return false;
    }
    if ("intent-report/v1" != s_schema) {
        s_error = "unsupported report schema: " + s_schema;
        return false;
    }
    if ("apply" != s_mode) {
        s_error = "report has invalid mode for resume: " + s_mode;
        return false;
    }
    if (s_report_checksum != s_manifest_checksum || s_report_plan != s_plan_digest ||
        s_report_host != o_manifest.s_host) {
        s_error = "report does not match the current manifest, plan, or host";
        return false;
    }
    const json_value_o* p_in_progress = json_object_get(o_read.json, "in_progress_action_id");
    if (nullptr != p_in_progress && json_value_o::kind_e::string_value == p_in_progress->kind &&
        !p_in_progress->string_data.empty()) {
        s_error = "report has an in-progress action requiring review: " +
                  p_in_progress->string_data;
        return false;
    }
    const json_value_o* p_completed = json_object_get(o_read.json, "completed_action_ids");
    if (nullptr == p_completed || json_value_o::kind_e::array_value != p_completed->kind ||
        !p_completed->array_data) {
        s_error = "report is missing completed_action_ids";
        return false;
    }
    std::set<std::string> set_known;
    for (const action_o& o_action : list_actions) {
        set_known.insert(o_action.s_id);
    }
    for (const json_value_o& o_item : p_completed->array_data->items) {
        if (json_value_o::kind_e::string_value != o_item.kind ||
            !set_known.count(o_item.string_data)) {
            s_error = "report contains unknown completed action id";
            return false;
        }
        set_completed.insert(o_item.string_data);
    }
    return true;
}

} // namespace

intent_apply_result_o intent_apply_dry_run(const intent_manifest_o& o_manifest,
                                           const std::string& s_manifest_checksum,
                                           const std::string& s_plan_digest,
                                           const std::vector<action_o>& list_actions) {
    intent_apply_result_o o_result;
    o_result.report.s_schema = "intent-report/v1";
    o_result.report.s_mode = "dry-run";
    o_result.report.s_manifest_checksum = s_manifest_checksum;
    o_result.report.s_plan_digest = s_plan_digest;
    o_result.report.s_host = o_manifest.s_host;
    o_result.report.s_status = "dry-run";
    o_result.report.s_lock_identity = "dry-run";
    o_result.report.s_started_at = clock_utc_timestamp();
    o_result.report.s_finished_at = o_result.report.s_started_at;
    o_result.report.list_actions = list_actions;
    for (const action_o& o_action : list_actions) {
        const action_executor_result_o o_execution = action_executor_run(o_action, true);
        if (!o_execution.is_ok) {
            o_result.is_ok = false;
            o_result.s_error = o_execution.s_message;
            o_result.i_exit_code = 4;
            return o_result;
        }
        o_result.report.list_completed_action_ids.push_back(o_action.s_id);
    }
    o_result.is_ok = true;
    o_result.i_exit_code = 0;
    return o_result;
}

intent_apply_result_o intent_apply_run(const intent_manifest_o& o_manifest,
                                       const std::string& s_manifest_checksum,
                                       const std::string& s_plan_digest,
                                       const std::vector<action_o>& list_actions,
                                       const intent_apply_options_o& o_options) {
    intent_apply_result_o o_result;
    o_result.report.s_schema = "intent-report/v1";
    o_result.report.s_mode = "apply";
    o_result.report.s_manifest_checksum = s_manifest_checksum;
    o_result.report.s_plan_digest = s_plan_digest;
    o_result.report.s_host = o_manifest.s_host;
    o_result.report.s_started_at = clock_utc_timestamp();
    o_result.report.list_actions = list_actions;

    if (!o_options.is_yes && !o_options.is_resume && !o_options.is_dry_run) {
        o_result.s_error = "confirmation required; pass --yes or confirm interactively";
        o_result.i_exit_code = 2;
        return o_result;
    }

    const constraint_eval_o o_constraints =
        constraint_check_evaluate(o_manifest, o_options.s_today, o_options.s_host_root);
    if (!o_constraints.is_ok) {
        for (const constraint_result_o& o_constraint : o_constraints.list_results) {
            if ("FAIL" == o_constraint.s_status) {
                o_result.s_error = o_constraint.s_evidence;
                break;
            }
        }
        if (o_result.s_error.empty()) {
            o_result.s_error = "required constraint check failed";
        }
        o_result.i_exit_code = 1;
        return o_result;
    }

    if (has_required_secrets(o_manifest) || !o_options.s_secrets_file.empty()) {
        if (o_options.s_secrets_file.empty()) {
            o_result.s_error = "required secrets file not provided";
            o_result.i_exit_code = 1;
            return o_result;
        }
        const intent_secrets_result_o o_secrets = intent_secrets_check_file(
            o_options.s_secrets_file, o_manifest, o_options.is_allow_insecure_secrets);
        if (!o_secrets.is_valid) {
            o_result.s_error = "secrets check failed";
            o_result.i_exit_code = 1;
            return o_result;
        }
    }

    std::set<std::string> set_completed;
    if (o_options.is_resume) {
        if (o_options.s_resume_report.empty()) {
            o_result.s_error = "resume requires a report path";
            o_result.i_exit_code = 2;
            return o_result;
        }
        if (!read_resume_completed(o_options.s_resume_report, o_manifest, s_manifest_checksum,
                                   s_plan_digest, list_actions, set_completed, o_result.s_error)) {
            o_result.i_exit_code = 2;
            return o_result;
        }
    }

    std::vector<action_o> list_resolved_actions;
    if (!resolve_secret_references(list_actions, o_options.s_secrets_file, o_manifest,
                                   o_options.is_allow_insecure_secrets, list_resolved_actions,
                                   o_result.s_error)) {
        o_result.i_exit_code = 2;
        return o_result;
    }
    g_is_interrupted = 0;
    std::signal(SIGINT, handle_apply_signal);
    std::signal(SIGTERM, handle_apply_signal);

    const std::string s_report_path =
        !o_options.s_report_path.empty()
            ? o_options.s_report_path
            : (!o_options.s_resume_report.empty() ? o_options.s_resume_report : std::string());
    const intent_report_path_o o_report_path =
        intent_report_resolve_path(s_report_path, o_result.report.s_started_at);
    if (!o_report_path.is_ok) {
        o_result.s_error = o_report_path.s_error;
        o_result.i_exit_code = 4;
        return o_result;
    }

    const intent_lock_result_o o_lock = intent_lock_acquire();
    if (!o_lock.is_ok) {
        o_result.s_error = o_lock.s_error;
        o_result.i_exit_code = 4;
        return o_result;
    }
    o_result.report.s_lock_identity = o_lock.s_identity;

    std::set<std::string> set_failed;
    std::string s_failure_reason;
    const auto refresh_pending = [&]() {
        o_result.report.list_pending_action_ids.clear();
        for (const action_o& o_action : list_actions) {
            if (!set_completed.count(o_action.s_id) && !set_failed.count(o_action.s_id)) {
                o_result.report.list_pending_action_ids.push_back(o_action.s_id);
            }
        }
    };
    const auto write_progress = [&]() -> bool {
        const intent_report_write_o o_write =
            intent_report_write_file(o_report_path.s_path, o_result.report);
        if (!o_write.is_ok) {
            o_result.s_error = o_write.s_error;
            return false;
        }
        return true;
    };

    for (const action_o& o_action : list_actions) {
        if (set_completed.count(o_action.s_id)) {
            o_result.report.list_completed_action_ids.push_back(o_action.s_id);
        }
    }
    refresh_pending();
    o_result.report.s_status = "in-progress";
    if (!write_progress()) {
        intent_lock_release(o_lock.s_path);
        o_result.i_exit_code = 4;
        return o_result;
    }
    o_result.s_report_path = o_report_path.s_path;

    for (size_t i_index = 0; i_index < list_actions.size(); ++i_index) {
        const action_o& o_action = list_actions[i_index];
        const action_o& o_execution_action = list_resolved_actions[i_index];
        if (g_is_interrupted) {
            break;
        }
        if (set_completed.count(o_action.s_id)) {
            continue;
        }
        if (o_action.is_already_satisfied) {
            o_result.report.list_completed_action_ids.push_back(o_action.s_id);
            set_completed.insert(o_action.s_id);
            refresh_pending();
            if (!write_progress()) {
                intent_lock_release(o_lock.s_path);
                o_result.i_exit_code = 4;
                return o_result;
            }
            continue;
        }
        o_result.report.s_in_progress_action_id = o_action.s_id;
        if (!write_progress()) {
            intent_lock_release(o_lock.s_path);
            o_result.i_exit_code = 4;
            return o_result;
        }
        action_executor_options_o o_executor_options;
        o_executor_options.is_dry_run = false;
        o_executor_options.s_host_root = o_options.s_host_root;
        const action_executor_result_o o_execution =
            action_executor_run_with_options(o_execution_action, o_executor_options);
        if (g_is_interrupted) {
            break;
        }
        o_result.report.s_in_progress_action_id.clear();
        if (o_execution.is_ok) {
            o_result.report.list_completed_action_ids.push_back(o_action.s_id);
            set_completed.insert(o_action.s_id);
        } else {
            set_failed.insert(o_action.s_id);
            s_failure_reason = o_execution.s_message;
            o_result.report.list_failed_actions.push_back({o_action.s_id, s_failure_reason});
        }
        refresh_pending();
        if (!write_progress()) {
            intent_lock_release(o_lock.s_path);
            o_result.i_exit_code = 4;
            return o_result;
        }
        if (!o_execution.is_ok) {
            break;
        }
    }
    const bool is_interrupted = 0 != g_is_interrupted;
    bool is_post_check_ok = true;
    if (!is_interrupted && o_result.report.list_failed_actions.empty() &&
        o_result.report.list_pending_action_ids.empty()) {
        const intent_check_result_o o_post_check =
            intent_check_run(o_manifest, s_manifest_checksum, o_options.s_today,
                             o_options.s_host_root);
        o_result.report.s_post_apply_check_status = o_post_check.s_status;
        collect_post_check_failures(o_post_check.report,
                                    o_result.report.list_post_apply_check_failures);
        is_post_check_ok = o_post_check.is_ok;
        if (!is_post_check_ok) {
            s_failure_reason = "post-apply check failed";
        }
    }
    o_result.report.s_finished_at = clock_utc_timestamp();
    const bool is_success = !is_interrupted && o_result.report.list_failed_actions.empty() &&
                            o_result.report.list_pending_action_ids.empty() && is_post_check_ok;
    if (is_interrupted) {
        o_result.report.s_status = "interrupted";
        if (s_failure_reason.empty()) {
            s_failure_reason = "apply interrupted";
        }
    } else {
        o_result.report.s_status = is_success ? "success" : "failed";
    }
    const intent_report_write_o o_write =
        intent_report_write_file(o_report_path.s_path, o_result.report);
    intent_lock_release(o_lock.s_path);
    if (!o_write.is_ok) {
        o_result.s_error = o_write.s_error;
        o_result.i_exit_code = 4;
        return o_result;
    }
    o_result.s_report_path = o_report_path.s_path;
    o_result.is_ok = is_success;
    o_result.i_exit_code = is_success ? 0 : 4;
    if (!is_success) {
        o_result.s_error = s_failure_reason;
    }
    return o_result;
}

} // namespace intent
