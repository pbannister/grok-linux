#ifndef INTENT_CHECK_CONSTRAINT_CHECK_H
#define INTENT_CHECK_CONSTRAINT_CHECK_H

#include "core/intent_model.h"

#include <string>
#include <vector>

namespace intent {

struct constraint_result_o {
    std::string s_constraint;
    std::string s_status;
    std::string s_evidence;
};

struct constraint_eval_o {
    bool is_ok = false;
    bool has_failure = false;
    bool has_warn = false;
    std::string s_today;
    std::vector<constraint_result_o> list_results;
};

constraint_eval_o constraint_check_evaluate(const intent_manifest_o& o_manifest,
                                            const std::string& s_today,
                                            const std::string& s_host_root = "/");

} // namespace intent

#endif // INTENT_CHECK_CONSTRAINT_CHECK_H
