#ifndef INTENT_CHECK_INTENT_CHECK_H
#define INTENT_CHECK_INTENT_CHECK_H

#include "core/intent_model.h"
#include "util/json.h"

#include <string>

namespace intent {

struct intent_check_result_o {
    bool is_ok = false;
    bool has_failure = false;
    std::string s_status;
    json_value_o report;
};

intent_check_result_o intent_check_run(const intent_manifest_o& o_manifest,
                                       const std::string& s_manifest_checksum,
                                       const std::string& s_today,
                                       const std::string& s_host_root = "/");

} // namespace intent

#endif // INTENT_CHECK_INTENT_CHECK_H
