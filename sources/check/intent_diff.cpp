#include "check/intent_diff.h"

namespace intent {

intent_diff_result_o intent_diff_run(const intent_manifest_o& o_manifest,
                                     const std::string& s_manifest_checksum,
                                     const std::string& s_today, const std::string& s_host_root) {
    intent_diff_result_o o_result;
    const intent_check_result_o o_check =
        intent_check_run(o_manifest, s_manifest_checksum, s_today, s_host_root);
    json_value_o o_report = json_make_object();
    json_object_set(o_report, "schema", json_make_string("intent-diff/v1"));
    json_object_set(o_report, "manifest_checksum", json_make_string(s_manifest_checksum));
    json_object_set(o_report, "status", json_make_string(o_check.is_ok ? "clean" : "drift"));
    json_object_set(o_report, "check", o_check.report);
    o_result.report = std::move(o_report);
    o_result.has_drift = !o_check.is_ok;
    o_result.is_ok = true;
    return o_result;
}

} // namespace intent
