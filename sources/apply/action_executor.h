#ifndef INTENT_APPLY_ACTION_EXECUTOR_H
#define INTENT_APPLY_ACTION_EXECUTOR_H

#include "apply/action.h"

#include <string>

namespace intent {

struct action_executor_result_o {
    bool is_ok = false;
    std::string s_message;
};

struct action_executor_options_o {
    bool is_dry_run = false;
    std::string s_host_root = "/";
};

action_executor_result_o action_executor_run(const action_o& o_action, bool is_dry_run);
action_executor_result_o
action_executor_run_with_options(const action_o& o_action,
                                 const action_executor_options_o& o_options);

} // namespace intent

#endif // INTENT_APPLY_ACTION_EXECUTOR_H
