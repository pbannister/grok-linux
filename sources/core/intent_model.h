#ifndef INTENT_CORE_INTENT_MODEL_H
#define INTENT_CORE_INTENT_MODEL_H

#include "core/intent_result.h"
#include "util/json.h"

#include <string>
#include <vector>

namespace intent {

struct intent_check_o {
    std::string s_id;
    std::string s_type;
    std::string s_constraint;
    json_value_o raw;
};

struct intent_ability_o {
    std::string s_id;
    std::vector<std::string> list_provider_hints;
    std::vector<json_value_o> list_checks;
};

struct intent_entry_o {
    std::string s_id;
    std::vector<std::string> list_aliases;
    std::string s_title;
    bool is_required = false;
    std::vector<intent_ability_o> list_abilities;
    json_value_o preferences;
};

struct intent_attestation_o {
    std::string s_id;
    std::string s_constraint;
    std::string s_subject;
    std::string s_owner;
    std::string s_date;
    std::string s_expires;
    std::string s_evidence;
    std::string s_renewed_from;
};

struct intent_secret_o {
    std::string s_id;
    std::string s_purpose;
    bool is_required = false;
};

struct intent_manifest_o {
    std::string s_schema;
    std::string s_catalog;
    std::string s_rule_catalog;
    std::string s_provider_catalog;
    std::string s_host;
    std::string s_approved_on;
    std::vector<intent_entry_o> list_intents;
    json_value_o constraints;
    std::vector<intent_attestation_o> list_attestations;
    std::vector<intent_secret_o> list_secrets;
    json_value_o data;
    std::vector<json_value_o> list_checks;
};

bool intent_model_from_json(const json_value_o& o_root, intent_manifest_o& o_manifest,
                            std::vector<intent_error_o>& list_errors);

} // namespace intent

#endif // INTENT_CORE_INTENT_MODEL_H
