#include "discover/discovery_engine.h"

#include "discover/desktop_probe.h"
#include "discover/host_probe.h"
#include "discover/intent_rule_catalog.h"
#include "discover/package_probe.h"
#include "discover/service_probe.h"

#include <algorithm>
#include <map>
#include <regex>
#include <set>
#include <string>
#include <vector>

namespace intent {

namespace {

struct candidate_o {
    std::string s_id;
    std::string s_title;
    std::string s_confidence;
    std::vector<std::string> list_evidence;
    std::vector<std::string> list_rules;
};

int confidence_rank(const std::string& s_confidence) {
    if ("high" == s_confidence) {
        return 3;
    }
    if ("medium" == s_confidence) {
        return 2;
    }
    return 1;
}

void add_candidate(std::map<std::string, candidate_o>& map_candidates, const intent_rule_o& o_rule,
                   const std::string& s_evidence) {
    candidate_o& o_candidate = map_candidates[o_rule.s_intent];
    if (o_candidate.s_id.empty()) {
        o_candidate.s_id = o_rule.s_intent;
        o_candidate.s_title = o_rule.s_title;
        o_candidate.s_confidence = o_rule.s_confidence;
    } else if (confidence_rank(o_rule.s_confidence) > confidence_rank(o_candidate.s_confidence)) {
        o_candidate.s_confidence = o_rule.s_confidence;
    }
    if (std::find(o_candidate.list_evidence.begin(), o_candidate.list_evidence.end(), s_evidence) ==
        o_candidate.list_evidence.end()) {
        o_candidate.list_evidence.push_back(s_evidence);
    }
    if (std::find(o_candidate.list_rules.begin(), o_candidate.list_rules.end(), o_rule.s_id) ==
        o_candidate.list_rules.end()) {
        o_candidate.list_rules.push_back(o_rule.s_id);
    }
}

json_value_o candidates_to_json(const std::map<std::string, candidate_o>& map_candidates) {
    json_value_o o_array = json_make_array();
    for (const auto& o_pair : map_candidates) {
        const candidate_o& o_candidate = o_pair.second;
        json_value_o o_entry = json_make_object();
        json_object_set(o_entry, "id", json_make_string(discovery_sanitize_text(o_candidate.s_id)));
        json_object_set(o_entry, "title",
                        json_make_string(discovery_sanitize_text(o_candidate.s_title)));
        json_object_set(o_entry, "confidence", json_make_string(o_candidate.s_confidence));
        json_value_o o_evidence = json_make_array();
        for (const std::string& s_evidence : o_candidate.list_evidence) {
            json_array_push(o_evidence, json_make_string(discovery_sanitize_text(s_evidence)));
        }
        json_object_set(o_entry, "evidence", std::move(o_evidence));
        json_value_o o_rules = json_make_array();
        for (const std::string& s_rule : o_candidate.list_rules) {
            json_array_push(o_rules, json_make_string(s_rule));
        }
        json_object_set(o_entry, "fired_rules", std::move(o_rules));
        json_array_push(o_array, std::move(o_entry));
    }
    return o_array;
}

} // namespace

std::string discovery_sanitize_text(const std::string& s_text) {
    static const std::regex a_home_pattern(R"((/home|/Users)/[^/\s"']+)");
    static const std::regex a_mac_pattern(R"(([0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2})");
    static const std::regex a_private_ip_pattern(
        R"((^|[^0-9])(10\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}|192\.168\.[0-9]{1,3}\.[0-9]{1,3}|172\.(1[6-9]|2[0-9]|3[01])\.[0-9]{1,3}\.[0-9]{1,3})([^0-9]|$))");
    std::string s_result = std::regex_replace(s_text, a_home_pattern, "~");
    s_result = std::regex_replace(s_result, a_mac_pattern, "<mac-address>");
    s_result = std::regex_replace(s_result, a_private_ip_pattern, "$1<private-address>$3");
    return s_result;
}

intent_discovery_result_o intent_discovery_run(const std::string& s_host_root) {
    intent_discovery_result_o o_result;
    intent_rule_catalog_o o_catalog;
    std::vector<intent_error_o> list_errors;
    if (!intent_rule_catalog_load_embedded(o_catalog, list_errors)) {
        o_result.is_ok = false;
        o_result.s_error =
            list_errors.empty() ? "rule catalog failed to load" : list_errors.front().s_message;
        return o_result;
    }
    std::vector<std::string> list_evidence;
    const auto append_evidence = [&list_evidence](const std::vector<std::string>& list_source) {
        list_evidence.insert(list_evidence.end(), list_source.begin(), list_source.end());
    };
    append_evidence(host_probe_run(s_host_root));
    append_evidence(package_probe_run(s_host_root));
    append_evidence(desktop_probe_run(s_host_root));
    append_evidence(service_probe_run(s_host_root));
    std::sort(list_evidence.begin(), list_evidence.end());
    list_evidence.erase(std::unique(list_evidence.begin(), list_evidence.end()),
                        list_evidence.end());

    std::map<std::string, candidate_o> map_intents;
    std::map<std::string, candidate_o> map_residue;
    for (const intent_rule_o& o_rule : o_catalog.list_rules) {
        for (const std::string& s_evidence : list_evidence) {
            if (!intent_rule_matches(o_rule, s_evidence)) {
                continue;
            }
            if ("residue" == o_rule.s_kind) {
                add_candidate(map_residue, o_rule, s_evidence);
            } else {
                add_candidate(map_intents, o_rule, s_evidence);
            }
        }
    }

    json_value_o o_catalog_version = json_make_object();
    json_object_set(o_catalog_version, "namespace",
                    json_make_string(discovery_sanitize_text(o_catalog.s_namespace)));
    json_object_set(o_catalog_version, "version",
                    json_make_string(discovery_sanitize_text(o_catalog.s_version)));
    json_value_o o_evidence = json_make_array();
    for (const std::string& s_evidence : list_evidence) {
        json_array_push(o_evidence, json_make_string(discovery_sanitize_text(s_evidence)));
    }
    json_value_o o_proposal = json_make_object();
    json_object_set(o_proposal, "schema", json_make_string("intent-discover/v1"));
    json_object_set(o_proposal, "rule_catalog", std::move(o_catalog_version));
    json_object_set(o_proposal, "evidence", std::move(o_evidence));
    json_object_set(o_proposal, "intents", candidates_to_json(map_intents));
    json_object_set(o_proposal, "residue", candidates_to_json(map_residue));
    o_result.proposal = std::move(o_proposal);
    o_result.is_ok = true;
    return o_result;
}

} // namespace intent
