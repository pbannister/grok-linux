#ifndef INTENT_APPLY_INTENT_REPORT_H
#define INTENT_APPLY_INTENT_REPORT_H

#include "apply/action.h"

#include <string>
#include <vector>

namespace intent {

struct intent_report_o {
    std::string s_schema = "intent-report/v1";
    std::string s_mode;
    std::string s_manifest_checksum;
    std::string s_plan_digest;
    std::string s_host;
    std::string s_status;
    std::vector<action_o> list_actions;
};

json_value_o intent_report_to_json(const intent_report_o& o_report);

} // namespace intent

#endif // INTENT_APPLY_INTENT_REPORT_H
