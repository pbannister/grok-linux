#ifndef INTENT_CHECK_INTENT_DIFF_H
#define INTENT_CHECK_INTENT_DIFF_H

#include "check/intent_check.h"
#include "core/intent_model.h"
#include "util/json.h"

#include <string>

namespace intent {

struct intent_diff_result_o {
    bool is_ok = false;
    bool has_drift = false;
    json_value_o report;
    std::string s_error;
};

intent_diff_result_o intent_diff_run(const intent_manifest_o& o_manifest,
                                     const std::string& s_manifest_checksum,
                                     const std::string& s_today,
                                     const std::string& s_host_root = "/");

} // namespace intent

#endif // INTENT_CHECK_INTENT_DIFF_H
