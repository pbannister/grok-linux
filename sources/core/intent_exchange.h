#ifndef INTENT_CORE_INTENT_EXCHANGE_H
#define INTENT_CORE_INTENT_EXCHANGE_H

#include "core/intent_schema.h"

#include <string>

namespace intent {

struct intent_export_result_o {
    bool is_ok = false;
    std::string s_manifest_path;
    std::string s_checksum_path;
    std::string s_error;
};

struct intent_import_result_o {
    bool is_ok = false;
    intent_validate_result_o validation;
    std::string s_manifest_path;
    std::string s_error;
};

intent_export_result_o intent_exchange_export(const intent_validate_result_o& o_valid,
                                              const std::string& s_output_path,
                                              bool is_output_explicit,
                                              const std::string& s_checksum_path,
                                              bool is_checksum_explicit);
intent_import_result_o intent_exchange_import(const std::string& s_input_path,
                                              const std::string& s_checksum_path,
                                              const std::string& s_provider_catalog_id = "");

} // namespace intent

#endif // INTENT_CORE_INTENT_EXCHANGE_H
