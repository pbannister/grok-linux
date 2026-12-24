#ifndef INTENT_APPLY_INTENT_LOCK_H
#define INTENT_APPLY_INTENT_LOCK_H

#include <string>

namespace intent {

struct intent_lock_result_o {
    bool is_ok = false;
    std::string s_path;
    std::string s_identity;
    std::string s_error;
};

std::string intent_lock_default_path();
intent_lock_result_o intent_lock_acquire(const std::string& s_lock_path = "");
void intent_lock_release(const std::string& s_lock_path);

} // namespace intent

#endif // INTENT_APPLY_INTENT_LOCK_H
