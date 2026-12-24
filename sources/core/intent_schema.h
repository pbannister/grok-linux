#ifndef INTENT_CORE_INTENT_SCHEMA_H
#define INTENT_CORE_INTENT_SCHEMA_H

#include "core/intent_model.h"
#include "core/intent_result.h"
#include "util/json.h"

#include <string>
#include <vector>

namespace intent {

struct intent_validate_result_o {
    bool is_ok = false;
    intent_manifest_o manifest;
    std::string s_canonical_json;
    std::string s_checksum_sha256;
    std::vector<intent_error_o> list_errors;
};

intent_validate_result_o intent_schema_validate(const json_value_o& o_root,
                                                const std::string& s_provider_catalog_id = "");
intent_validate_result_o intent_validate_text(const std::string& s_text,
                                              const std::string& s_provider_catalog_id = "");
intent_validate_result_o intent_validate_file(const std::string& s_path,
                                              const std::string& s_provider_catalog_id = "");

} // namespace intent

#endif // INTENT_CORE_INTENT_SCHEMA_H
