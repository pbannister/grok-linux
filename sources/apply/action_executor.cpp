#include "apply/action_executor.h"

#include <string>

namespace intent {

action_executor_result_o action_executor_run(const action_o& o_action, bool is_dry_run) {
    action_executor_result_o o_result;
    if (!action_is_known_type(o_action.s_type)) {
        o_result.is_ok = false;
        o_result.s_message = "unsupported action type: " + o_action.s_type;
        return o_result;
    }
    if (is_dry_run) {
        o_result.is_ok = true;
        o_result.s_message = "dry-run: " + o_action.s_type + " " + o_action.s_target;
        return o_result;
    }
    o_result.is_ok = false;
    o_result.s_message = "mutation is not implemented in the vertical slice";
    return o_result;
}

} // namespace intent
