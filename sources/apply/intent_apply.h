#ifndef INTENT_APPLY_INTENT_APPLY_H
#define INTENT_APPLY_INTENT_APPLY_H

#include "apply/intent_report.h"
#include "core/intent_model.h"

#include <string>
#include <vector>

namespace intent {

struct intent_apply_options_o {
    bool is_dry_run = false;
    bool is_yes = false;
    bool is_resume = false;
    bool is_allow_insecure_secrets = false;
    std::string s_host_root = "/";
    std::string s_report_path;
    std::string s_resume_report;
    std::string s_today;
    std::string s_secrets_file;
};

struct intent_apply_result_o {
    bool is_ok = false;
    int i_exit_code = 0;
    std::string s_report_path;
    intent_report_o report;
    std::string s_error;
};

intent_apply_result_o intent_apply_dry_run(const intent_manifest_o& o_manifest,
                                           const std::string& s_manifest_checksum,
                                           const std::string& s_plan_digest,
                                           const std::vector<action_o>& list_actions);
intent_apply_result_o intent_apply_run(const intent_manifest_o& o_manifest,
                                       const std::string& s_manifest_checksum,
                                       const std::string& s_plan_digest,
                                       const std::vector<action_o>& list_actions,
                                       const intent_apply_options_o& o_options);

} // namespace intent

#endif // INTENT_APPLY_INTENT_APPLY_H
