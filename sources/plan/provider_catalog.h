#ifndef INTENT_PLAN_PROVIDER_CATALOG_H
#define INTENT_PLAN_PROVIDER_CATALOG_H

#include "core/intent_result.h"

#include <string>
#include <vector>

namespace intent {

struct provider_entry_o {
    std::string s_id;
    std::string s_ability;
    std::string s_distro;
    std::string s_provider;
    std::string s_package;
    std::string s_app_layer;
    std::string s_version_floor;
    bool is_proprietary = false;
};

struct provider_catalog_o {
    std::string s_schema;
    std::string s_namespace;
    std::string s_version;
    std::vector<provider_entry_o> list_providers;
};

bool provider_catalog_load_embedded(provider_catalog_o& o_catalog,
                                    std::vector<intent_error_o>& list_errors);

} // namespace intent

#endif // INTENT_PLAN_PROVIDER_CATALOG_H
