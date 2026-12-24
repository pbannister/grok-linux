#include "plan/provider_catalog.h"

#include "provider_catalog_data.h"
#include "util/checksum.h"
#include "util/file_system.h"
#include "util/json.h"

#include <set>
#include <string>
#include <vector>

namespace intent {

namespace {

void add_error(std::vector<intent_error_o>& list_errors, const std::string& s_message) {
    intent_error_o o_error;
    o_error.kind = intent_error_kind_e::catalog;
    o_error.s_message = s_message;
    list_errors.push_back(o_error);
}

bool get_string(const json_value_o& o_object, const std::string& s_key, std::string& s_value,
                std::vector<intent_error_o>& list_errors, bool is_required) {
    const json_value_o* p_value = json_object_get(o_object, s_key);
    if (nullptr == p_value) {
        if (is_required) {
            add_error(list_errors, "provider catalog entry is missing: " + s_key);
            return false;
        }
        s_value.clear();
        return true;
    }
    if (json_value_o::kind_e::string_value != p_value->kind) {
        add_error(list_errors, "provider catalog field must be a string: " + s_key);
        return false;
    }
    s_value = p_value->string_data;
    return true;
}

bool get_hardware_requirements(const json_value_o& o_provider, provider_hardware_o& o_hardware,
                               std::vector<intent_error_o>& list_errors) {
    const json_value_o* p_requirements = json_object_get(o_provider, "hardware_requirements");
    if (nullptr == p_requirements) {
        return true;
    }
    if (json_value_o::kind_e::object_value != p_requirements->kind ||
        !p_requirements->object_data) {
        add_error(list_errors, "provider hardware_requirements must be an object");
        return false;
    }
    const auto get_nonnegative = [&](const std::string& s_key, int& i_value) -> bool {
        const json_value_o* p_value = json_object_get(*p_requirements, s_key);
        if (nullptr == p_value) {
            return true;
        }
        if (json_value_o::kind_e::number_value != p_value->kind || 0.0 > p_value->number_data) {
            add_error(list_errors,
                      "provider hardware requirement must be a non-negative number: " + s_key);
            return false;
        }
        i_value = static_cast<int>(p_value->number_data);
        return true;
    };
    if (!get_nonnegative("memory_mb_min", o_hardware.i_memory_mb_min) ||
        !get_nonnegative("disk_free_mb_min", o_hardware.i_disk_free_mb_min)) {
        return false;
    }
    const json_value_o* p_vulkan = json_object_get(*p_requirements, "vulkan_required");
    if (nullptr != p_vulkan) {
        if (json_value_o::kind_e::boolean_value != p_vulkan->kind) {
            add_error(list_errors,
                      "provider hardware requirement must be boolean: vulkan_required");
            return false;
        }
        o_hardware.is_vulkan_required = p_vulkan->boolean_data;
    }
    return true;
}

} // namespace

bool provider_catalog_load_text(const std::string& s_text, provider_catalog_o& o_catalog,
                                std::vector<intent_error_o>& list_errors) {
    const json_parse_result_o o_parse = json_parse(s_text);
    if (!o_parse.is_ok) {
        add_error(list_errors, "provider catalog is malformed: " + o_parse.s_error);
        return false;
    }
    if (!get_string(o_parse.value, "schema", o_catalog.s_schema, list_errors, true) ||
        !get_string(o_parse.value, "namespace", o_catalog.s_namespace, list_errors, true) ||
        !get_string(o_parse.value, "version", o_catalog.s_version, list_errors, true)) {
        return false;
    }
    if ("intent-provider-catalog/v1" != o_catalog.s_schema) {
        add_error(list_errors, "unsupported provider catalog schema: " + o_catalog.s_schema);
        return false;
    }
    const json_value_o* p_providers = json_object_get(o_parse.value, "providers");
    if (nullptr == p_providers || json_value_o::kind_e::array_value != p_providers->kind ||
        !p_providers->array_data) {
        add_error(list_errors, "provider catalog has no providers array");
        return false;
    }
    std::set<std::string> set_ids;
    for (const json_value_o& o_provider : p_providers->array_data->items) {
        if (json_value_o::kind_e::object_value != o_provider.kind || !o_provider.object_data) {
            add_error(list_errors, "provider catalog entry must be an object");
            return false;
        }
        provider_entry_o o_entry;
        if (!get_string(o_provider, "id", o_entry.s_id, list_errors, true) ||
            !get_string(o_provider, "ability", o_entry.s_ability, list_errors, true) ||
            !get_string(o_provider, "distro", o_entry.s_distro, list_errors, true) ||
            !get_string(o_provider, "provider", o_entry.s_provider, list_errors, true) ||
            !get_string(o_provider, "package", o_entry.s_package, list_errors, true)) {
            return false;
        }
        if (!set_ids.insert(o_entry.s_id).second) {
            add_error(list_errors, "duplicate provider id in catalog: " + o_entry.s_id);
            return false;
        }
        get_string(o_provider, "app_layer", o_entry.s_app_layer, list_errors, false);
        get_string(o_provider, "version_floor", o_entry.s_version_floor, list_errors, false);
        get_string(o_provider, "action_type", o_entry.s_action_type, list_errors, false);
        get_string(o_provider, "scope", o_entry.s_scope, list_errors, false);
        get_string(o_provider, "content", o_entry.s_content, list_errors, false);
        get_string(o_provider, "allowed_root", o_entry.s_allowed_root, list_errors, false);
        const json_value_o* p_mode = json_object_get(o_provider, "mode");
        if (nullptr != p_mode) {
            if (json_value_o::kind_e::number_value != p_mode->kind || 0.0 > p_mode->number_data) {
                add_error(list_errors, "provider catalog mode must be a non-negative number");
                return false;
            }
            o_entry.u_mode = static_cast<unsigned int>(p_mode->number_data);
        }
        const json_value_o* p_replace = json_object_get(o_provider, "replace");
        if (nullptr != p_replace) {
            if (json_value_o::kind_e::boolean_value != p_replace->kind) {
                add_error(list_errors, "provider catalog replace field must be boolean");
                return false;
            }
            o_entry.is_replace = p_replace->boolean_data;
        }
        const json_value_o* p_secret_bearing = json_object_get(o_provider, "secret_bearing");
        if (nullptr != p_secret_bearing) {
            if (json_value_o::kind_e::boolean_value != p_secret_bearing->kind) {
                add_error(list_errors, "provider catalog secret_bearing field must be boolean");
                return false;
            }
            o_entry.is_secret_bearing = p_secret_bearing->boolean_data;
        }
        const json_value_o* p_proprietary = json_object_get(o_provider, "proprietary");
        if (nullptr != p_proprietary) {
            if (json_value_o::kind_e::boolean_value != p_proprietary->kind) {
                add_error(list_errors, "provider catalog proprietary field must be boolean");
                return false;
            }
            o_entry.is_proprietary = p_proprietary->boolean_data;
        }
        if (!get_hardware_requirements(o_provider, o_entry.hardware, list_errors)) {
            return false;
        }
        o_catalog.list_providers.push_back(std::move(o_entry));
    }
    return true;
}

bool provider_catalog_load_embedded(provider_catalog_o& o_catalog,
                                    std::vector<intent_error_o>& list_errors) {
    return provider_catalog_load_text(A_PROVIDER_CATALOG_JSON, o_catalog, list_errors);
}

bool provider_catalog_load_file(const std::string& s_path, provider_catalog_o& o_catalog,
                                std::string& s_checksum_sha256,
                                std::vector<intent_error_o>& list_errors) {
    const file_read_result_o o_read = file_system_read_text(s_path);
    if (!o_read.is_ok) {
        add_error(list_errors,
                  "cannot read provider catalog: " + s_path + ": " + o_read.error.message());
        return false;
    }
    s_checksum_sha256 = checksum_sha256_hex(o_read.s_content);
    return provider_catalog_load_text(o_read.s_content, o_catalog, list_errors);
}

} // namespace intent
