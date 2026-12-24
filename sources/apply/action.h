#ifndef INTENT_APPLY_ACTION_H
#define INTENT_APPLY_ACTION_H

#include "util/json.h"

#include <string>
#include <vector>

namespace intent {

struct action_o {
    std::string s_id;
    std::string s_intent;
    std::string s_ability;
    std::string s_type;
    std::string s_target;
    std::string s_provider;
    std::string s_reason;
    std::string s_scope;
    std::string s_content;
    unsigned int u_mode = 0644;
    std::string s_allowed_root;
    bool is_replace = false;
    bool is_secret_bearing = false;
    bool is_already_satisfied = false;
    std::vector<json_value_o> list_checks;
};

json_value_o action_to_json(const action_o& o_action);
bool action_is_known_type(const std::string& s_type);

} // namespace intent

#endif // INTENT_APPLY_ACTION_H
