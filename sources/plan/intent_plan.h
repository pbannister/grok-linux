#ifndef INTENT_PLAN_INTENT_PLAN_H
#define INTENT_PLAN_INTENT_PLAN_H

#include "apply/action.h"
#include "core/intent_model.h"
#include "util/json.h"

#include <string>
#include <vector>

namespace intent {

struct intent_plan_options_o {
    std::string s_distro;
    std::string s_host_root = "/";
    std::string s_provider_catalog_path;
};

struct intent_plan_result_o {
    bool is_ok = false;
    bool has_gaps = false;
    std::string s_distro;
    std::string s_plan_digest;
    std::vector<action_o> list_actions;
    json_value_o plan;
    std::string s_error;
};

std::string intent_plan_detect_distro(const std::string& s_host_root = "/");
intent_plan_result_o intent_plan_build(const intent_manifest_o& o_manifest,
                                       const std::string& s_manifest_checksum,
                                       const std::string& s_distro);
intent_plan_result_o intent_plan_build_with_options(const intent_manifest_o& o_manifest,
                                                    const std::string& s_manifest_checksum,
                                                    const intent_plan_options_o& o_options);

} // namespace intent

#endif // INTENT_PLAN_INTENT_PLAN_H
