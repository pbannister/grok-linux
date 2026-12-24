#include "core/intent_model.h"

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

const json_value_o* get_field(const json_value_o& o_object, const std::string& s_key) {
    return json_object_get(o_object, s_key);
}

bool require_object(const json_value_o* p_value, const std::string& s_context,
                    std::vector<intent_error_o>& list_errors) {
    if (nullptr == p_value || json_value_o::kind_e::object_value != p_value->kind ||
        !p_value->object_data) {
        add_error(list_errors, intent_error_kind_e::schema, s_context + " must be an object");
        return false;
    }
    return true;
}

bool require_array(const json_value_o* p_value, const std::string& s_context,
                   std::vector<intent_error_o>& list_errors) {
    if (nullptr == p_value || json_value_o::kind_e::array_value != p_value->kind ||
        !p_value->array_data) {
        add_error(list_errors, intent_error_kind_e::schema, s_context + " must be an array");
        return false;
    }
    return true;
}

bool require_string_field(const json_value_o& o_object, const std::string& s_key,
                          const std::string& s_context, std::string& s_value,
                          std::vector<intent_error_o>& list_errors, bool is_required) {
    const json_value_o* p_value = get_field(o_object, s_key);
    if (nullptr == p_value) {
        if (is_required) {
            add_error(list_errors, intent_error_kind_e::schema,
                      s_context + " is missing required field: " + s_key);
            return false;
        }
        s_value.clear();
        return true;
    }
    if (json_value_o::kind_e::string_value != p_value->kind) {
        add_error(list_errors, intent_error_kind_e::schema,
                  s_context + "." + s_key + " must be a string");
        return false;
    }
    s_value = p_value->string_data;
    return true;
}

bool parse_string_array(const json_value_o& o_object, const std::string& s_key,
                        const std::string& s_context, std::vector<std::string>& list_values,
                        std::vector<intent_error_o>& list_errors) {
    const json_value_o* p_value = get_field(o_object, s_key);
    if (nullptr == p_value) {
        return true;
    }
    if (!require_array(p_value, s_context + "." + s_key, list_errors)) {
        return false;
    }
    for (const json_value_o& o_item : p_value->array_data->items) {
        if (json_value_o::kind_e::string_value != o_item.kind) {
            add_error(list_errors, intent_error_kind_e::schema,
                      s_context + "." + s_key + " entries must be strings");
            return false;
        }
        list_values.push_back(o_item.string_data);
    }
    return true;
}

void collect_checks(const json_value_o& o_owner, const std::string& s_context,
                    std::vector<json_value_o>& list_checks,
                    std::vector<intent_error_o>& list_errors);
void collect_checks(const json_value_o& o_owner, const std::string& s_context,
                    std::vector<json_value_o>& list_checks,
                    std::vector<intent_error_o>& list_errors) {
    const json_value_o* p_checks = get_field(o_owner, "checks");
    if (nullptr == p_checks) {
        return;
    }
    if (!require_array(p_checks, s_context + ".checks", list_errors)) {
        return;
    }
    for (const json_value_o& o_check : p_checks->array_data->items) {
        list_checks.push_back(o_check);
    }
}

bool parse_ability(const json_value_o& o_ability, const std::string& s_context,
                   intent_ability_o& o_model, std::vector<intent_error_o>& list_errors) {
    if (!require_object(&o_ability, s_context, list_errors)) {
        return false;
    }
    if (!require_string_field(o_ability, "id", s_context, o_model.s_id, list_errors, true)) {
        return false;
    }
    parse_string_array(o_ability, "provider_hints", s_context, o_model.list_provider_hints,
                       list_errors);
    collect_checks(o_ability, s_context, o_model.list_checks, list_errors);
    return true;
}

