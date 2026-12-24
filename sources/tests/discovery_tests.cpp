#include "discover/discovery_engine.h"
#include "discover/intent_rule_catalog.h"
#include "util/json.h"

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

void test_sanitizer() {
    const std::string s_raw = "path /home/alice/project ip 192.168.1.5 mac 00:11:22:33:44:55";
    const std::string s_clean = discovery_sanitize_text(s_raw);
    expect(std::string::npos == s_clean.find("/home/alice"), "home path is sanitized");
    expect(std::string::npos == s_clean.find("192.168.1.5"), "private IP is sanitized");
    expect(std::string::npos == s_clean.find("00:11:22:33:44:55"), "MAC is sanitized");
}

void test_catalog() {
    intent_rule_catalog_o o_catalog;
    std::vector<intent_error_o> list_errors;
    expect(intent_rule_catalog_load_embedded(o_catalog, list_errors), "rule catalog loads");
    expect("intent-rules" == o_catalog.s_namespace && "v1" == o_catalog.s_version,
           "rule catalog namespace and version");
}

void test_engine(const std::string& s_fixture_root) {
    const intent_discovery_result_o o_result = intent_discovery_run(s_fixture_root);
    expect(o_result.is_ok, "discovery runs on fixture");
    const json_value_o* p_schema = json_object_get(o_result.proposal, "schema");
    expect(nullptr != p_schema && json_value_o::kind_e::string_value == p_schema->kind &&
               "intent-discover/v1" == p_schema->string_data,
           "discovery schema tag");
    const json_value_o* p_intents = json_object_get(o_result.proposal, "intents");
    expect(nullptr != p_intents && json_value_o::kind_e::array_value == p_intents->kind &&
               0 < p_intents->array_data->items.size(),
           "discovery finds candidate intents");
    const json_value_o* p_residue = json_object_get(o_result.proposal, "residue");
    expect(nullptr != p_residue && json_value_o::kind_e::array_value == p_residue->kind &&
               0 < p_residue->array_data->items.size(),
           "discovery separates residue");
    const std::string s_output = json_write_compact(o_result.proposal);
    expect(std::string::npos == s_output.find("SECRET_HISTORY"),
           "discovery does not read shell history");
}

} // namespace

int main(int i_argument_count, char** p_arguments) {
    test_sanitizer();
    test_catalog();
    if (2 <= i_argument_count) {
        test_engine(p_arguments[1]);
    }
    if (0 != i_failures) {
        std::cerr << "discovery_tests: " << i_failures << " failure(s)\n";
        return 1;
    }
    std::cout << "discovery_tests: ok\n";
    return 0;
}
