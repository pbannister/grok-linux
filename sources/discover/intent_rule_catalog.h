#ifndef INTENT_DISCOVER_INTENT_RULE_CATALOG_H
#define INTENT_DISCOVER_INTENT_RULE_CATALOG_H

#include "core/intent_result.h"

#include <string>
#include <vector>

namespace intent {

struct intent_rule_o {
    std::string s_id;
    std::string s_kind;
    std::string s_intent;
    std::string s_title;
    std::string s_pattern;
    std::string s_confidence;
};

struct intent_rule_catalog_o {
    std::string s_schema;
    std::string s_namespace;
    std::string s_version;
    std::vector<intent_rule_o> list_rules;
};

bool intent_rule_catalog_load_embedded(intent_rule_catalog_o& o_catalog,
                                       std::vector<intent_error_o>& list_errors);
bool intent_rule_matches(const intent_rule_o& o_rule, const std::string& s_evidence);

} // namespace intent

#endif // INTENT_DISCOVER_INTENT_RULE_CATALOG_H
