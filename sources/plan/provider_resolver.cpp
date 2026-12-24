#include "plan/provider_resolver.h"

#include <string>

namespace intent {

provider_resolution_o provider_resolve(const provider_catalog_o& o_catalog,
                                       const std::string& s_distro,
                                       const intent_ability_o& o_ability) {
    provider_resolution_o o_result;
    for (const std::string& s_hint : o_ability.list_provider_hints) {
        for (const provider_entry_o& o_provider : o_catalog.list_providers) {
            if (o_provider.s_distro != s_distro || o_provider.s_ability != o_ability.s_id) {
                continue;
            }
            if (o_provider.s_id == s_hint || o_provider.s_package == s_hint ||
                o_provider.s_provider == s_hint) {
                o_result.is_found = true;
                o_result.provider = o_provider;
                o_result.s_reason = "provider hint";
                return o_result;
            }
        }
    }
    for (const provider_entry_o& o_provider : o_catalog.list_providers) {
        if (o_provider.s_distro == s_distro && o_provider.s_ability == o_ability.s_id) {
            o_result.is_found = true;
            o_result.provider = o_provider;
            o_result.s_reason = "distro-native default";
            return o_result;
        }
    }
    return o_result;
}

} // namespace intent
