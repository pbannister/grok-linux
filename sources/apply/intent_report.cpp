#include "apply/intent_report.h"

namespace intent {

json_value_o intent_report_to_json(const intent_report_o& o_report) {
    json_value_o o_result = json_make_object();
    json_object_set(o_result, "schema", json_make_string(o_report.s_schema));
    json_object_set(o_result, "mode", json_make_string(o_report.s_mode));
    json_object_set(o_result, "manifest_checksum", json_make_string(o_report.s_manifest_checksum));
    json_object_set(o_result, "plan_digest", json_make_string(o_report.s_plan_digest));
    json_object_set(o_result, "host", json_make_string(o_report.s_host));
    json_object_set(o_result, "status", json_make_string(o_report.s_status));
    json_value_o o_actions = json_make_array();
    for (const action_o& o_action : o_report.list_actions) {
        json_array_push(o_actions, action_to_json(o_action));
    }
    json_object_set(o_result, "actions", std::move(o_actions));
    return o_result;
}

} // namespace intent
