#ifndef INTENT_UTIL_CLOCK_H
#define INTENT_UTIL_CLOCK_H

#include <string>

namespace intent {

std::string clock_utc_timestamp();
std::string clock_utc_today();
bool clock_utc_is_valid_date(const std::string& s_date);
bool clock_utc_add_days(const std::string& s_date, int i_days, std::string& s_result);
bool clock_utc_compare_dates(const std::string& s_left, const std::string& s_right, int& i_result);

} // namespace intent

#endif // INTENT_UTIL_CLOCK_H
