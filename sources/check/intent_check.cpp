#include "check/intent_check.h"

#include "check/constraint_check.h"
#include "check/probe_runner.h"
#include "util/clock.h"

#include <string>
#include <vector>

namespace intent {

intent_check_result_o intent_check_run(const intent_manifest_o& o_manifest,
                                       const std::string& s_manifest_checksum,
                                       const std::string& s_today, const std::string& s_host_root) {
    intent_check_result_o o_result;
    json_value_o o_results = json_make_array();
    bool has_required_failure = false;
    bool has_optional_failure = false;
    bool has_unknown = false;
    bool has_warn = false;
    for (const intent_entry_o& o_entry : o_manifest.list_intents) {
        for (const intent_ability_o& o_ability : o_entry.list_abilities) {
            json_value_o o_ability_result = json_make_object();
            json_value_o o_checks = json_make_array();
            std::string s_ability_status = "PASS";
            if (o_ability.list_checks.empty()) {
                s_ability_status = "UNKNOWN";
                has_unknown = true;
            }
            for (const json_value_o& o_check : o_ability.list_checks) {
                const probe_result_o o_probe = probe_runner_run(o_check, s_today, s_host_root);
                json_value_o o_check_result = json_make_object();
                const json_value_o* p_type = json_object_get(o_check, "type");
                json_object_set(
                    o_check_result, "type",
                    json_make_string(nullptr != p_type &&
                                             json_value_o::kind_e::string_value == p_type->kind
                                         ? p_type->string_data
                                         : "unknown"));
                json_object_set(o_check_result, "status", json_make_string(o_probe.s_status));
                json_object_set(o_check_result, "evidence", json_make_string(o_probe.s_evidence));
                json_object_set(o_check_result, "argv", o_probe.command);
                json_object_set(o_check_result, "timestamp", json_make_string(o_probe.s_timestamp));
                json_array_push(o_checks, std::move(o_check_result));
                if ("FAIL" == o_probe.s_status) {
                    s_ability_status = "FAIL";
                    if (o_entry.is_required) {
                        has_required_failure = true;
                    } else {
                        has_optional_failure = true;
                    }
                } else if ("UNKNOWN" == o_probe.s_status && "FAIL" != s_ability_status) {
                    s_ability_status = "UNKNOWN";
                    has_unknown = true;
                } else if ("WARN" == o_probe.s_status && "PASS" == s_ability_status) {
                    s_ability_status = "WARN";
                    has_warn = true;
                }
            }
            json_object_set(o_ability_result, "intent", json_make_string(o_entry.s_id));
            json_object_set(o_ability_result, "ability", json_make_string(o_ability.s_id));
            json_object_set(o_ability_result, "required", json_make_bool(o_entry.is_required));
            json_object_set(o_ability_result, "status", json_make_string(s_ability_status));
            json_object_set(o_ability_result, "checks", std::move(o_checks));
            json_array_push(o_results, std::move(o_ability_result));
        }
    }
    o_result.has_failure = has_required_failure;
    o_result.is_ok = !has_required_failure;
    const constraint_eval_o o_constraints =
        constraint_check_evaluate(o_manifest, s_today, s_host_root);
    if (!o_constraints.is_ok) {
        has_required_failure = true;
    }
    json_value_o o_constraint_results = json_make_array();
    for (const constraint_result_o& o_constraint : o_constraints.list_results) {
        json_value_o o_entry = json_make_object();
        json_object_set(o_entry, "constraint", json_make_string(o_constraint.s_constraint));
        json_object_set(o_entry, "status", json_make_string(o_constraint.s_status));
        json_object_set(o_entry, "evidence", json_make_string(o_constraint.s_evidence));
        json_array_push(o_constraint_results, std::move(o_entry));
        if ("FAIL" == o_constraint.s_status) {
            has_required_failure = true;
        } else if ("WARN" == o_constraint.s_status) {
            has_warn = true;
        }
    }
    o_result.has_failure = has_required_failure;
    o_result.is_ok = !has_required_failure;
    if (has_required_failure) {
        o_result.s_status = "FAIL";
    } else if (has_optional_failure || has_warn) {
        o_result.s_status = "WARN";
    } else if (has_unknown) {
        o_result.s_status = "UNKNOWN";
    } else {
        o_result.s_status = "PASS";
    }
    json_value_o o_report = json_make_object();
    json_object_set(o_report, "schema", json_make_string("intent-check/v1"));
    json_object_set(o_report, "manifest_checksum", json_make_string(s_manifest_checksum));
    json_object_set(
        o_report, "checked_at",
        json_make_string(s_today.empty() ? clock_utc_timestamp() : s_today + "T00:00:00Z"));
    json_object_set(o_report, "status", json_make_string(o_result.s_status));
    json_object_set(o_report, "results", std::move(o_results));
    json_object_set(o_report, "constraints", std::move(o_constraint_results));
    o_result.report = std::move(o_report);
    return o_result;
}

} // namespace intent
