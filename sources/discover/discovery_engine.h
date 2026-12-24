#ifndef INTENT_DISCOVER_DISCOVERY_ENGINE_H
#define INTENT_DISCOVER_DISCOVERY_ENGINE_H

#include "util/json.h"

#include <string>

namespace intent {

struct intent_discovery_result_o {
    bool is_ok = false;
    json_value_o proposal;
    std::string s_error;
};

std::string discovery_sanitize_text(const std::string& s_text);
intent_discovery_result_o intent_discovery_run(const std::string& s_host_root);

} // namespace intent

#endif // INTENT_DISCOVER_DISCOVERY_ENGINE_H
