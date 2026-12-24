#include "apply/intent_secrets.h"

#include "util/file_system.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <vector>

namespace intent {

namespace {

void set_report(intent_secrets_result_o& o_result, bool is_valid) {
    o_result.is_valid = is_valid;
    o_result.is_ok = is_valid;
    json_value_o o_report = json_make_object();
    json_object_set(o_report, "schema", json_make_string("intent-secrets-report/v1"));
    json_object_set(o_report, "valid", json_make_bool(is_valid));
    json_value_o o_errors = json_make_array();
    for (const std::string& s_error : o_result.list_errors) {
        json_array_push(o_errors, json_make_string(s_error));
    }
    json_object_set(o_report, "errors", std::move(o_errors));
    json_value_o o_missing = json_make_array();
    for (const std::string& s_id : o_result.list_missing_required) {
        json_array_push(o_missing, json_make_string(s_id));
    }
    json_object_set(o_report, "missing_required", std::move(o_missing));
    o_result.report = std::move(o_report);
}

bool check_file_metadata(const std::string& s_path, bool is_allow_insecure,
                         std::vector<std::string>& list_errors) {
    struct stat o_stat{};
    if (0 != ::lstat(s_path.c_str(), &o_stat)) {
        list_errors.push_back("secrets file is missing or unreadable: " + s_path);
        return false;
    }
    if (!S_ISREG(o_stat.st_mode)) {
        list_errors.push_back("secrets file is not a regular file: " + s_path);
        return false;
    }
    if (is_allow_insecure) {
        return true;
    }
    if (0 != (o_stat.st_mode & 0077)) {
        list_errors.push_back("secrets file permissions are too open; require 0600");
        return false;
    }
    uid_t u_expected = ::geteuid();
    const char* p_sudo = std::getenv("SUDO_UID");
    if (nullptr != p_sudo && '\0' != p_sudo[0]) {
        u_expected = static_cast<uid_t>(std::strtoul(p_sudo, nullptr, 10));
    }
    if (o_stat.st_uid != u_expected) {
        list_errors.push_back("secrets file owner does not match the invoking user");
        return false;
    }
    return true;
}

bool parse_secrets_text(const std::string& s_text, json_value_o& o_root,
                        std::vector<std::string>& list_errors) {
    const json_parse_result_o o_parse = json_parse(s_text);
    if (!o_parse.is_ok) {
        list_errors.push_back("malformed secrets JSON: " + o_parse.s_error);
        return false;
    }
    if (json_value_o::kind_e::object_value != o_parse.value.kind || !o_parse.value.object_data) {
        list_errors.push_back("secrets file must be a JSON object");
        return false;
    }
    for (const auto& o_field : o_parse.value.object_data->fields) {
        if ("schema" != o_field.first && "values" != o_field.first) {
            list_errors.push_back("unexpected top-level key in secrets file: " + o_field.first);
            return false;
        }
    }
    const json_value_o* p_schema = json_object_get(o_parse.value, "schema");
    if (nullptr == p_schema || json_value_o::kind_e::string_value != p_schema->kind ||
        "intent-secrets/v1" != p_schema->string_data) {
        list_errors.push_back("unknown or missing secrets schema");
        return false;
    }
    const json_value_o* p_values = json_object_get(o_parse.value, "values");
    if (nullptr == p_values || json_value_o::kind_e::object_value != p_values->kind ||
        !p_values->object_data) {
        list_errors.push_back("secrets values must be a JSON object");
        return false;
    }
    for (const auto& o_field : p_values->object_data->fields) {
        if (json_value_o::kind_e::string_value != o_field.second.kind) {
            list_errors.push_back("secret value must be a string: " + o_field.first);
            return false;
        }
    }
    o_root = o_parse.value;
    return true;
}

bool ensure_parent(const std::string& s_path, std::vector<std::string>& list_errors) {
    const size_t i_slash = s_path.find_last_of('/');
    if (std::string::npos == i_slash || 0 == i_slash) {
        return true;
    }
    const std::string s_directory = s_path.substr(0, i_slash);
    struct stat o_stat{};
    if (0 == ::stat(s_directory.c_str(), &o_stat)) {
        if (!S_ISDIR(o_stat.st_mode)) {
            list_errors.push_back("parent path is not a directory: " + s_directory);
            return false;
        }
        return true;
    }
    std::string s_prefix;
    size_t i_position = 0;
    if ('/' == s_directory.front()) {
        s_prefix = "/";
        i_position = 1;
    }
    while (i_position <= s_directory.size()) {
        const size_t i_end = s_directory.find('/', i_position);
        const std::string s_component = std::string::npos == i_end
                                            ? s_directory.substr(i_position)
                                            : s_directory.substr(i_position, i_end - i_position);
        if (!s_component.empty()) {
            if (!s_prefix.empty() && '/' != s_prefix.back()) {
                s_prefix += '/';
            }
            s_prefix += s_component;
            if (0 != ::mkdir(s_prefix.c_str(), 0700) && EEXIST != errno) {
                list_errors.push_back("cannot create directory: " + s_prefix);
                return false;
            }
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_position = i_end + 1;
    }
    return true;
}

} // namespace

std::string intent_secrets_default_path() {
    const char* p_xdg = std::getenv("XDG_CONFIG_HOME");
    if (nullptr != p_xdg && '\0' != p_xdg[0]) {
        return std::string(p_xdg) + "/intent/intent-secrets.json";
    }
    const char* p_home = std::getenv("HOME");
    if (nullptr != p_home && '\0' != p_home[0]) {
        return std::string(p_home) + "/.config/intent/intent-secrets.json";
    }
    return "intent-secrets.json";
}

intent_secrets_values_o intent_secrets_load_values(const std::string& s_path,
                                                   const intent_manifest_o& o_manifest,
                                                   bool is_allow_insecure) {
    intent_secrets_values_o o_result;
    const intent_secrets_result_o o_check =
        intent_secrets_check_file(s_path, o_manifest, is_allow_insecure);
    if (!o_check.is_valid) {
        o_result.s_error = "secrets file validation failed";
        return o_result;
    }
    const file_read_result_o o_read = file_system_read_text(s_path);
    if (!o_read.is_ok) {
        o_result.s_error = "cannot read secrets file";
        return o_result;
    }
    json_value_o o_root;
    std::vector<std::string> list_errors;
    if (!parse_secrets_text(o_read.s_content, o_root, list_errors)) {
        o_result.s_error = list_errors.empty() ? "malformed secrets file" : list_errors.front();
        return o_result;
    }
    const json_value_o* p_values = json_object_get(o_root, "values");
    if (nullptr == p_values || json_value_o::kind_e::object_value != p_values->kind ||
        !p_values->object_data) {
        o_result.s_error = "secrets values must be a JSON object";
        return o_result;
    }
    for (const auto& o_field : p_values->object_data->fields) {
        o_result.map_values[o_field.first] = o_field.second.string_data;
    }
    o_result.is_ok = true;
    return o_result;
}

intent_secrets_result_o intent_secrets_check_file(const std::string& s_path,
                                                  const intent_manifest_o& o_manifest,
                                                  bool is_allow_insecure) {
    intent_secrets_result_o o_result;
    if (!check_file_metadata(s_path, is_allow_insecure, o_result.list_errors)) {
        set_report(o_result, false);
        return o_result;
    }
    const file_read_result_o o_read = file_system_read_text(s_path);
    if (!o_read.is_ok) {
        o_result.list_errors.push_back("cannot read secrets file");
        set_report(o_result, false);
        return o_result;
    }
    json_value_o o_root;
    if (!parse_secrets_text(o_read.s_content, o_root, o_result.list_errors)) {
        set_report(o_result, false);
        return o_result;
    }
    const json_value_o* p_values = json_object_get(o_root, "values");
    std::vector<std::string> list_expected;
    for (const intent_secret_o& o_secret : o_manifest.list_secrets) {
        list_expected.push_back(o_secret.s_id);
        const json_value_o* p_value = json_object_get(*p_values, o_secret.s_id);
        const bool is_present = nullptr != p_value &&
                                json_value_o::kind_e::string_value == p_value->kind &&
                                !p_value->string_data.empty();
        if (!is_present) {
            if (o_secret.is_required) {
                o_result.list_missing_required.push_back(o_secret.s_id);
            } else {
                o_result.list_errors.push_back("secret value is empty: " + o_secret.s_id);
            }
        }
    }
    for (const auto& o_field : p_values->object_data->fields) {
        bool is_expected = false;
        for (const std::string& s_id : list_expected) {
            if (s_id == o_field.first) {
                is_expected = true;
                break;
            }
        }
        if (!is_expected) {
            o_result.list_errors.push_back("unexpected secret id: " + o_field.first);
        }
    }
    const bool is_valid = o_result.list_errors.empty() && o_result.list_missing_required.empty();
    set_report(o_result, is_valid);
    return o_result;
}

intent_secrets_result_o intent_secrets_template(const intent_manifest_o& o_manifest,
                                                const std::string& s_output_path) {
    intent_secrets_result_o o_result;
    struct stat o_stat{};
    if (0 == ::lstat(s_output_path.c_str(), &o_stat)) {
        o_result.list_errors.push_back("refusing to overwrite existing file: " + s_output_path);
        set_report(o_result, false);
        return o_result;
    }
    if (!ensure_parent(s_output_path, o_result.list_errors)) {
        set_report(o_result, false);
        return o_result;
    }
    json_value_o o_values = json_make_object();
    for (const intent_secret_o& o_secret : o_manifest.list_secrets) {
        json_object_set(o_values, o_secret.s_id, json_make_string(""));
    }
    json_value_o o_root = json_make_object();
    json_object_set(o_root, "schema", json_make_string("intent-secrets/v1"));
    json_object_set(o_root, "values", std::move(o_values));
    const file_write_result_o o_write =
        file_system_write_text_atomic(s_output_path, json_write_canonical(o_root), 0600);
    if (!o_write.is_ok) {
        o_result.list_errors.push_back("cannot write secrets template: " + o_write.error.message());
        set_report(o_result, false);
        return o_result;
    }
    set_report(o_result, true);
    return o_result;
}

intent_secrets_result_o intent_secrets_set(const std::string& s_path, const std::string& s_id,
                                           const std::string& s_value) {
    intent_secrets_result_o o_result;
    if (s_id.empty()) {
        o_result.list_errors.push_back("secret id must not be empty");
        set_report(o_result, false);
        return o_result;
    }
    json_value_o o_root;
    struct stat o_stat{};
    if (0 == ::lstat(s_path.c_str(), &o_stat)) {
        if (!check_file_metadata(s_path, false, o_result.list_errors)) {
            set_report(o_result, false);
            return o_result;
        }
        const file_read_result_o o_read = file_system_read_text(s_path);
        if (!o_read.is_ok) {
            o_result.list_errors.push_back("cannot read secrets file");
            set_report(o_result, false);
            return o_result;
        }
        if (!parse_secrets_text(o_read.s_content, o_root, o_result.list_errors)) {
            set_report(o_result, false);
            return o_result;
        }
    } else {
        if (!ensure_parent(s_path, o_result.list_errors)) {
            set_report(o_result, false);
            return o_result;
        }
        o_root = json_make_object();
        json_object_set(o_root, "schema", json_make_string("intent-secrets/v1"));
        json_object_set(o_root, "values", json_make_object());
    }
    const json_value_o* p_values = json_object_get(o_root, "values");
    json_value_o o_values = *p_values;
    json_object_set(o_values, s_id, json_make_string(s_value));
    json_object_set(o_root, "values", std::move(o_values));
    const file_write_result_o o_write =
        file_system_write_text_atomic(s_path, json_write_canonical(o_root), 0600);
    if (!o_write.is_ok) {
        o_result.list_errors.push_back("cannot write secrets file: " + o_write.error.message());
        set_report(o_result, false);
        return o_result;
    }
    set_report(o_result, true);
    return o_result;
}

} // namespace intent
