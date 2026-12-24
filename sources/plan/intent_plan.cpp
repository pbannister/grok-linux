#include "plan/intent_plan.h"

#include "adapters/adapter_contract.h"
#include "core/intent_version.h"
#include "plan/provider_catalog.h"
#include "plan/provider_resolver.h"
#include "util/checksum.h"
#include "util/file_system.h"
#include "util/json.h"

#include <sys/statvfs.h>
#include <string>
#include <vector>

namespace intent {

namespace {

std::string join_path(const std::string& s_root, const std::string& s_relative) {
    if (s_root.empty() || "/" == s_root) {
        return "/" + s_relative;
    }
    if ('/' == s_root.back()) {
        return s_root + s_relative;
    }
    return s_root + "/" + s_relative;
}

json_value_o parse_catalog_provenance(const std::string& s_catalog) {
    json_value_o o_result = json_make_object();
    const size_t i_slash = s_catalog.find('/');
    if (std::string::npos == i_slash) {
        json_object_set(o_result, "namespace", json_make_string(s_catalog));
        json_object_set(o_result, "version", json_make_string(""));
    } else {
        json_object_set(o_result, "namespace", json_make_string(s_catalog.substr(0, i_slash)));
        json_object_set(o_result, "version", json_make_string(s_catalog.substr(i_slash + 1)));
    }
    return o_result;
}

bool query_installed(const std::string& s_provider, const std::string& s_package) {
    if ("apt" == s_provider) {
        const adapter_query_o o_query = adapter_apt_query_package(s_package);
        return o_query.is_ok && o_query.is_installed;
    }
    if ("dnf" == s_provider) {
        const adapter_query_o o_query = adapter_dnf_query_package(s_package);
        return o_query.is_ok && o_query.is_installed;
    }
    if ("pacman" == s_provider) {
        const adapter_query_o o_query = adapter_pacman_query_package(s_package);
        return o_query.is_ok && o_query.is_installed;
    }
    if ("zypper" == s_provider) {
        const adapter_query_o o_query = adapter_zypper_query_package(s_package);
        return o_query.is_ok && o_query.is_installed;
    }
    return false;
}

adapter_render_o render_provider_action(const std::string& s_provider,
                                        const std::string& s_package) {
    if ("apt" == s_provider) {
        return adapter_apt_render_install(s_package);
    }
    if ("dnf" == s_provider) {
        return adapter_dnf_render_install(s_package);
    }
    if ("pacman" == s_provider) {
        return adapter_pacman_render_install(s_package);
    }
    if ("zypper" == s_provider) {
        return adapter_zypper_render_install(s_package);
    }
    adapter_render_o o_result;
    o_result.s_error = "unsupported provider: " + s_provider;
    return o_result;
}

bool read_memory_mb(const std::string& s_host_root, int& i_memory_mb) {
    const file_read_result_o o_read = file_system_read_text(join_path(s_host_root, "proc/meminfo"));
    if (!o_read.is_ok) {
        return false;
    }
    size_t i_start = 0;
    while (i_start < o_read.s_content.size()) {
        const size_t i_end = o_read.s_content.find('\n', i_start);
        const std::string s_line = std::string::npos == i_end
                                       ? o_read.s_content.substr(i_start)
                                       : o_read.s_content.substr(i_start, i_end - i_start);
        if (0 == s_line.compare(0, 9, "MemTotal:")) {
            const size_t i_number = s_line.find_first_of("0123456789", 9);
            if (std::string::npos == i_number) {
                return false;
            }
            const long long i_kb = std::stoll(s_line.substr(i_number));
            i_memory_mb = static_cast<int>(i_kb / 1024);
            return true;
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
    return false;
}

bool check_hardware_requirements(const provider_entry_o& o_provider, const std::string& s_host_root,
                                 std::string& s_error) {
    if (0 < o_provider.hardware.i_memory_mb_min) {
        int i_memory_mb = 0;
        if (!read_memory_mb(s_host_root, i_memory_mb)) {
            s_error = "cannot verify memory requirement";
            return false;
        }
        if (o_provider.hardware.i_memory_mb_min > i_memory_mb) {
            s_error = "memory requirement not met: need " +
                      std::to_string(o_provider.hardware.i_memory_mb_min) + " MiB";
            return false;
        }
    }
    if (0 < o_provider.hardware.i_disk_free_mb_min) {
        struct statvfs o_stat{};
        const std::string s_path = s_host_root.empty() ? "/" : s_host_root;
        if (0 != ::statvfs(s_path.c_str(), &o_stat)) {
            s_error = "cannot verify disk requirement";
            return false;
        }
        const long long i_free_mb =
            static_cast<long long>(o_stat.f_bavail) * o_stat.f_frsize / (1024LL * 1024LL);
        if (o_provider.hardware.i_disk_free_mb_min > i_free_mb) {
            s_error = "disk requirement not met: need " +
                      std::to_string(o_provider.hardware.i_disk_free_mb_min) + " MiB";
            return false;
        }
    }
    if (o_provider.hardware.is_vulkan_required &&
        !file_system_exists(join_path(s_host_root, "usr/share/vulkan/icd.d"))) {
        s_error = "Vulkan requirement not met";
        return false;
    }
    return true;
}

} // namespace

std::string intent_plan_detect_distro(const std::string& s_host_root) {
    const file_read_result_o o_read =
        file_system_read_text(join_path(s_host_root, "etc/os-release"));
    if (!o_read.is_ok) {
        return "unknown";
    }
    size_t i_start = 0;
    while (i_start < o_read.s_content.size()) {
        const size_t i_end = o_read.s_content.find('\n', i_start);
        const std::string s_line = std::string::npos == i_end
                                       ? o_read.s_content.substr(i_start)
                                       : o_read.s_content.substr(i_start, i_end - i_start);
        if (0 == s_line.compare(0, 3, "ID=")) {
            std::string s_id = s_line.substr(3);
            if (2 <= s_id.size() && '"' == s_id.front() && '"' == s_id.back()) {
                s_id = s_id.substr(1, s_id.size() - 2);
            }
            if ("ubuntu" == s_id || "debian" == s_id) {
                return "ubuntu";
            }
            if ("fedora" == s_id || "rhel" == s_id || "centos" == s_id) {
                return "fedora";
            }
            if ("omarchy" == s_id) {
                return "omarchy";
            }
            if ("arch" == s_id || "manjaro" == s_id || "endeavouros" == s_id) {
                return "arch";
            }
            if ("opensuse" == s_id || "opensuse-leap" == s_id || "opensuse-tumbleweed" == s_id ||
                "sles" == s_id) {
                return "opensuse";
            }
            return s_id.empty() ? "unknown" : s_id;
        }
        if (std::string::npos == i_end) {
            break;
        }
        i_start = i_end + 1;
    }
    return "unknown";
}

intent_plan_result_o intent_plan_build(const intent_manifest_o& o_manifest,
                                       const std::string& s_manifest_checksum,
                                       const std::string& s_distro) {
    intent_plan_options_o o_options;
    o_options.s_distro = s_distro;
    return intent_plan_build_with_options(o_manifest, s_manifest_checksum, o_options);
}

intent_plan_result_o intent_plan_build_with_options(const intent_manifest_o& o_manifest,
                                                    const std::string& s_manifest_checksum,
                                                    const intent_plan_options_o& o_options) {
    intent_plan_result_o o_result;
    o_result.s_distro = o_options.s_distro;
    provider_catalog_o o_catalog;
    std::vector<intent_error_o> list_errors;
    std::string s_provider_checksum;
    const bool is_override = !o_options.s_provider_catalog_path.empty();
    const bool is_loaded =
        is_override ? provider_catalog_load_file(o_options.s_provider_catalog_path, o_catalog,
                                                 s_provider_checksum, list_errors)
                    : provider_catalog_load_embedded(o_catalog, list_errors);
    if (!is_loaded) {
        o_result.is_ok = false;
        o_result.s_error =
            list_errors.empty() ? "provider catalog load failed" : list_errors.front().s_message;
        return o_result;
    }
    if (!o_manifest.s_provider_catalog.empty()) {
        const std::string s_catalog_id = o_catalog.s_namespace + "/" + o_catalog.s_version;
        if (s_catalog_id != o_manifest.s_provider_catalog) {
            o_result.is_ok = false;
            o_result.s_error = "provider catalog override does not satisfy manifest pin: " +
                               o_manifest.s_provider_catalog;
            return o_result;
        }
    }

    json_value_o o_actions = json_make_array();
    json_value_o o_gaps = json_make_array();
    bool has_gaps = false;
    for (const intent_entry_o& o_entry : o_manifest.list_intents) {
        for (const intent_ability_o& o_ability : o_entry.list_abilities) {
            const provider_resolution_o o_resolution =
                provider_resolve(o_catalog, o_options.s_distro, o_ability);
            if (o_resolution.is_conflict) {
                json_value_o o_gap = json_make_object();
                json_object_set(o_gap, "intent", json_make_string(o_entry.s_id));
                json_object_set(o_gap, "ability", json_make_string(o_ability.s_id));
                json_object_set(o_gap, "reason", json_make_string(o_resolution.s_error));
                json_array_push(o_gaps, std::move(o_gap));
                has_gaps = true;
                continue;
            }
            if (!o_resolution.is_found) {
                json_value_o o_gap = json_make_object();
                json_object_set(o_gap, "intent", json_make_string(o_entry.s_id));
                json_object_set(o_gap, "ability", json_make_string(o_ability.s_id));
                json_object_set(o_gap, "reason",
                                json_make_string("no provider for distro: " + o_options.s_distro));
                json_array_push(o_gaps, std::move(o_gap));
                has_gaps = true;
                continue;
            }
            std::string s_hardware_error;
            if (!check_hardware_requirements(o_resolution.provider, o_options.s_host_root,
                                             s_hardware_error)) {
                json_value_o o_gap = json_make_object();
                json_object_set(o_gap, "intent", json_make_string(o_entry.s_id));
                json_object_set(o_gap, "ability", json_make_string(o_ability.s_id));
                json_object_set(o_gap, "reason", json_make_string(s_hardware_error));
                json_array_push(o_gaps, std::move(o_gap));
                has_gaps = true;
                continue;
            }
            const bool is_generic_action =
                !o_resolution.provider.s_action_type.empty() &&
                "package-install" != o_resolution.provider.s_action_type &&
                "package-remove" != o_resolution.provider.s_action_type;
            action_o o_action;
            if (is_generic_action) {
                o_action.s_type = o_resolution.provider.s_action_type;
                o_action.s_target = o_resolution.provider.s_package;
                o_action.s_provider = o_resolution.provider.s_provider;
                o_action.s_reason = o_resolution.s_reason;
                o_action.s_scope = o_resolution.provider.s_scope;
                o_action.s_content = o_resolution.provider.s_content;
                o_action.s_allowed_root = o_resolution.provider.s_allowed_root;
                o_action.u_mode = o_resolution.provider.u_mode;
                o_action.is_replace = o_resolution.provider.is_replace;
                o_action.is_secret_bearing = o_resolution.provider.is_secret_bearing;
                o_action.is_already_satisfied = false;
            } else {
                const adapter_render_o o_rendered = render_provider_action(
                    o_resolution.provider.s_provider, o_resolution.provider.s_package);
                if (!o_rendered.is_ok) {
                    json_value_o o_gap = json_make_object();
                    json_object_set(o_gap, "intent", json_make_string(o_entry.s_id));
                    json_object_set(o_gap, "ability", json_make_string(o_ability.s_id));
                    json_object_set(o_gap, "reason", json_make_string(o_rendered.s_error));
                    json_array_push(o_gaps, std::move(o_gap));
                    has_gaps = true;
                    continue;
                }
                o_action.s_type = o_rendered.s_type;
                o_action.s_target = o_rendered.s_target;
                o_action.s_provider = o_rendered.s_provider;
                o_action.s_reason = o_resolution.s_reason;
                o_action.is_already_satisfied = query_installed(o_resolution.provider.s_provider,
                                                                o_resolution.provider.s_package);
            }
            o_action.s_id = o_ability.s_id + "-" + o_resolution.provider.s_id;
            o_action.s_intent = o_entry.s_id;
            o_action.s_ability = o_ability.s_id;
            o_action.list_checks = o_ability.list_checks;
            o_result.list_actions.push_back(o_action);
            json_array_push(o_actions, action_to_json(o_action));
        }
    }

    json_value_o o_provenance = json_make_object();
    json_object_set(o_provenance, "tool_version", json_make_string(intent_version_string()));
    json_object_set(o_provenance, "intent_catalog", parse_catalog_provenance(o_manifest.s_catalog));
    json_value_o o_provider_catalog = json_make_object();
    json_object_set(o_provider_catalog, "namespace", json_make_string(o_catalog.s_namespace));
    json_object_set(o_provider_catalog, "version", json_make_string(o_catalog.s_version));
    if (!s_provider_checksum.empty()) {
        json_object_set(o_provider_catalog, "checksum", json_make_string(s_provider_checksum));
    }
    json_object_set(o_provenance, "provider_catalog", std::move(o_provider_catalog));
    json_value_o o_rule_catalog = json_make_object();
    json_object_set(o_rule_catalog, "version", json_make_string(o_manifest.s_rule_catalog));
    json_object_set(o_rule_catalog, "rules", json_make_array());
    json_object_set(o_provenance, "rule_catalog", std::move(o_rule_catalog));
    json_object_set(o_provenance, "distro", json_make_string(o_options.s_distro));
    json_object_set(o_provenance, "check_results", json_make_array());

    json_value_o o_payload = json_make_object();
    json_object_set(o_payload, "schema", json_make_string("intent-plan/v1"));
    json_object_set(o_payload, "distro", json_make_string(o_options.s_distro));
    json_object_set(o_payload, "manifest_checksum", json_make_string(s_manifest_checksum));
    json_object_set(o_payload, "provenance", std::move(o_provenance));
    json_object_set(o_payload, "actions", std::move(o_actions));
    json_object_set(o_payload, "gaps", std::move(o_gaps));

    const std::string s_canonical_payload = json_write_canonical(o_payload);
    const std::string s_digest = checksum_sha256_hex(s_canonical_payload);
    json_object_set(o_payload, "plan_digest", json_make_string(s_digest));
    o_result.s_plan_digest = s_digest;
    o_result.plan = std::move(o_payload);
    o_result.has_gaps = has_gaps;
    o_result.is_ok = true;
    return o_result;
}

} // namespace intent
