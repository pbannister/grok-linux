#include "core/intent_schema.h"

#include "core/intent_manifest.h"
#include "provider_catalog_data.h"
#include "util/checksum.h"
#include "util/clock.h"
#include "util/json.h"
#include "intent_catalog_data.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace intent {

namespace {

void add_error(std::vector<intent_error_o>& list_errors, intent_error_kind_e e_kind,
               const std::string& s_message) {
    intent_error_o o_error;
    o_error.kind = e_kind;
    o_error.s_message = s_message;
    list_errors.push_back(o_error);
}

bool is_slug(const std::string& s_value) {
    if (s_value.empty()) {
        return false;
    }
    bool is_previous_hyphen = true;
    for (char c_value : s_value) {
        const bool is_lower = 'a' <= c_value && 'z' >= c_value;
        const bool is_digit = '0' <= c_value && '9' >= c_value;
        if (is_lower || is_digit) {
            is_previous_hyphen = false;
            continue;
        }
        if ('-' == c_value && !is_previous_hyphen) {
            is_previous_hyphen = true;
            continue;
        }
        return false;
    }
    return !is_previous_hyphen;
}

bool is_alias(const std::string& s_value) {
    if (7 > s_value.size() || 0 != s_value.compare(0, 7, "INTENT-")) {
        return false;
    }
    for (size_t i_index = 7; i_index < s_value.size(); ++i_index) {
        if ('0' > s_value[i_index] || '9' < s_value[i_index]) {
            return false;
        }
    }
    return true;
}

bool is_secret_id(const std::string& s_value) {
    if (s_value.empty()) {
        return false;
    }
    for (char c_value : s_value) {
        const bool is_lower = 'a' <= c_value && 'z' >= c_value;
        const bool is_digit = '0' <= c_value && '9' >= c_value;
        if (!is_lower && !is_digit && '_' != c_value && '-' != c_value) {
            return false;
        }
    }
    return true;
}

bool is_known_check_type(const std::string& s_type) {
    static const char* const a_types[] = {
        "binary-present",
        "binary-version-at-least",
        "package-installed",
        "service-active",
        "service-enabled",
        "path-exists",
        "file-contains",
        "port-listening-loopback",
        "desktop-entry-present",
        "mime-default",
        "xdg-handler",
        "gnome-extension-enabled",
        "flatpak-app-installed",
        "printer-queue-present",
        "hardware-capability",
        "memory-at-least",
        "disk-free-at-least",
        "block-device-encrypted",
        "constraint-attestation",
        "command-exit",
    };
    for (const char* p_type : a_types) {
        if (s_type == p_type) {
            return true;
        }
    }
    return false;
}

bool validate_check(const json_value_o& o_check, const std::string& s_context,
                    std::vector<intent_error_o>& list_errors, std::string& s_constraint) {
    if (json_value_o::kind_e::object_value != o_check.kind || !o_check.object_data) {
        add_error(list_errors, intent_error_kind_e::schema, s_context + " must be an object");
        return false;
    }
    const json_value_o* p_type = json_object_get(o_check, "type");
    if (nullptr == p_type || json_value_o::kind_e::string_value != p_type->kind) {
        add_error(list_errors, intent_error_kind_e::schema,
                  s_context + " must have string field: type");
        return false;
    }
    if (!is_known_check_type(p_type->string_data)) {
        add_error(list_errors, intent_error_kind_e::schema,
                  s_context + " has unsupported check type: " + p_type->string_data);
        return false;
    }
    const json_value_o* p_id = json_object_get(o_check, "id");
    if (nullptr != p_id) {
        if (json_value_o::kind_e::string_value != p_id->kind || !is_slug(p_id->string_data)) {
            add_error(list_errors, intent_error_kind_e::schema, s_context + ".id must be a slug");
            return false;
        }
    }
    const json_value_o* p_constraint = json_object_get(o_check, "constraint");
    if (nullptr != p_constraint) {
        if (json_value_o::kind_e::string_value != p_constraint->kind ||
            p_constraint->string_data.empty()) {
            add_error(list_errors, intent_error_kind_e::schema,
                      s_context + ".constraint must be a non-empty string");
            return false;
        }
        s_constraint = p_constraint->string_data;
    }
    if ("command-exit" == p_type->string_data) {
        const json_value_o* p_policy = json_object_get(o_check, "policy_opt_in");
        if (nullptr == p_policy || json_value_o::kind_e::boolean_value != p_policy->kind ||
            !p_policy->boolean_data) {
            add_error(list_errors, intent_error_kind_e::schema,
                      s_context + " command-exit requires policy_opt_in: true");
            return false;
        }
        const json_value_o* p_argv = json_object_get(o_check, "argv");
        if (nullptr == p_argv || json_value_o::kind_e::array_value != p_argv->kind ||
            !p_argv->array_data || p_argv->array_data->items.empty()) {
            add_error(list_errors, intent_error_kind_e::schema,
                      s_context + " command-exit requires non-empty argv array");
            return false;
        }
        for (const json_value_o& o_argument : p_argv->array_data->items) {
            if (json_value_o::kind_e::string_value != o_argument.kind) {
                add_error(list_errors, intent_error_kind_e::schema,
                          s_context + " command-exit argv entries must be strings");
                return false;
            }
        }
        const json_value_o* p_timeout = json_object_get(o_check, "timeout_ms");
        if (nullptr == p_timeout || json_value_o::kind_e::number_value != p_timeout->kind ||
            0.0 >= p_timeout->number_data) {
            add_error(list_errors, intent_error_kind_e::schema,
                      s_context + " command-exit requires positive timeout_ms");
            return false;
        }
    }
    const auto get_nonempty_string = [&](const char* p_key) -> const json_value_o* {
        const json_value_o* p_value = json_object_get(o_check, p_key);
        if (nullptr == p_value || json_value_o::kind_e::string_value != p_value->kind ||
            p_value->string_data.empty()) {
            return nullptr;
        }
        return p_value;
    };
    if ("mime-default" == p_type->string_data || "xdg-handler" == p_type->string_data) {
        if (nullptr == get_nonempty_string("mime")) {
            add_error(list_errors, intent_error_kind_e::schema,
                      s_context + " " + p_type->string_data + " requires non-empty string mime");
            return false;
        }
        if (nullptr == get_nonempty_string("desktop") &&
            nullptr == get_nonempty_string("handler")) {
            add_error(list_errors, intent_error_kind_e::schema,
                      s_context + " " + p_type->string_data +
                          " requires non-empty string desktop");
            return false;
        }
    }
    if ("gnome-extension-enabled" == p_type->string_data) {
        if (nullptr == get_nonempty_string("name") &&
            nullptr == get_nonempty_string("uuid") &&
            nullptr == get_nonempty_string("id")) {
            add_error(list_errors, intent_error_kind_e::schema,
                      s_context + " gnome-extension-enabled requires non-empty string name");
            return false;
        }
    }
    return true;
}

bool validate_catalog(const intent_manifest_o& o_manifest,
                      std::vector<intent_error_o>& list_errors) {
    const json_parse_result_o o_catalog = json_parse(A_INTENT_CATALOG_JSON);
    if (!o_catalog.is_ok) {
        add_error(list_errors, intent_error_kind_e::catalog,
                  "embedded intent catalog is invalid: " + o_catalog.s_error);
        return false;
    }
    const json_value_o* p_namespace = json_object_get(o_catalog.value, "namespace");
    const json_value_o* p_version = json_object_get(o_catalog.value, "version");
    const json_value_o* p_intents = json_object_get(o_catalog.value, "intents");
    if (nullptr == p_namespace || json_value_o::kind_e::string_value != p_namespace->kind ||
        nullptr == p_version || json_value_o::kind_e::string_value != p_version->kind ||
        nullptr == p_intents || json_value_o::kind_e::array_value != p_intents->kind ||
        !p_intents->array_data) {
        add_error(list_errors, intent_error_kind_e::catalog,
                  "embedded intent catalog is malformed");
        return false;
    }
    const std::string s_expected_catalog = p_namespace->string_data + "/" + p_version->string_data;
    if (s_expected_catalog != o_manifest.s_catalog) {
        add_error(list_errors, intent_error_kind_e::catalog,
                  "unknown or incompatible intent catalog: " + o_manifest.s_catalog +
                      "; migration required for " + s_expected_catalog);
        return false;
    }
    std::map<std::string, std::set<std::string>> map_catalog_abilities;
    std::map<std::string, std::set<std::string>> map_catalog_aliases;
    for (const json_value_o& o_intent : p_intents->array_data->items) {
        const json_value_o* p_id = json_object_get(o_intent, "id");
        const json_value_o* p_abilities = json_object_get(o_intent, "abilities");
        if (nullptr == p_id || json_value_o::kind_e::string_value != p_id->kind ||
            nullptr == p_abilities || json_value_o::kind_e::array_value != p_abilities->kind ||
            !p_abilities->array_data) {
            add_error(list_errors, intent_error_kind_e::catalog,
                      "embedded intent catalog is malformed");
            return false;
        }
        std::set<std::string>& set_abilities = map_catalog_abilities[p_id->string_data];
        for (const json_value_o& o_ability : p_abilities->array_data->items) {
            if (json_value_o::kind_e::string_value != o_ability.kind) {
                add_error(list_errors, intent_error_kind_e::catalog,
                          "embedded intent catalog is malformed");
                return false;
            }
            set_abilities.insert(o_ability.string_data);
        }
        const json_value_o* p_aliases = json_object_get(o_intent, "aliases");
        if (nullptr != p_aliases && json_value_o::kind_e::array_value == p_aliases->kind &&
            p_aliases->array_data) {
            std::set<std::string>& set_aliases = map_catalog_aliases[p_id->string_data];
            for (const json_value_o& o_alias : p_aliases->array_data->items) {
                if (json_value_o::kind_e::string_value == o_alias.kind) {
                    set_aliases.insert(o_alias.string_data);
                }
            }
        }
    }
    for (const intent_entry_o& o_entry : o_manifest.list_intents) {
        const auto it_intent = map_catalog_abilities.find(o_entry.s_id);
        if (map_catalog_abilities.end() == it_intent) {
            add_error(list_errors, intent_error_kind_e::catalog,
                      "unknown intent id in catalog: " + o_entry.s_id);
            return false;
        }
        for (const std::string& s_alias : o_entry.list_aliases) {
            const auto it_alias = map_catalog_aliases.find(o_entry.s_id);
            if (map_catalog_aliases.end() == it_alias ||
                it_alias->second.end() == it_alias->second.find(s_alias)) {
                add_error(list_errors, intent_error_kind_e::catalog,
                          "unknown alias for " + o_entry.s_id + ": " + s_alias);
                return false;
            }
        }
        for (const intent_ability_o& o_ability : o_entry.list_abilities) {
            if (it_intent->second.end() == it_intent->second.find(o_ability.s_id)) {
                add_error(list_errors, intent_error_kind_e::catalog,
                          "unknown ability id for " + o_entry.s_id + ": " + o_ability.s_id);
                return false;
            }
        }
    }
    return true;
}

bool validate_provider_catalog_pin(const intent_manifest_o& o_manifest,
                                   const std::string& s_provider_catalog_override,
                                   std::vector<intent_error_o>& list_errors) {
    if (o_manifest.s_provider_catalog.empty()) {
        return true;
    }
    if (!s_provider_catalog_override.empty()) {
        if (s_provider_catalog_override != o_manifest.s_provider_catalog) {
            add_error(list_errors, intent_error_kind_e::catalog,
                      "unknown or incompatible provider catalog: " + o_manifest.s_provider_catalog +
                          "; migration required for " + s_provider_catalog_override);
            return false;
        }
        return true;
    }
    const json_parse_result_o o_parse = json_parse(A_PROVIDER_CATALOG_JSON);
    if (!o_parse.is_ok) {
        add_error(list_errors, intent_error_kind_e::catalog,
                  "embedded provider catalog is malformed: " + o_parse.s_error);
        return false;
    }
    const json_value_o* p_namespace = json_object_get(o_parse.value, "namespace");
    const json_value_o* p_version = json_object_get(o_parse.value, "version");
    if (nullptr == p_namespace || json_value_o::kind_e::string_value != p_namespace->kind ||
        nullptr == p_version || json_value_o::kind_e::string_value != p_version->kind) {
        add_error(list_errors, intent_error_kind_e::catalog,
                  "embedded provider catalog is malformed");
        return false;
    }
    const std::string s_expected = p_namespace->string_data + "/" + p_version->string_data;
    if (s_expected != o_manifest.s_provider_catalog) {
        add_error(list_errors, intent_error_kind_e::catalog,
                  "unknown or incompatible provider catalog: " + o_manifest.s_provider_catalog +
                      "; migration required for " + s_expected);
        return false;
    }
    return true;
}

bool validate_attestations(const intent_manifest_o& o_manifest,
                           std::set<std::string>& set_active_constraints,
                           std::vector<intent_error_o>& list_errors) {
    std::map<std::string, size_t> map_attestations;
    for (size_t i_index = 0; i_index < o_manifest.list_attestations.size(); ++i_index) {
        const intent_attestation_o& o_attestation = o_manifest.list_attestations[i_index];
        const std::string s_context = "manifest.attestations[" + std::to_string(i_index) + "]";
        if (!is_slug(o_attestation.s_id)) {
            add_error(list_errors, intent_error_kind_e::attestation,
                      s_context + ".id must be a slug");
            return false;
        }
        if (map_attestations.count(o_attestation.s_id)) {
            add_error(list_errors, intent_error_kind_e::attestation,
                      "duplicate attestation id: " + o_attestation.s_id);
            return false;
        }
        map_attestations[o_attestation.s_id] = i_index;
        if (!clock_utc_is_valid_date(o_attestation.s_date)) {
            add_error(list_errors, intent_error_kind_e::attestation,
                      s_context + ".date must be an ISO date");
            return false;
        }
        if (!o_attestation.s_expires.empty()) {
            if (!clock_utc_is_valid_date(o_attestation.s_expires)) {
                add_error(list_errors, intent_error_kind_e::attestation,
                          s_context + ".expires must be an ISO date");
                return false;
            }
            int i_compare = 0;
            if (!clock_utc_compare_dates(o_attestation.s_date, o_attestation.s_expires,
                                         i_compare) ||
                0 <= i_compare) {
                add_error(list_errors, intent_error_kind_e::attestation,
                          s_context + ".expires must be after .date");
                return false;
            }
        }
    }

    std::set<std::string> set_superseded;
    for (const intent_attestation_o& o_attestation : o_manifest.list_attestations) {
        if (o_attestation.s_renewed_from.empty()) {
            continue;
        }
        const auto it_target = map_attestations.find(o_attestation.s_renewed_from);
        if (map_attestations.end() == it_target) {
            add_error(list_errors, intent_error_kind_e::attestation,
                      "renewed_from references missing attestation: " +
                          o_attestation.s_renewed_from);
            return false;
        }
        const intent_attestation_o& o_target = o_manifest.list_attestations[it_target->second];
        if (o_target.s_constraint != o_attestation.s_constraint) {
            add_error(list_errors, intent_error_kind_e::attestation,
                      "renewed_from must reference the same constraint");
            return false;
        }
        set_superseded.insert(o_attestation.s_renewed_from);
    }

    for (const intent_attestation_o& o_attestation : o_manifest.list_attestations) {
        std::set<std::string> set_visited;
        std::string s_current = o_attestation.s_id;
        while (!s_current.empty()) {
            if (!set_visited.insert(s_current).second) {
                add_error(list_errors, intent_error_kind_e::attestation,
                          "cyclic renewed_from chain involving: " + o_attestation.s_id);
                return false;
            }
            const auto it_current = map_attestations.find(s_current);
            if (map_attestations.end() == it_current) {
                break;
            }
            s_current = o_manifest.list_attestations[it_current->second].s_renewed_from;
        }
    }

    std::map<std::string, std::string> map_active_constraint;
    for (const intent_attestation_o& o_attestation : o_manifest.list_attestations) {
        if (set_superseded.count(o_attestation.s_id)) {
            continue;
        }
        const auto it_active = map_active_constraint.find(o_attestation.s_constraint);
        if (map_active_constraint.end() != it_active) {
            add_error(list_errors, intent_error_kind_e::attestation,
                      "multiple active attestations for constraint: " + o_attestation.s_constraint);
            return false;
        }
        map_active_constraint[o_attestation.s_constraint] = o_attestation.s_id;
        set_active_constraints.insert(o_attestation.s_constraint);
    }
    return true;
}

bool validate_checks(const intent_manifest_o& o_manifest,
                     std::set<std::string>& set_check_constraints,
                     std::vector<intent_error_o>& list_errors) {
    size_t i_check = 0;
    for (const json_value_o& o_check : o_manifest.list_checks) {
        std::string s_constraint;
        const std::string s_context = "manifest.checks[" + std::to_string(i_check) + "]";
        if (!validate_check(o_check, s_context, list_errors, s_constraint)) {
            return false;
        }
        if (!s_constraint.empty()) {
            set_check_constraints.insert(s_constraint);
        }
        ++i_check;
    }
    for (size_t i_intent = 0; i_intent < o_manifest.list_intents.size(); ++i_intent) {
        const intent_entry_o& o_entry = o_manifest.list_intents[i_intent];
        for (size_t i_ability = 0; i_ability < o_entry.list_abilities.size(); ++i_ability) {
            const intent_ability_o& o_ability = o_entry.list_abilities[i_ability];
            for (size_t i_index = 0; i_index < o_ability.list_checks.size(); ++i_index) {
                std::string s_constraint;
                const std::string s_context = "manifest.intents[" + std::to_string(i_intent) +
                                              "].abilities[" + std::to_string(i_ability) +
                                              "].checks[" + std::to_string(i_index) + "]";
                if (!validate_check(o_ability.list_checks[i_index], s_context, list_errors,
                                    s_constraint)) {
                    return false;
                }
                if (!s_constraint.empty()) {
                    set_check_constraints.insert(s_constraint);
                }
            }
        }
    }
    return true;
}

bool validate_constraints(const intent_manifest_o& o_manifest,
                          const std::set<std::string>& set_active_constraints,
                          const std::set<std::string>& set_check_constraints,
                          std::vector<intent_error_o>& list_errors) {
    if (!o_manifest.constraints.object_data) {
        add_error(list_errors, intent_error_kind_e::constraint,
                  "manifest.constraints must be an object");
        return false;
    }
    for (const auto& o_field : o_manifest.constraints.object_data->fields) {
        if (json_value_o::kind_e::string_value != o_field.second.kind) {
            continue;
        }
        if ("required" != o_field.second.string_data) {
            continue;
        }
        if (!set_check_constraints.count(o_field.first) &&
            !set_active_constraints.count(o_field.first)) {
            add_error(list_errors, intent_error_kind_e::constraint,
                      "required constraint has no backing check or active attestation: " +
                          o_field.first);
            return false;
        }
    }
    return true;
}

bool validate_data(const intent_manifest_o& o_manifest, std::vector<intent_error_o>& list_errors) {
    if (json_value_o::kind_e::object_value != o_manifest.data.kind ||
        !o_manifest.data.object_data) {
        add_error(list_errors, intent_error_kind_e::schema, "manifest.data must be an object");
        return false;
    }
    const json_value_o* p_backups = json_object_get(o_manifest.data, "backups");
    if (nullptr == p_backups) {
        return true;
    }
    if (json_value_o::kind_e::array_value != p_backups->kind || !p_backups->array_data) {
        add_error(list_errors, intent_error_kind_e::schema,
                  "manifest.data.backups must be an array");
        return false;
    }
    for (const json_value_o& o_backup : p_backups->array_data->items) {
        if (json_value_o::kind_e::object_value != o_backup.kind || !o_backup.object_data) {
            add_error(list_errors, intent_error_kind_e::schema,
                      "manifest.data.backups entries must be objects");
            return false;
        }
        for (const char* p_key : {"id", "tool", "target"}) {
            const json_value_o* p_value = json_object_get(o_backup, p_key);
            if (nullptr == p_value || json_value_o::kind_e::string_value != p_value->kind ||
                p_value->string_data.empty()) {
                add_error(list_errors, intent_error_kind_e::schema,
                          std::string("manifest.data.backups entry is missing string field: ") +
                              p_key);
                return false;
            }
        }
    }
    return true;
}

intent_validate_result_o make_result_failure(std::vector<intent_error_o> list_errors) {
    intent_validate_result_o result;
    result.is_ok = false;
    result.list_errors = std::move(list_errors);
    return result;
}

} // namespace

