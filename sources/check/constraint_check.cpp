#include "check/constraint_check.h"

#include "check/probe_runner.h"
#include "util/clock.h"
#include "util/json.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace intent {

namespace {

constraint_result_o evaluate_constraint(const intent_manifest_o& o_manifest,
                                        const std::string& s_constraint, const std::string& s_today,
                                        const std::string& s_host_root) {
    constraint_result_o o_result;
    o_result.s_constraint = s_constraint;
    for (const json_value_o& o_check : o_manifest.list_checks) {
        const json_value_o* p_constraint = json_object_get(o_check, "constraint");
        if (nullptr != p_constraint && json_value_o::kind_e::string_value == p_constraint->kind &&
            p_constraint->string_data == s_constraint) {
            const probe_result_o o_probe = probe_runner_run(o_check, s_today, s_host_root);
            if ("PASS" == o_probe.s_status) {
                o_result.s_status = "PASS";
            } else if ("WARN" == o_probe.s_status) {
                o_result.s_status = "WARN";
            } else {
                o_result.s_status = "FAIL";
            }
            o_result.s_evidence = o_probe.s_evidence;
            return o_result;
        }
    }
    std::set<std::string> set_superseded;
    for (const intent_attestation_o& o_attestation : o_manifest.list_attestations) {
        if (!o_attestation.s_renewed_from.empty()) {
            set_superseded.insert(o_attestation.s_renewed_from);
        }
    }
    for (const intent_attestation_o& o_attestation : o_manifest.list_attestations) {
        if (o_attestation.s_constraint != s_constraint ||
            set_superseded.count(o_attestation.s_id)) {
            continue;
        }
        std::string s_expires = o_attestation.s_expires;
        if (s_expires.empty()) {
            if (!clock_utc_add_days(o_attestation.s_date, 90, s_expires)) {
                o_result.s_status = "FAIL";
                o_result.s_evidence = "invalid attestation date";
                return o_result;
            }
        }
        std::string s_warn_date;
        if (!clock_utc_add_days(s_expires, -14, s_warn_date)) {
            o_result.s_status = "FAIL";
            o_result.s_evidence = "invalid attestation expiry";
            return o_result;
        }
        int i_compare_expired = 0;
        int i_compare_warn = 0;
        if (!clock_utc_compare_dates(s_today, s_expires, i_compare_expired) ||
            !clock_utc_compare_dates(s_today, s_warn_date, i_compare_warn)) {
            o_result.s_status = "FAIL";
            o_result.s_evidence = "cannot compare attestation dates";
            return o_result;
        }
        if (0 < i_compare_expired) {
            o_result.s_status = "FAIL";
            o_result.s_evidence = "attestation expired: " + o_attestation.s_id;
            return o_result;
        }
        if (0 <= i_compare_warn) {
            o_result.s_status = "WARN";
            o_result.s_evidence = "attestation expires within 14 days: " + o_attestation.s_id;
            return o_result;
        }
        o_result.s_status = "PASS";
        o_result.s_evidence = "attestation valid: " + o_attestation.s_id;
        return o_result;
    }
    o_result.s_status = "FAIL";
    o_result.s_evidence = "required constraint has no backing check or active attestation";
    return o_result;
}

} // namespace

constraint_eval_o constraint_check_evaluate(const intent_manifest_o& o_manifest,
                                            const std::string& s_today,
                                            const std::string& s_host_root) {
    constraint_eval_o o_eval;
    o_eval.s_today = s_today.empty() ? clock_utc_today() : s_today;
    if (!clock_utc_is_valid_date(o_eval.s_today)) {
        o_eval.is_ok = false;
        o_eval.has_failure = true;
        constraint_result_o o_result;
        o_result.s_constraint = "date";
        o_result.s_status = "FAIL";
        o_result.s_evidence = "invalid --today date: " + s_today;
        o_eval.list_results.push_back(o_result);
        return o_eval;
    }
    if (!o_manifest.constraints.object_data) {
        o_eval.is_ok = true;
        return o_eval;
    }
    for (const auto& o_field : o_manifest.constraints.object_data->fields) {
        if (json_value_o::kind_e::string_value != o_field.second.kind ||
            "required" != o_field.second.string_data) {
            continue;
        }
        const constraint_result_o o_result =
            evaluate_constraint(o_manifest, o_field.first, o_eval.s_today, s_host_root);
        o_eval.list_results.push_back(o_result);
        if ("FAIL" == o_result.s_status) {
            o_eval.has_failure = true;
        } else if ("WARN" == o_result.s_status) {
            o_eval.has_warn = true;
        }
    }
    o_eval.is_ok = !o_eval.has_failure;
    return o_eval;
}

} // namespace intent
