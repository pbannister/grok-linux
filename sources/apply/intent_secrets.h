#ifndef INTENT_APPLY_INTENT_SECRETS_H
#define INTENT_APPLY_INTENT_SECRETS_H

#include "core/intent_model.h"
#include "util/json.h"

#include <map>
#include <string>
#include <vector>

namespace intent {

struct intent_secrets_result_o {
    bool is_ok = false;
    bool is_valid = false;
    std::vector<std::string> list_errors;
    std::vector<std::string> list_missing_required;
    json_value_o report;
};

struct intent_secrets_values_o {
    bool is_ok = false;
    std::map<std::string, std::string> map_values;
    std::string s_error;
};

std::string intent_secrets_default_path();
intent_secrets_values_o intent_secrets_load_values(const std::string& s_path,
                                                   const intent_manifest_o& o_manifest,
                                                   bool is_allow_insecure = false);
intent_secrets_result_o intent_secrets_check_file(const std::string& s_path,
                                                  const intent_manifest_o& o_manifest,
                                                  bool is_allow_insecure = false);
intent_secrets_result_o intent_secrets_template(const intent_manifest_o& o_manifest,
                                                const std::string& s_output_path);
intent_secrets_result_o intent_secrets_set(const std::string& s_path, const std::string& s_id,
                                           const std::string& s_value);

} // namespace intent

#endif // INTENT_APPLY_INTENT_SECRETS_H
