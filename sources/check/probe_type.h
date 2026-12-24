#ifndef INTENT_CHECK_PROBE_TYPE_H
#define INTENT_CHECK_PROBE_TYPE_H

#include <string>

namespace intent {

enum class probe_type_e {
    binary_present,
    binary_version_at_least,
    package_installed,
    service_active,
    service_enabled,
    path_exists,
    file_contains,
    port_listening_loopback,
    desktop_entry_present,
    mime_default,
    xdg_handler,
    gnome_extension_enabled,
    flatpak_app_installed,
    printer_queue_present,
    hardware_capability,
    memory_at_least,
    disk_free_at_least,
    block_device_encrypted,
    constraint_attestation,
    command_exit,
    unknown,
};

probe_type_e probe_type_from_string(const std::string& s_type);
const char* probe_type_name(probe_type_e e_type);
bool probe_type_is_known(const std::string& s_type);

} // namespace intent

#endif // INTENT_CHECK_PROBE_TYPE_H
