#include "apply/action.h"

namespace intent {

json_value_o action_to_json(const action_o& o_action) {
    json_value_o o_result = json_make_object();
    json_object_set(o_result, "id", json_make_string(o_action.s_id));
    json_object_set(o_result, "intent", json_make_string(o_action.s_intent));
    json_object_set(o_result, "ability", json_make_string(o_action.s_ability));
    json_object_set(o_result, "type", json_make_string(o_action.s_type));
    json_object_set(o_result, "target", json_make_string(o_action.s_target));
    json_object_set(o_result, "provider", json_make_string(o_action.s_provider));
    json_object_set(o_result, "reason", json_make_string(o_action.s_reason));
    json_object_set(o_result, "already_satisfied", json_make_bool(o_action.is_already_satisfied));
    json_value_o o_checks = json_make_array();
    for (const json_value_o& o_check : o_action.list_checks) {
        json_array_push(o_checks, o_check);
    }
    json_object_set(o_result, "checks", std::move(o_checks));
    return o_result;
}

bool action_is_known_type(const std::string& s_type) {
    return "package-install" == s_type || "package-remove" == s_type ||
           "service-enable" == s_type || "service-disable" == s_type ||
           "service-restart" == s_type || "file-template" == s_type || "setting" == s_type ||
           "manual" == s_type;
}

} // namespace intent