intent_validate_result_o intent_schema_validate(const json_value_o& o_root,
                                                const std::string& s_provider_catalog_id) {
    intent_validate_result_o result;
    intent_manifest_o o_manifest;
    if (!intent_model_from_json(o_root, o_manifest, result.list_errors)) {
        result.is_ok = false;
        return result;
    }
    if ("intent/v0" != o_manifest.s_schema) {
        add_error(result.list_errors, intent_error_kind_e::schema,
                  "unknown manifest schema: " + o_manifest.s_schema + "; migration required");
        return make_result_failure(std::move(result.list_errors));
    }
    if (o_manifest.s_host.empty()) {
        add_error(result.list_errors, intent_error_kind_e::schema,
                  "manifest.host must not be empty");
        return make_result_failure(std::move(result.list_errors));
    }
    if (!clock_utc_is_valid_date(o_manifest.s_approved_on)) {
        add_error(result.list_errors, intent_error_kind_e::schema,
                  "manifest.approved_on must be an ISO date");
        return make_result_failure(std::move(result.list_errors));
    }
    if (o_manifest.s_rule_catalog.empty()) {
        add_error(result.list_errors, intent_error_kind_e::schema,
                  "manifest.rule_catalog must not be empty");
        return make_result_failure(std::move(result.list_errors));
    }

    std::set<std::string> set_intent_ids;
    std::set<std::string> set_aliases;
    std::set<std::string> set_ability_ids;
    for (const intent_entry_o& o_entry : o_manifest.list_intents) {
        if (!is_slug(o_entry.s_id)) {
            add_error(result.list_errors, intent_error_kind_e::schema,
                      "intent id must be a slug: " + o_entry.s_id);
            return make_result_failure(std::move(result.list_errors));
        }
        if (!set_intent_ids.insert(o_entry.s_id).second) {
            add_error(result.list_errors, intent_error_kind_e::schema,
                      "duplicate intent id: " + o_entry.s_id);
            return make_result_failure(std::move(result.list_errors));
        }
        if (o_entry.s_title.empty()) {
            add_error(result.list_errors, intent_error_kind_e::schema,
                      "intent title must not be empty: " + o_entry.s_id);
            return make_result_failure(std::move(result.list_errors));
        }
        for (const std::string& s_alias : o_entry.list_aliases) {
            if (!is_alias(s_alias)) {
                add_error(result.list_errors, intent_error_kind_e::schema,
                          "intent alias must match INTENT-<digits>: " + s_alias);
                return make_result_failure(std::move(result.list_errors));
            }
            if (!set_aliases.insert(s_alias).second) {
                add_error(result.list_errors, intent_error_kind_e::schema,
                          "duplicate intent alias: " + s_alias);
                return make_result_failure(std::move(result.list_errors));
            }
        }
        for (const intent_ability_o& o_ability : o_entry.list_abilities) {
            if (!is_slug(o_ability.s_id)) {
                add_error(result.list_errors, intent_error_kind_e::schema,
                          "ability id must be a slug: " + o_ability.s_id);
                return make_result_failure(std::move(result.list_errors));
            }
            if (!set_ability_ids.insert(o_ability.s_id).second) {
                add_error(result.list_errors, intent_error_kind_e::schema,
                          "duplicate ability id: " + o_ability.s_id);
                return make_result_failure(std::move(result.list_errors));
            }
        }
    }

    if (!validate_catalog(o_manifest, result.list_errors)) {
        return make_result_failure(std::move(result.list_errors));
    }
    if (!validate_provider_catalog_pin(o_manifest, s_provider_catalog_id, result.list_errors)) {
        return make_result_failure(std::move(result.list_errors));
    }
    std::set<std::string> set_active_constraints;
    if (!validate_attestations(o_manifest, set_active_constraints, result.list_errors)) {
        return make_result_failure(std::move(result.list_errors));
    }
    std::set<std::string> set_check_constraints;
    if (!validate_checks(o_manifest, set_check_constraints, result.list_errors)) {
        return make_result_failure(std::move(result.list_errors));
    }
    if (!validate_constraints(o_manifest, set_active_constraints, set_check_constraints,
                              result.list_errors)) {
        return make_result_failure(std::move(result.list_errors));
    }
    if (!validate_data(o_manifest, result.list_errors)) {
        return make_result_failure(std::move(result.list_errors));
    }

    std::set<std::string> set_secret_ids;
    for (const intent_secret_o& o_secret : o_manifest.list_secrets) {
        if (!is_secret_id(o_secret.s_id)) {
            add_error(result.list_errors, intent_error_kind_e::schema,
                      "secret id is invalid: " + o_secret.s_id);
            return make_result_failure(std::move(result.list_errors));
        }
        if (!set_secret_ids.insert(o_secret.s_id).second) {
            add_error(result.list_errors, intent_error_kind_e::schema,
                      "duplicate secret id: " + o_secret.s_id);
            return make_result_failure(std::move(result.list_errors));
        }
        if (o_secret.s_purpose.empty()) {
            add_error(result.list_errors, intent_error_kind_e::schema,
                      "secret purpose must not be empty: " + o_secret.s_id);
            return make_result_failure(std::move(result.list_errors));
        }
    }

    result.manifest = std::move(o_manifest);
    result.s_canonical_json = json_write_canonical(o_root);
    if (result.s_canonical_json.empty()) {
        add_error(result.list_errors, intent_error_kind_e::schema,
                  "manifest cannot be serialized canonically");
        return make_result_failure(std::move(result.list_errors));
    }
    result.s_checksum_sha256 = checksum_sha256_hex(result.s_canonical_json);
    result.is_ok = true;
    return result;
}

intent_validate_result_o intent_validate_text(const std::string& s_text,
                                              const std::string& s_provider_catalog_id) {
    const json_parse_result_o o_parse = json_parse(s_text);
    if (!o_parse.is_ok) {
        std::vector<intent_error_o> list_errors;
        add_error(list_errors, intent_error_kind_e::schema,
                  "malformed JSON at offset " + std::to_string(o_parse.i_error_offset) + ": " +
                      o_parse.s_error);
        return make_result_failure(std::move(list_errors));
    }
    return intent_schema_validate(o_parse.value, s_provider_catalog_id);
}

intent_validate_result_o intent_validate_file(const std::string& s_path,
                                              const std::string& s_provider_catalog_id) {
    std::string s_text;
    std::string s_error;
    if (!intent_manifest_read_file_text(s_path, s_text, s_error)) {
        std::vector<intent_error_o> list_errors;
        add_error(list_errors, intent_error_kind_e::io, s_error);
        return make_result_failure(std::move(list_errors));
    }
    return intent_validate_text(s_text, s_provider_catalog_id);
}

} // namespace intent
