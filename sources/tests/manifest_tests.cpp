#include "core/intent_schema.h"

#include "util/file_system.h"
#include "util/json.h"

#include <iostream>
#include <map>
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

json_value_o load_fixture(const std::string& s_path) {
    const intent::file_read_result_o o_read = intent::file_system_read_text(s_path);
    if (!o_read.is_ok) {
        return json_make_null();
    }
    const intent::json_parse_result_o o_parse = intent::json_parse(o_read.s_content);
    if (!o_parse.is_ok) {
        return json_make_null();
    }
    return o_parse.value;
}

json_value_o clone_json(const json_value_o& o_value) {
    const json_parse_result_o o_parse = json_parse(json_write_compact(o_value));
    if (!o_parse.is_ok) {
        return json_make_null();
    }
    return o_parse.value;
}

std::map<std::string, json_value_o>& root_fields(json_value_o& o_root) {
    return o_root.object_data->fields;
}

json_value_o make_attestation(const std::string& s_id, const std::string& s_date,
                              const std::string& s_expires, const std::string& s_renewed_from) {
    json_value_o o_attestation = json_make_object();
    json_object_set(o_attestation, "id", json_make_string(s_id));
    json_object_set(o_attestation, "constraint", json_make_string("backup"));
    json_object_set(o_attestation, "subject", json_make_string("backup"));
    json_object_set(o_attestation, "owner", json_make_string("owner"));
    json_object_set(o_attestation, "date", json_make_string(s_date));
    json_object_set(o_attestation, "expires", json_make_string(s_expires));
    json_object_set(o_attestation, "evidence", json_make_string("drill"));
    if (!s_renewed_from.empty()) {
        json_object_set(o_attestation, "renewed_from", json_make_string(s_renewed_from));
    }
    return o_attestation;
}

bool validate_root(const json_value_o& o_root) {
    const intent::intent_validate_result_o o_result =
        intent::intent_validate_text(intent::json_write_compact(o_root));
    return o_result.is_ok;
}

void test_valid_manifest(const json_value_o& o_fixture) {
    const std::string s_text = intent::json_write_compact(o_fixture);
    const intent::intent_validate_result_o o_result = intent::intent_validate_text(s_text);
    expect(o_result.is_ok, "valid manifest is accepted");
    expect(!o_result.s_canonical_json.empty(), "canonical JSON is produced");
    expect(64 == o_result.s_checksum_sha256.size(), "checksum is SHA-256 hex");
    const intent::intent_validate_result_o o_second = intent::intent_validate_text(s_text);
    expect(o_result.s_checksum_sha256 == o_second.s_checksum_sha256, "checksum is deterministic");
}

void test_invalid_manifests(const json_value_o& o_fixture) {
    {
        json_value_o o_root = clone_json(o_fixture);
        root_fields(o_root)["schema"] = json_make_string("intent/v9");
        expect(!validate_root(o_root), "unknown schema is rejected");
    }
    {
        json_value_o o_root = clone_json(o_fixture);
        root_fields(o_root)["catalog"] = json_make_string("intent-catalog/v2");
        expect(!validate_root(o_root), "unknown catalog is rejected");
    }
    {
        json_value_o o_root = clone_json(o_fixture);
        root_fields(o_root)["provider_catalog"] = json_make_string("intent-provider-catalog/v1");
        expect(validate_root(o_root), "compatible provider catalog pin is accepted");
        root_fields(o_root)["provider_catalog"] = json_make_string("intent-provider-catalog/v2");
        expect(!validate_root(o_root), "incompatible provider catalog pin is rejected");
    }
    {
        json_value_o o_root = clone_json(o_fixture);
        root_fields(o_root).erase("checks");
        expect(!validate_root(o_root), "unbacked required constraint is rejected");
    }
    {
        json_value_o o_root = clone_json(o_fixture);
        auto& list_attestations = root_fields(o_root)["attestations"].array_data->items;
        list_attestations.push_back(
            make_attestation("backup-drill-2", "2026-12-23", "2027-03-23", ""));
        expect(!validate_root(o_root), "multiple active attestations are rejected");
    }
    {
        json_value_o o_root = clone_json(o_fixture);
        auto& list_attestations = root_fields(o_root)["attestations"].array_data->items;
        list_attestations[0].object_data->fields["expires"] = json_make_string("2020-01-01");
        expect(!validate_root(o_root), "expires before date is rejected");
    }
    {
        json_value_o o_root = clone_json(o_fixture);
        auto& list_attestations = root_fields(o_root)["attestations"].array_data->items;
        list_attestations[0].object_data->fields["renewed_from"] = json_make_string("backup-drill");
        expect(!validate_root(o_root), "cyclic renewed_from is rejected");
    }
    {
        json_value_o o_root = clone_json(o_fixture);
        auto& list_attestations = root_fields(o_root)["attestations"].array_data->items;
        list_attestations.clear();
        list_attestations.push_back(make_attestation("backup-old", "2019-12-20", "2020-01-01", ""));
        list_attestations.push_back(
            make_attestation("backup-renewed", "2026-12-23", "2027-03-23", "backup-old"));
        expect(validate_root(o_root), "expired superseded attestation is ignored");
    }
    expect(!intent::intent_validate_text("{\"a\":1,\"a\":2}").is_ok,
           "duplicate JSON key is rejected");
    expect(!intent::intent_validate_text("{").is_ok, "malformed JSON is rejected");
}

} // namespace

int main(int i_argument_count, char** p_arguments) {
    const std::string s_fixture =
        2 <= i_argument_count ? p_arguments[1] : "dataflow.in/intent-v0-example.json";
    const json_value_o o_fixture = load_fixture(s_fixture);
    expect(json_value_o::kind_e::object_value == o_fixture.kind, "fixture loads");
    if (json_value_o::kind_e::object_value == o_fixture.kind) {
        test_valid_manifest(o_fixture);
        test_invalid_manifests(o_fixture);
    }
    if (0 != i_failures) {
        std::cerr << "manifest_tests: " << i_failures << " failure(s)\n";
        return 1;
    }
    std::cout << "manifest_tests: ok\n";
    return 0;
}
