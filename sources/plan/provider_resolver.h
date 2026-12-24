#ifndef INTENT_PLAN_PROVIDER_RESOLVER_H
#define INTENT_PLAN_PROVIDER_RESOLVER_H

#include "core/intent_model.h"
#include "plan/provider_catalog.h"

#include <string>

namespace intent {

struct provider_resolution_o {
    bool is_found = false;
    bool is_conflict = false;
    provider_entry_o provider;
    std::string s_reason;
    std::string s_error;
};

provider_resolution_o provider_resolve(const provider_catalog_o& o_catalog,
                                       const std::string& s_distro,
                                       const intent_ability_o& o_ability);

} // namespace intent

#endif // INTENT_PLAN_PROVIDER_RESOLVER_H
