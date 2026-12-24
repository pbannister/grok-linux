#ifndef INTENT_APPLY_INTENT_REPORT_H
#define INTENT_APPLY_INTENT_REPORT_H

#include "apply/action.h"

#include <string>
#include <utility>
#include <vector>

namespace intent {

struct intent_report_o {
    std::string s_schema = "intent-report/v1";
    std::string s_mode;
    std::string s_manifest_checksum;
    std::string s_plan_digest;
    std::string s_host;
    std::string s_status;
    std::string s_lock_identity;
    std::string s_started_at;
    std::string s_finished_at;
    std::string s_in_progress_action_id;
    std::string s_post_apply_check_status;
    std::vector<std::string> list_post_apply_check_failures;
    std::vector<action_o> list_actions;
    std::vector<std::string> list_completed_action_ids;
    std::vector<std::string> list_pending_action_ids;
    std::vector<std::pair<std::string, std::string>> list_failed_actions;
};

json_value_o intent_report_to_json(const intent_report_o& o_report);
std::string intent_report_default_directory();

struct intent_report_path_o {
    bool is_ok = false;
    std::string s_path;
    std::string s_error;
};

intent_report_path_o intent_report_resolve_path(const std::string& s_explicit_path,
                                                const std::string& s_timestamp);
struct intent_report_write_o {
    bool is_ok = false;
    std::string s_error;
};
intent_report_write_o intent_report_write_file(const std::string& s_path,
                                               const intent_report_o& o_report);
struct intent_report_read_o {
    bool is_ok = false;
    json_value_o json;
    std::string s_error;
};
intent_report_read_o intent_report_read_file(const std::string& s_path);

} // namespace intent

#endif // INTENT_APPLY_INTENT_REPORT_H
