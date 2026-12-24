#include "apply/intent_report.h"

#include "util/file_system.h"
#include "util/json.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace intent {

namespace {

std::string sanitized_timestamp(const std::string& s_timestamp) {
    std::string s_result = s_timestamp;
    for (char& c_value : s_result) {
        if (':' == c_value || '/' == c_value) {
            c_value = '-';
        }
    }
    return s_result;
}

bool is_symlink(const std::string& s_path) {
    struct stat o_stat{};
    return 0 == ::lstat(s_path.c_str(), &o_stat) && S_ISLNK(o_stat.st_mode);
}

bool check_and_create_parent(const std::string& s_path, std::string& s_error) {
    const size_t i_slash = s_path.find_last_of('/');
    if (std::string::npos == i_slash || 0 == i_slash) {
        return true;
    }
    const std::string s_directory = s_path.substr(0, i_slash);
    std::string s_prefix;
    size_t i_start = 0;
    if ('/' == s_directory.front()) {
        s_prefix = "/";
        i_start = 1;
    }
    while (i_start <= s_directory.size()) {
        const size_t i_end = s_directory.find('/', i_start);
        const std::string s_component = std::string::npos == i_end
                                            ? s_directory.substr(i_start)
                                            : s_directory.substr(i_start, i_end - i_start);
        if (!s_component.empty()) {
            if (!s_prefix.empty() && '/' != s_prefix.back()) {
                s_prefix += '/';
            }
            s_prefix += s_component;
            struct stat o_stat{};
            if (0 == ::lstat(s_prefix.c_str(), &o_stat)) {
                if (S_ISLNK(o_stat.st_mode)) {
                    s_error = "refusing symlink parent component: " + s_prefix;
                    return false;
                }
                if (!S_ISDIR(o_stat.st_mode)) {
                    s_error = "parent component is not a directory: " + s_prefix;
                    return false;
                }
            } else if (0 != ::mkdir(s_prefix.c_str(), 0700)) {
                s_error = "cannot create report directory: " + s_prefix;
                return false;
            }
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
    return true;
}

void apply_sudo_ownership(const std::string& s_path) {
    if (0 != ::geteuid()) {
        return;
    }
    const char* p_uid = std::getenv("SUDO_UID");
    const char* p_gid = std::getenv("SUDO_GID");
    if (nullptr == p_uid || nullptr == p_gid) {
        return;
    }
    const uid_t u_uid = static_cast<uid_t>(std::strtoul(p_uid, nullptr, 10));
    const gid_t g_gid = static_cast<gid_t>(std::strtoul(p_gid, nullptr, 10));
    const int i_result = ::chown(s_path.c_str(), u_uid, g_gid);
    (void)i_result;
}

} // namespace

json_value_o intent_report_to_json(const intent_report_o& o_report) {
    json_value_o o_result = json_make_object();
    json_object_set(o_result, "schema", json_make_string(o_report.s_schema));
    json_object_set(o_result, "mode", json_make_string(o_report.s_mode));
    json_object_set(o_result, "manifest_checksum", json_make_string(o_report.s_manifest_checksum));
    json_object_set(o_result, "plan_digest", json_make_string(o_report.s_plan_digest));
    json_object_set(o_result, "host", json_make_string(o_report.s_host));
    json_object_set(o_result, "status", json_make_string(o_report.s_status));
    json_object_set(o_result, "lock_identity", json_make_string(o_report.s_lock_identity));
    json_object_set(o_result, "started_at", json_make_string(o_report.s_started_at));
    json_object_set(o_result, "finished_at", json_make_string(o_report.s_finished_at));
    if (!o_report.s_in_progress_action_id.empty()) {
        json_object_set(o_result, "in_progress_action_id",
                        json_make_string(o_report.s_in_progress_action_id));
    }
    if (!o_report.s_post_apply_check_status.empty()) {
        json_value_o o_post_check = json_make_object();
        json_object_set(o_post_check, "status",
                        json_make_string(o_report.s_post_apply_check_status));
        json_value_o o_failures = json_make_array();
        for (const std::string& s_failure : o_report.list_post_apply_check_failures) {
            json_array_push(o_failures, json_make_string(s_failure));
        }
        json_object_set(o_post_check, "failures", std::move(o_failures));
        json_object_set(o_result, "post_apply_check", std::move(o_post_check));
    }
    json_value_o o_actions = json_make_array();
    for (const action_o& o_action : o_report.list_actions) {
        json_array_push(o_actions, action_to_json(o_action));
    }
    json_object_set(o_result, "actions", std::move(o_actions));
    json_value_o o_completed = json_make_array();
    for (const std::string& s_id : o_report.list_completed_action_ids) {
        json_array_push(o_completed, json_make_string(s_id));
    }
    json_object_set(o_result, "completed_action_ids", std::move(o_completed));
    json_value_o o_pending = json_make_array();
    for (const std::string& s_id : o_report.list_pending_action_ids) {
        json_array_push(o_pending, json_make_string(s_id));
    }
    json_object_set(o_result, "pending_action_ids", std::move(o_pending));
    json_value_o o_failed = json_make_array();
    for (const auto& o_failure : o_report.list_failed_actions) {
        json_value_o o_entry = json_make_object();
        json_object_set(o_entry, "id", json_make_string(o_failure.first));
        json_object_set(o_entry, "reason", json_make_string(o_failure.second));
        json_array_push(o_failed, std::move(o_entry));
    }
    json_object_set(o_result, "failed_actions", std::move(o_failed));
    return o_result;
}

std::string intent_report_default_directory() {
    const char* p_xdg = std::getenv("XDG_STATE_HOME");
    if (nullptr != p_xdg && '\0' != p_xdg[0]) {
        return std::string(p_xdg) + "/intent/reports";
    }
    const char* p_home = std::getenv("HOME");
    if (nullptr != p_home && '\0' != p_home[0]) {
        return std::string(p_home) + "/.local/state/intent/reports";
    }
    return "intent-reports";
}

intent_report_path_o intent_report_resolve_path(const std::string& s_explicit_path,
                                                const std::string& s_timestamp) {
    intent_report_path_o o_result;
    if (!s_explicit_path.empty()) {
        o_result.s_path = s_explicit_path;
    } else {
        o_result.s_path = intent_report_default_directory() + "/apply-" +
                          std::to_string(static_cast<long long>(::getpid())) + "-" +
                          sanitized_timestamp(s_timestamp) + ".json";
    }
    if (!check_and_create_parent(o_result.s_path, o_result.s_error)) {
        return o_result;
    }
    if (is_symlink(o_result.s_path)) {
        o_result.s_error = "refusing symlink report target";
        return o_result;
    }
    o_result.is_ok = true;
    return o_result;
}

intent_report_write_o intent_report_write_file(const std::string& s_path,
                                               const intent_report_o& o_report) {
    intent_report_write_o o_result;
    if (is_symlink(s_path)) {
        o_result.s_error = "refusing symlink report target";
        return o_result;
    }
    if (!check_and_create_parent(s_path, o_result.s_error)) {
        return o_result;
    }
    const file_write_result_o o_write = file_system_write_text_atomic(
        s_path, json_write_canonical(intent_report_to_json(o_report)), 0600);
    if (!o_write.is_ok) {
        o_result.s_error = "cannot write report: " + o_write.error.message();
        return o_result;
    }
    apply_sudo_ownership(s_path);
    o_result.is_ok = true;
    return o_result;
}

intent_report_read_o intent_report_read_file(const std::string& s_path) {
    intent_report_read_o o_result;
    const file_read_result_o o_read = file_system_read_text(s_path);
    if (!o_read.is_ok) {
        o_result.s_error = "cannot read report: " + s_path;
        return o_result;
    }
    const json_parse_result_o o_parse = json_parse(o_read.s_content);
    if (!o_parse.is_ok) {
        o_result.s_error = "malformed report JSON: " + o_parse.s_error;
        return o_result;
    }
    o_result.json = o_parse.value;
    o_result.is_ok = true;
    return o_result;
}

} // namespace intent
