#include "check/probe_type.h"

#include <string>

namespace intent {

probe_type_e probe_type_from_string(const std::string& s_type) {
    if ("binary-present" == s_type) {
        return probe_type_e::binary_present;
    }
    if ("binary-version-at-least" == s_type) {
        return probe_type_e::binary_version_at_least;
    }
    if ("package-installed" == s_type) {
        return probe_type_e::package_installed;
    }
    if ("service-active" == s_type) {
        return probe_type_e::service_active;
    }
    if ("service-enabled" == s_type) {
        return probe_type_e::service_enabled;
    }
    if ("path-exists" == s_type) {
        return probe_type_e::path_exists;
    }
    if ("file-contains" == s_type) {
        return probe_type_e::file_contains;
    }
    if ("port-listening-loopback" == s_type) {
        return probe_type_e::port_listening_loopback;
    }
    if ("desktop-entry-present" == s_type) {
        return probe_type_e::desktop_entry_present;
    }
    if ("mime-default" == s_type) {
        return probe_type_e::mime_default;
    }
    if ("xdg-handler" == s_type) {
        return probe_type_e::xdg_handler;
    }
    if ("gnome-extension-enabled" == s_type) {
        return probe_type_e::gnome_extension_enabled;
    }
    if ("flatpak-app-installed" == s_type) {
        return probe_type_e::flatpak_app_installed;
    }
    if ("printer-queue-present" == s_type) {
        return probe_type_e::printer_queue_present;
    }
    if ("hardware-capability" == s_type) {
        return probe_type_e::hardware_capability;
    }
    if ("memory-at-least" == s_type) {
        return probe_type_e::memory_at_least;
    }
    if ("disk-free-at-least" == s_type) {
        return probe_type_e::disk_free_at_least;
    }
    if ("block-device-encrypted" == s_type) {
        return probe_type_e::block_device_encrypted;
    }
    if ("constraint-attestation" == s_type) {
        return probe_type_e::constraint_attestation;
    }
    if ("command-exit" == s_type) {
        return probe_type_e::command_exit;
    }
    return probe_type_e::unknown;
}

const char* probe_type_name(probe_type_e e_type) {
    switch (e_type) {
    case probe_type_e::binary_present:
        return "binary-present";
    case probe_type_e::binary_version_at_least:
        return "binary-version-at-least";
    case probe_type_e::package_installed:
        return "package-installed";
    case probe_type_e::service_active:
        return "service-active";
    case probe_type_e::service_enabled:
        return "service-enabled";
    case probe_type_e::path_exists:
        return "path-exists";
    case probe_type_e::file_contains:
        return "file-contains";
    case probe_type_e::port_listening_loopback:
        return "port-listening-loopback";
    case probe_type_e::desktop_entry_present:
        return "desktop-entry-present";
    case probe_type_e::mime_default:
        return "mime-default";
    case probe_type_e::xdg_handler:
        return "xdg-handler";
    case probe_type_e::gnome_extension_enabled:
        return "gnome-extension-enabled";
    case probe_type_e::flatpak_app_installed:
        return "flatpak-app-installed";
    case probe_type_e::printer_queue_present:
        return "printer-queue-present";
    case probe_type_e::hardware_capability:
        return "hardware-capability";
    case probe_type_e::memory_at_least:
        return "memory-at-least";
    case probe_type_e::disk_free_at_least:
        return "disk-free-at-least";
    case probe_type_e::block_device_encrypted:
        return "block-device-encrypted";
    case probe_type_e::constraint_attestation:
        return "constraint-attestation";
    case probe_type_e::command_exit:
        return "command-exit";
    case probe_type_e::unknown:
        return "unknown";
    }
    return "unknown";
}

bool probe_type_is_known(const std::string& s_type) {
    return probe_type_e::unknown != probe_type_from_string(s_type);
}

} // namespace intent
