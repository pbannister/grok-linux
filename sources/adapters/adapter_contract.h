#ifndef INTENT_ADAPTERS_ADAPTER_CONTRACT_H
#define INTENT_ADAPTERS_ADAPTER_CONTRACT_H

#include <string>

namespace intent {

struct adapter_query_o {
    bool is_ok = false;
    bool is_installed = false;
    std::string s_error;
};

struct adapter_render_o {
    bool is_ok = false;
    std::string s_type;
    std::string s_target;
    std::string s_provider;
    std::string s_reason;
    std::string s_error;
};

std::string adapter_apt_distro_id();
adapter_query_o adapter_apt_query_package(const std::string& s_package);
adapter_render_o adapter_apt_render_install(const std::string& s_package);

std::string adapter_dnf_distro_id();
adapter_query_o adapter_dnf_query_package(const std::string& s_package);
adapter_render_o adapter_dnf_render_install(const std::string& s_package);

std::string adapter_pacman_distro_id();
adapter_query_o adapter_pacman_query_package(const std::string& s_package);
adapter_render_o adapter_pacman_render_install(const std::string& s_package);

std::string adapter_zypper_distro_id();
adapter_query_o adapter_zypper_query_package(const std::string& s_package);
adapter_render_o adapter_zypper_render_install(const std::string& s_package);

} // namespace intent

#endif // INTENT_ADAPTERS_ADAPTER_CONTRACT_H
