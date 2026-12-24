#include "plan/intent_plan.h"

#include "adapters/adapter_contract.h"
#include "core/intent_version.h"
#include "plan/provider_catalog.h"
#include "plan/provider_resolver.h"
#include "util/checksum.h"
#include "util/file_system.h"
#include "util/json.h"

#include <string>
#include <vector>

namespace intent {

namespace {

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
    adapter_render_o o_result;
    o_result.s_error = "unsupported provider: " + s_provider;
    return o_result;
}

} // namespace

std::string intent_plan_detect_distro() {
    const file_read_result_o o_read = file_system_read_text("/etc/os-release");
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
    intent_plan_result_o o_result;
    o_result.s_distro = s_distro;
    provider_catalog_o o_catalog;
    std::vector<intent_error_o> list_errors;
    if (!provider_catalog_load_embedded(o_catalog, list_errors)) {
        o_result.is_ok = false;
        o_result.s_error =
            list_errors.empty() ? "provider catalog load failed" : list_errors.front().s_message;
        return o_result;
    }

    json_value_o o_actions = json_make_array();
    json_value_o o_gaps = json_make_array();
    bool has_gaps = false;
    for (const intent_entry_o& o_entry : o_manifest.list_intents) {
        for (const intent_ability_o& o_ability : o_entry.list_abilities) {
            const provider_resolution_o o_resolution =
                provider_resolve(o_catalog, s_distro, o_ability);
            if (!o_resolution.is_found) {
                json_value_o o_gap = json_make_object();
                json_object_set(o_gap, "intent", json_make_string(o_entry.s_id));
                json_object_set(o_gap, "ability", json_make_string(o_ability.s_id));
                json_object_set(o_gap, "reason",
                                json_make_string("no provider for distro: " + s_distro));
                json_array_push(o_gaps, std::move(o_gap));
                has_gaps = true;
                continue;
            }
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
            action_o o_action;
            o_action.s_id = o_ability.s_id + "-" + o_resolution.provider.s_id;
            o_action.s_intent = o_entry.s_id;
            o_action.s_ability = o_ability.s_id;
            o_action.s_type = o_rendered.s_type;
            o_action.s_target = o_rendered.s_target;
            o_action.s_provider = o_rendered.s_provider;
            o_action.s_reason = o_resolution.s_reason;
            o_action.is_already_satisfied =
                query_installed(o_resolution.provider.s_provider, o_resolution.provider.s_package);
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
    json_object_set(o_provenance, "provider_catalog", std::move(o_provider_catalog));
    json_value_o o_rule_catalog = json_make_object();
    json_object_set(o_rule_catalog, "version", json_make_string(o_manifest.s_rule_catalog));
    json_object_set(o_rule_catalog, "rules", json_make_array());
    json_object_set(o_provenance, "rule_catalog", std::move(o_rule_catalog));
    json_object_set(o_provenance, "distro", json_make_string(s_distro));
    json_object_set(o_provenance, "check_results", json_make_array());

    json_value_o o_payload = json_make_object();
    json_object_set(o_payload, "schema", json_make_string("intent-plan/v1"));
    json_object_set(o_payload, "distro", json_make_string(s_distro));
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
