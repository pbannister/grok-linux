#include "discover/intent_rule_catalog.h"

#include "intent_rules_data.h"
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
                std::vector<intent_error_o>& list_errors) {
    const json_value_o* p_value = json_object_get(o_object, s_key);
    if (nullptr == p_value || json_value_o::kind_e::string_value != p_value->kind ||
        p_value->string_data.empty()) {
        add_error(list_errors, "intent rule catalog missing string field: " + s_key);
        return false;
    }
    s_value = p_value->string_data;
    return true;
}

} // namespace

bool intent_rule_catalog_load_embedded(intent_rule_catalog_o& o_catalog,
                                       std::vector<intent_error_o>& list_errors) {
    const json_parse_result_o o_parse = json_parse(A_INTENT_RULES_JSON);
    if (!o_parse.is_ok) {
        add_error(list_errors, "embedded intent rule catalog is malformed: " + o_parse.s_error);
        return false;
    }
    if (!get_string(o_parse.value, "schema", o_catalog.s_schema, list_errors) ||
        !get_string(o_parse.value, "namespace", o_catalog.s_namespace, list_errors) ||
        !get_string(o_parse.value, "version", o_catalog.s_version, list_errors)) {
        return false;
    }
    const json_value_o* p_rules = json_object_get(o_parse.value, "rules");
    if (nullptr == p_rules || json_value_o::kind_e::array_value != p_rules->kind ||
        !p_rules->array_data) {
        add_error(list_errors, "intent rule catalog has no rules array");
        return false;
    }
    for (const json_value_o& o_rule : p_rules->array_data->items) {
        if (json_value_o::kind_e::object_value != o_rule.kind || !o_rule.object_data) {
            add_error(list_errors, "intent rule catalog entry must be an object");
            return false;
        }
        intent_rule_o o_entry;
        if (!get_string(o_rule, "id", o_entry.s_id, list_errors) ||
            !get_string(o_rule, "kind", o_entry.s_kind, list_errors) ||
            !get_string(o_rule, "intent", o_entry.s_intent, list_errors) ||
            !get_string(o_rule, "title", o_entry.s_title, list_errors) ||
            !get_string(o_rule, "pattern", o_entry.s_pattern, list_errors) ||
            !get_string(o_rule, "confidence", o_entry.s_confidence, list_errors)) {
            return false;
        }
        if ("intent" != o_entry.s_kind && "residue" != o_entry.s_kind) {
            add_error(list_errors, "intent rule kind must be intent or residue: " + o_entry.s_kind);
            return false;
        }
        o_catalog.list_rules.push_back(std::move(o_entry));
    }
    return true;
}

bool intent_rule_matches(const intent_rule_o& o_rule, const std::string& s_evidence) {
    if (o_rule.s_pattern.empty()) {
        return false;
    }
    if ('*' == o_rule.s_pattern.back()) {
        return 0 == s_evidence.compare(0, o_rule.s_pattern.size() - 1,
                                       o_rule.s_pattern.substr(0, o_rule.s_pattern.size() - 1));
    }
    return o_rule.s_pattern == s_evidence;
}

} // namespace intent
