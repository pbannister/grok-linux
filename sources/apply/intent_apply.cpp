#include "apply/intent_apply.h"

#include "apply/action_executor.h"

namespace intent {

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
    o_result.report.list_actions = list_actions;
    for (const action_o& o_action : list_actions) {
        const action_executor_result_o o_execution = action_executor_run(o_action, true);
        if (!o_execution.is_ok) {
            o_result.is_ok = false;
            o_result.s_error = o_execution.s_message;
            return o_result;
        }
    }
    o_result.is_ok = true;
    return o_result;
}

} // namespace intent
