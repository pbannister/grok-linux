#ifndef INTENT_DISCOVER_SERVICE_PROBE_H
#define INTENT_DISCOVER_SERVICE_PROBE_H

#include <string>
#include <vector>

namespace intent {

std::vector<std::string> service_probe_run(const std::string& s_host_root);

} // namespace intent

#endif // INTENT_DISCOVER_SERVICE_PROBE_H
