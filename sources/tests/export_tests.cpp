#include "core/intent_bundle.h"
#include "util/checksum.h"
#include "util/file_system.h"

#include <iostream>
#include <string>
#include <vector>

using namespace intent;

namespace {

int i_failures = 0;

void expect(bool is_condition, const std::string& s_name) {
    if (!is_condition) {
        std::cerr << "FAIL: " << s_name << "\n";
        ++i_failures;
    }
}

} // namespace

int main(int i_argument_count, char** p_arguments) {
    const std::string s_dir = 2 <= i_argument_count ? p_arguments[1] : ".";
    const std::string s_template = s_dir + "/template.txt";
    const std::string s_bundle = s_dir + "/bundle.json";
    expect(file_system_write_text(s_template, "template-content").is_ok, "write template fixture");

    intent_bundle_o o_bundle;
    o_bundle.s_created_on = "2026-12-23";
    o_bundle.s_manifest_checksum = "abc";
    bundle_template_o o_template;
    o_template.s_path = "template.txt";
    o_template.s_checksum = checksum_sha256_hex("template-content");
    o_bundle.list_templates.push_back(o_template);
    o_bundle.s_transport_note = "carry secrets separately";
    std::string s_error;
    expect(intent_bundle_write_file(s_bundle, o_bundle, s_error), "write bundle");
    expect(intent_bundle_validate_file(s_bundle, "abc", {"template.txt"}, s_error),
           "valid bundle and template pass validation");

    o_bundle.list_templates[0].s_checksum = "bad";
    expect(intent_bundle_write_file(s_bundle, o_bundle, s_error), "write bad-checksum bundle");
    expect(!intent_bundle_validate_file(s_bundle, "abc", {"template.txt"}, s_error),
           "bad template checksum is rejected");

    o_bundle.list_templates[0].s_checksum = checksum_sha256_hex("template-content");
    o_bundle.list_templates[0].s_path = "secret-template.txt";
    expect(intent_bundle_write_file(s_bundle, o_bundle, s_error),
           "write undeclared-template bundle");
    expect(!intent_bundle_validate_file(s_bundle, "abc", {"template.txt"}, s_error),
           "undeclared template path is rejected");

    if (0 != i_failures) {
        std::cerr << "export_tests: " << i_failures << " failure(s)\n";
        return 1;
    }
    std::cout << "export_tests: ok\n";
    return 0;
}
