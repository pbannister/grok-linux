#ifndef INTENT_PLAN_PROVIDER_CATALOG_H
#define INTENT_PLAN_PROVIDER_CATALOG_H

#include "core/intent_result.h"

#include <string>
#include <vector>

namespace intent {

struct provider_hardware_o {
    int i_memory_mb_min = 0;
    int i_disk_free_mb_min = 0;
    bool is_vulkan_required = false;
};

struct provider_entry_o {
    std::string s_id;
    std::string s_ability;
    std::string s_distro;
    std::string s_provider;
    std::string s_package;
    std::string s_app_layer;
    std::string s_version_floor;
    std::string s_action_type;
    std::string s_scope;
    std::string s_content;
    std::string s_allowed_root;
    unsigned int u_mode = 0644;
    bool is_proprietary = false;
    bool is_replace = false;
    bool is_secret_bearing = false;
    provider_hardware_o hardware;
};

struct provider_catalog_o {
    std::string s_schema;
    std::string s_namespace;
    std::string s_version;
    std::vector<provider_entry_o> list_providers;
};

bool provider_catalog_load_embedded(provider_catalog_o& o_catalog,
                                    std::vector<intent_error_o>& list_errors);
bool provider_catalog_load_text(const std::string& s_text, provider_catalog_o& o_catalog,
                                std::vector<intent_error_o>& list_errors);
bool provider_catalog_load_file(const std::string& s_path, provider_catalog_o& o_catalog,
                                std::string& s_checksum_sha256,
                                std::vector<intent_error_o>& list_errors);

} // namespace intent

#endif // INTENT_PLAN_PROVIDER_CATALOG_H
