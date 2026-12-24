#ifndef INTENT_CHECK_PROBE_RUNNER_H
#define INTENT_CHECK_PROBE_RUNNER_H

#include "util/json.h"

#include <string>

namespace intent {

struct probe_result_o {
    std::string s_status = "UNKNOWN";
    std::string s_evidence;
    json_value_o command;
    std::string s_timestamp;
};

probe_result_o probe_runner_run(const json_value_o& o_check, const std::string& s_today,
                                const std::string& s_host_root = "/");

} // namespace intent

#endif // INTENT_CHECK_PROBE_RUNNER_H
