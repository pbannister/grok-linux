#include "plan/provider_resolver.h"

#include <set>
#include <string>
#include <vector>

namespace intent {

namespace {

bool is_hint_match(const provider_entry_o& o_provider, const std::string& s_hint) {
    return o_provider.s_id == s_hint || o_provider.s_package == s_hint ||
           o_provider.s_provider == s_hint;
}

bool is_native(const provider_entry_o& o_provider) {
    return o_provider.s_app_layer.empty() || "native" == o_provider.s_app_layer;
}

} // namespace

provider_resolution_o provider_resolve(const provider_catalog_o& o_catalog,
                                       const std::string& s_distro,
                                       const intent_ability_o& o_ability) {
    provider_resolution_o o_result;
    std::vector<const provider_entry_o*> list_providers;
    for (const provider_entry_o& o_provider : o_catalog.list_providers) {
        if (o_provider.s_distro == s_distro && o_provider.s_ability == o_ability.s_id) {
            list_providers.push_back(&o_provider);
        }
    }
    if (list_providers.empty()) {
        return o_result;
    }

    std::set<std::string> set_hint_providers;
    for (const std::string& s_hint : o_ability.list_provider_hints) {
        std::vector<const provider_entry_o*> list_matches;
        for (const provider_entry_o* p_provider : list_providers) {
            if (is_hint_match(*p_provider, s_hint)) {
                list_matches.push_back(p_provider);
            }
        }
        if (1 == list_matches.size()) {
            set_hint_providers.insert(list_matches.front()->s_id);
        } else if (1 < list_matches.size()) {
            o_result.is_conflict = true;
            o_result.s_error = "conflicting provider hint: " + s_hint;
            return o_result;
        }
    }
    if (1 < set_hint_providers.size()) {
        o_result.is_conflict = true;
        o_result.s_error = "conflicting provider hints";
        return o_result;
    }
    if (1 == set_hint_providers.size()) {
        const std::string s_selected = *set_hint_providers.begin();
        for (const provider_entry_o* p_provider : list_providers) {
            if (p_provider->s_id == s_selected) {
                o_result.is_found = true;
                o_result.provider = *p_provider;
                o_result.s_reason = "explicit provider pin";
                return o_result;
            }
        }
    }

    for (const provider_entry_o* p_provider : list_providers) {
        if (is_native(*p_provider)) {
            o_result.is_found = true;
            o_result.provider = *p_provider;
            o_result.s_reason = "distro-native default";
            return o_result;
        }
    }
    o_result.is_found = true;
    o_result.provider = *list_providers.front();
    o_result.s_reason = "fallback provider";
    return o_result;
}

} // namespace intent