bool parse_intent(const json_value_o& o_intent, const std::string& s_context,
                  intent_entry_o& o_model, std::vector<intent_error_o>& list_errors) {
    if (!require_object(&o_intent, s_context, list_errors)) {
        return false;
    }
    if (!require_string_field(o_intent, "id", s_context, o_model.s_id, list_errors, true) ||
        !require_string_field(o_intent, "title", s_context, o_model.s_title, list_errors, true)) {
        return false;
    }
    parse_string_array(o_intent, "aliases", s_context, o_model.list_aliases, list_errors);
    const json_value_o* p_required = get_field(o_intent, "required");
    if (nullptr == p_required || json_value_o::kind_e::boolean_value != p_required->kind) {
        add_error(list_errors, intent_error_kind_e::schema,
                  s_context + " must have boolean field: required");
        return false;
    }
    o_model.is_required = p_required->boolean_data;
    const json_value_o* p_abilities = get_field(o_intent, "abilities");
    if (!require_array(p_abilities, s_context + ".abilities", list_errors)) {
        return false;
    }
    if (p_abilities->array_data->items.empty()) {
        add_error(list_errors, intent_error_kind_e::schema,
                  s_context + ".abilities must not be empty");
        return false;
    }
    size_t i_ability = 0;
    for (const json_value_o& o_ability : p_abilities->array_data->items) {
        intent_ability_o o_ability_model;
        const std::string s_ability_context =
            s_context + ".abilities[" + std::to_string(i_ability) + "]";
        if (!parse_ability(o_ability, s_ability_context, o_ability_model, list_errors)) {
            return false;
        }
        o_model.list_abilities.push_back(std::move(o_ability_model));
        ++i_ability;
    }
    const json_value_o* p_preferences = get_field(o_intent, "preferences");
    if (nullptr != p_preferences) {
        if (!require_object(p_preferences, s_context + ".preferences", list_errors)) {
            return false;
        }
        o_model.preferences = *p_preferences;
    } else {
        o_model.preferences = json_make_object();
    }
    return true;
}

bool parse_attestation(const json_value_o& o_attestation, const std::string& s_context,
                       intent_attestation_o& o_model, std::vector<intent_error_o>& list_errors) {
    if (!require_object(&o_attestation, s_context, list_errors)) {
        return false;
    }
    if (!require_string_field(o_attestation, "id", s_context, o_model.s_id, list_errors, true) ||
        !require_string_field(o_attestation, "constraint", s_context, o_model.s_constraint,
                              list_errors, true) ||
        !require_string_field(o_attestation, "subject", s_context, o_model.s_subject, list_errors,
                              true) ||
        !require_string_field(o_attestation, "owner", s_context, o_model.s_owner, list_errors,
                              true) ||
        !require_string_field(o_attestation, "date", s_context, o_model.s_date, list_errors,
                              true) ||
        !require_string_field(o_attestation, "evidence", s_context, o_model.s_evidence, list_errors,
                              true)) {
        return false;
    }
    require_string_field(o_attestation, "expires", s_context, o_model.s_expires, list_errors,
                         false);
    require_string_field(o_attestation, "renewed_from", s_context, o_model.s_renewed_from,
                         list_errors, false);
    return true;
}

bool parse_secret(const json_value_o& o_secret, const std::string& s_context,
                  intent_secret_o& o_model, std::vector<intent_error_o>& list_errors) {
    if (!require_object(&o_secret, s_context, list_errors)) {
        return false;
    }
    for (const auto& o_field : o_secret.object_data->fields) {
        const std::string& s_key = o_field.first;
        if ("id" != s_key && "purpose" != s_key && "required" != s_key) {
            add_error(list_errors, intent_error_kind_e::schema,
                      s_context + " contains unsupported secret field: " + s_key);
            return false;
        }
    }
    if (!require_string_field(o_secret, "id", s_context, o_model.s_id, list_errors, true) ||
        !require_string_field(o_secret, "purpose", s_context, o_model.s_purpose, list_errors,
                              true)) {
        return false;
    }
    const json_value_o* p_required = get_field(o_secret, "required");
    if (nullptr == p_required || json_value_o::kind_e::boolean_value != p_required->kind) {
        add_error(list_errors, intent_error_kind_e::schema,
                  s_context + " must have boolean field: required");
        return false;
    }
    o_model.is_required = p_required->boolean_data;
    return true;
}

} // namespace

