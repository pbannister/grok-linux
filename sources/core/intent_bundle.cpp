#include "core/intent_bundle.h"

#include "util/checksum.h"
#include "util/clock.h"
#include "util/file_system.h"
#include "util/json.h"

#include <cerrno>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace intent {

namespace {

bool ensure_parent(const std::string& s_path, std::string& s_error) {
    const size_t i_slash = s_path.find_last_of('/');
    if (std::string::npos == i_slash || 0 == i_slash) {
        return true;
    }
    const std::string s_directory = s_path.substr(0, i_slash);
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
            if (0 != ::mkdir(s_prefix.c_str(), 0755) && EEXIST != errno) {
                s_error = "cannot create bundle directory: " + s_prefix;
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

std::string field_string(const json_value_o& o_object, const std::string& s_key) {
    const json_value_o* p_value = json_object_get(o_object, s_key);
    if (nullptr == p_value || json_value_o::kind_e::string_value != p_value->kind) {
        return std::string();
    }
    return p_value->string_data;
}

bool has_parent_reference(const std::string& s_path) {
    size_t i_start = 0;
    while (i_start <= s_path.size()) {
        const size_t i_end = s_path.find('/', i_start);
        const std::string s_component = std::string::npos == i_end
                                            ? s_path.substr(i_start)
                                            : s_path.substr(i_start, i_end - i_start);
        if (".." == s_component) {
            return true;
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
    return false;
}

std::string bundle_directory(const std::string& s_path) {
    const size_t i_slash = s_path.find_last_of('/');
    if (std::string::npos == i_slash) {
        return ".";
    }
    if (0 == i_slash) {
        return "/";
    }
    return s_path.substr(0, i_slash);
}

std::string join_path(const std::string& s_directory, const std::string& s_path) {
    if ('/' == s_path.front()) {
        return s_path;
    }
    return '/' == s_directory.back() ? s_directory + s_path : s_directory + "/" + s_path;
}

} // namespace

bool intent_bundle_write_file(const std::string& s_path, const intent_bundle_o& o_bundle,
                              std::string& s_error) {
    if (!ensure_parent(s_path, s_error)) {
        return false;
    }
    json_value_o o_root = json_make_object();
    json_object_set(o_root, "schema", json_make_string(o_bundle.s_schema));
    json_object_set(o_root, "created_on", json_make_string(o_bundle.s_created_on));
    json_object_set(o_root, "manifest_checksum", json_make_string(o_bundle.s_manifest_checksum));
    json_value_o o_templates = json_make_array();
    for (const bundle_template_o& o_template : o_bundle.list_templates) {
        json_value_o o_entry = json_make_object();
        json_object_set(o_entry, "path", json_make_string(o_template.s_path));
        json_object_set(o_entry, "checksum", json_make_string(o_template.s_checksum));
        json_array_push(o_templates, std::move(o_entry));
    }
    json_object_set(o_root, "templates", std::move(o_templates));
    if (!o_bundle.s_package_cache_reference.empty()) {
        json_value_o o_cache = json_make_object();
        json_object_set(o_cache, "reference", json_make_string(o_bundle.s_package_cache_reference));
        json_object_set(o_cache, "checksum", json_make_string(o_bundle.s_package_cache_checksum));
        json_object_set(o_root, "package_cache", std::move(o_cache));
    }
    json_object_set(o_root, "transport_note", json_make_string(o_bundle.s_transport_note));
    const file_write_result_o o_write =
        file_system_write_text_atomic(s_path, json_write_canonical(o_root), 0644);
    if (!o_write.is_ok) {
        s_error = "cannot write offline bundle: " + o_write.error.message();
        return false;
    }
    return true;
}

bool intent_bundle_validate_file(const std::string& s_path, const std::string& s_manifest_checksum,
                                 const std::vector<std::string>& list_allowed_template_paths,
                                 std::string& s_error) {
    const file_read_result_o o_read = file_system_read_text(s_path);
    if (!o_read.is_ok) {
        s_error = "cannot read offline bundle";
        return false;
    }
    const json_parse_result_o o_parse = json_parse(o_read.s_content);
    if (!o_parse.is_ok) {
        s_error = "malformed offline bundle JSON: " + o_parse.s_error;
        return false;
    }
    if (json_value_o::kind_e::object_value != o_parse.value.kind || !o_parse.value.object_data) {
        s_error = "offline bundle must be an object";
        return false;
    }
    for (const auto& o_field : o_parse.value.object_data->fields) {
        static const char* const a_allowed[] = {
            "schema",    "created_on",    "manifest_checksum",
            "templates", "package_cache", "transport_note",
        };
        bool is_allowed = false;
        for (const char* p_key : a_allowed) {
            if (o_field.first == p_key) {
                is_allowed = true;
                break;
            }
        }
        if (!is_allowed) {
            s_error = "unsupported offline bundle field: " + o_field.first;
            return false;
        }
    }
    if ("intent-bundle/v1" != field_string(o_parse.value, "schema")) {
        s_error = "unknown offline bundle schema";
        return false;
    }
    if (s_manifest_checksum != field_string(o_parse.value, "manifest_checksum")) {
        s_error = "offline bundle manifest checksum mismatch";
        return false;
    }
    if (!clock_utc_is_valid_date(field_string(o_parse.value, "created_on"))) {
        s_error = "offline bundle created_on is not an ISO date";
        return false;
    }
    const json_value_o* p_templates = json_object_get(o_parse.value, "templates");
    if (nullptr == p_templates || json_value_o::kind_e::array_value != p_templates->kind ||
        !p_templates->array_data) {
        s_error = "offline bundle templates must be an array";
        return false;
    }
    const std::string s_directory = bundle_directory(s_path);
    for (const json_value_o& o_template : p_templates->array_data->items) {
        if (json_value_o::kind_e::object_value != o_template.kind || !o_template.object_data) {
            s_error = "offline bundle template entry must be an object";
            return false;
        }
        const std::string s_template_path = field_string(o_template, "path");
        const std::string s_checksum = field_string(o_template, "checksum");
        if (s_template_path.empty() || s_checksum.empty()) {
            s_error = "offline bundle template entry needs path and checksum";
            return false;
        }
        if (has_parent_reference(s_template_path) ||
            std::string::npos != s_template_path.find("intent-secrets")) {
            s_error = "offline bundle template path is unsafe: " + s_template_path;
            return false;
        }
        bool is_allowed = false;
        for (const std::string& s_allowed : list_allowed_template_paths) {
            if (s_allowed == s_template_path) {
                is_allowed = true;
                break;
            }
        }
        if (!is_allowed) {
            s_error = "offline bundle template is not declared by the manifest: " + s_template_path;
            return false;
        }
        const file_read_result_o o_template_file =
            file_system_read_text(join_path(s_directory, s_template_path));
        if (!o_template_file.is_ok) {
            s_error = "cannot read offline bundle template: " + s_template_path;
            return false;
        }
        if (checksum_sha256_hex(o_template_file.s_content) != s_checksum) {
            s_error = "offline bundle template checksum mismatch: " + s_template_path;
            return false;
        }
    }
    return true;
}

} // namespace intent
