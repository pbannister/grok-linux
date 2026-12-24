#include "plan/provider_catalog.h"

#include "provider_catalog_data.h"
#include "util/json.h"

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

} // namespace

bool provider_catalog_load_embedded(provider_catalog_o& o_catalog,
                                    std::vector<intent_error_o>& list_errors) {
    const json_parse_result_o o_parse = json_parse(A_PROVIDER_CATALOG_JSON);
    if (!o_parse.is_ok) {
        add_error(list_errors, "embedded provider catalog is malformed: " + o_parse.s_error);
        return false;
    }
    if (!get_string(o_parse.value, "schema", o_catalog.s_schema, list_errors, true) ||
        !get_string(o_parse.value, "namespace", o_catalog.s_namespace, list_errors, true) ||
        !get_string(o_parse.value, "version", o_catalog.s_version, list_errors, true)) {
        return false;
    }
    const json_value_o* p_providers = json_object_get(o_parse.value, "providers");
    if (nullptr == p_providers || json_value_o::kind_e::array_value != p_providers->kind ||
        !p_providers->array_data) {
        add_error(list_errors, "provider catalog has no providers array");
        return false;
    }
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
        get_string(o_provider, "app_layer", o_entry.s_app_layer, list_errors, false);
        get_string(o_provider, "version_floor", o_entry.s_version_floor, list_errors, false);
        const json_value_o* p_proprietary = json_object_get(o_provider, "proprietary");
        if (nullptr != p_proprietary) {
            if (json_value_o::kind_e::boolean_value != p_proprietary->kind) {
                add_error(list_errors, "provider catalog proprietary field must be boolean");
                return false;
            }
            o_entry.is_proprietary = p_proprietary->boolean_data;
        }
        o_catalog.list_providers.push_back(std::move(o_entry));
    }
    return true;
}

} // namespace intent