bool intent_model_from_json(const json_value_o& o_root, intent_manifest_o& o_manifest,
                            std::vector<intent_error_o>& list_errors) {
    if (!require_object(&o_root, "manifest", list_errors)) {
        return false;
    }
    static const char* const a_allowed_top_fields[] = {
        "schema",      "catalog",      "rule_catalog", "host", "approved_on", "intents",
        "constraints", "attestations", "secrets",      "data", "checks",      "provider_catalog",
    };
    for (const auto& o_field : o_root.object_data->fields) {
        bool is_known = false;
        for (const char* p_allowed : a_allowed_top_fields) {
            if (o_field.first == p_allowed) {
                is_known = true;
                break;
            }
        }
        if (!is_known) {
            add_error(list_errors, intent_error_kind_e::schema,
                      "manifest contains unsupported top-level field: " + o_field.first);
            return false;
        }
    }
    if (!require_string_field(o_root, "schema", "manifest", o_manifest.s_schema, list_errors,
                              true) ||
        !require_string_field(o_root, "catalog", "manifest", o_manifest.s_catalog, list_errors,
                              true) ||
        !require_string_field(o_root, "rule_catalog", "manifest", o_manifest.s_rule_catalog,
                              list_errors, true) ||
        !require_string_field(o_root, "host", "manifest", o_manifest.s_host, list_errors, true) ||
        !require_string_field(o_root, "approved_on", "manifest", o_manifest.s_approved_on,
                              list_errors, true)) {
        return false;
    }

    require_string_field(o_root, "provider_catalog", "manifest", o_manifest.s_provider_catalog,
                         list_errors, false);

    const json_value_o* p_intents = get_field(o_root, "intents");
    if (!require_array(p_intents, "manifest.intents", list_errors)) {
        return false;
    }
    if (p_intents->array_data->items.empty()) {
        add_error(list_errors, intent_error_kind_e::schema, "manifest.intents must not be empty");
        return false;
    }
    size_t i_intent = 0;
    for (const json_value_o& o_intent : p_intents->array_data->items) {
        intent_entry_o o_entry;
        const std::string s_context = "manifest.intents[" + std::to_string(i_intent) + "]";
        if (!parse_intent(o_intent, s_context, o_entry, list_errors)) {
            return false;
        }
        o_manifest.list_intents.push_back(std::move(o_entry));
        ++i_intent;
    }

    const json_value_o* p_constraints = get_field(o_root, "constraints");
    if (!require_object(p_constraints, "manifest.constraints", list_errors)) {
        return false;
    }
    o_manifest.constraints = *p_constraints;

    const json_value_o* p_attestations = get_field(o_root, "attestations");
    if (!require_array(p_attestations, "manifest.attestations", list_errors)) {
        return false;
    }
    size_t i_attestation = 0;
    for (const json_value_o& o_attestation : p_attestations->array_data->items) {
        intent_attestation_o o_model;
        const std::string s_context =
            "manifest.attestations[" + std::to_string(i_attestation) + "]";
        if (!parse_attestation(o_attestation, s_context, o_model, list_errors)) {
            return false;
        }
        o_manifest.list_attestations.push_back(std::move(o_model));
        ++i_attestation;
    }

    const json_value_o* p_secrets = get_field(o_root, "secrets");
    if (!require_array(p_secrets, "manifest.secrets", list_errors)) {
        return false;
    }
    size_t i_secret = 0;
    for (const json_value_o& o_secret : p_secrets->array_data->items) {
        intent_secret_o o_model;
        const std::string s_context = "manifest.secrets[" + std::to_string(i_secret) + "]";
        if (!parse_secret(o_secret, s_context, o_model, list_errors)) {
            return false;
        }
        o_manifest.list_secrets.push_back(std::move(o_model));
        ++i_secret;
    }

    const json_value_o* p_data = get_field(o_root, "data");
    if (!require_object(p_data, "manifest.data", list_errors)) {
        return false;
    }
    o_manifest.data = *p_data;

    const json_value_o* p_checks = get_field(o_root, "checks");
    if (nullptr != p_checks) {
        if (!require_array(p_checks, "manifest.checks", list_errors)) {
            return false;
        }
        for (const json_value_o& o_check : p_checks->array_data->items) {
            o_manifest.list_checks.push_back(o_check);
        }
    }

    return true;
}

} // namespace intent
