#ifndef INTENT_APPLY_INTENT_APPLY_H
#define INTENT_APPLY_INTENT_APPLY_H

#include "apply/intent_report.h"
#include "core/intent_model.h"

#include <string>

namespace intent {

struct intent_apply_result_o {
    bool is_ok = false;
    intent_report_o report;
    std::string s_error;
};

intent_apply_result_o intent_apply_dry_run(const intent_manifest_o& o_manifest,
                                           const std::string& s_manifest_checksum,
                                           const std::string& s_plan_digest,
                                           const std::vector<action_o>& list_actions);

} // namespace intent

#endif // INTENT_APPLY_INTENT_APPLY_H
