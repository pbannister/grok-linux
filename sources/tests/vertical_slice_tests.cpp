#include "apply/action_executor.h"
#include "apply/intent_apply.h"
#include "check/intent_check.h"
#include "check/probe_runner.h"
#include "core/intent_schema.h"
#include "plan/intent_plan.h"
#include "plan/provider_catalog.h"

#include <iostream>
#include <string>

using namespace intent;

namespace {

int i_failures = 0;

void expect(bool is_condition, const std::string& s_name) {
    if (!is_condition) {
        std::cerr << "FAIL: " << s_name << "\n";
        ++i_failures;
    }
}

void test_plan(const std::string& s_fixture) {
    const intent_validate_result_o o_valid = intent_validate_file(s_fixture);
    expect(o_valid.is_ok, "fixture validates");
    if (!o_valid.is_ok) {
        return;
    }
    const intent_plan_result_o o_plan =
        intent_plan_build(o_valid.manifest, o_valid.s_checksum_sha256, "ubuntu");
    expect(o_plan.is_ok, "ubuntu plan builds");
    expect(!o_plan.has_gaps, "ubuntu fixture has no gaps");
    expect(4 == o_plan.list_actions.size(), "ubuntu fixture has four actions");
    expect(64 == o_plan.s_plan_digest.size(), "plan digest is SHA-256 hex");
    const json_value_o* p_schema = json_object_get(o_plan.plan, "schema");
    expect(nullptr != p_schema && json_value_o::kind_e::string_value == p_schema->kind &&
               "intent-plan/v1" == p_schema->string_data,
           "plan schema tag is intent-plan/v1");
    const intent_plan_result_o o_fedora =
        intent_plan_build(o_valid.manifest, o_valid.s_checksum_sha256, "fedora");
    expect(o_fedora.is_ok && !o_fedora.has_gaps && 4 == o_fedora.list_actions.size(),
           "fedora plan builds");
    const intent_apply_result_o o_apply = intent_apply_dry_run(
        o_valid.manifest, o_valid.s_checksum_sha256, o_plan.s_plan_digest, o_plan.list_actions);
    expect(o_apply.is_ok && "dry-run" == o_apply.report.s_mode, "apply dry-run succeeds");
    const action_executor_result_o o_real = action_executor_run(o_plan.list_actions.front(), false);
    expect(!o_real.is_ok, "non-dry-run mutation is refused in the vertical slice");
}

void test_probe() {
    const json_value_o o_check = json_parse("{\"type\":\"binary-present\",\"name\":\"sh\"}").value;
    const probe_result_o o_result = probe_runner_run(o_check, "2026-12-23");
    expect("PASS" == o_result.s_status, "binary-present finds sh");
    expect("2026-12-23T00:00:00Z" == o_result.s_timestamp, "probe uses supplied date");
    const json_value_o o_missing =
        json_parse("{\"type\":\"binary-present\",\"name\":\"intent-no-such-binary\"}").value;
    expect("FAIL" == probe_runner_run(o_missing, "").s_status,
           "binary-present fails for missing binary");
}

} // namespace

int main(int i_argument_count, char** p_arguments) {
    const std::string s_fixture =
        2 <= i_argument_count ? p_arguments[1] : "dataflow.in/intent-v0-example.json";
    test_plan(s_fixture);
    test_probe();
    if (0 != i_failures) {
        std::cerr << "vertical_slice_tests: " << i_failures << " failure(s)\n";
        return 1;
    }
    std::cout << "vertical_slice_tests: ok\n";
    return 0;
}
