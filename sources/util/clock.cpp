#include "util/clock.h"

#include <cstdio>
#include <ctime>
#include <string>

namespace intent {

namespace {

bool parse_date_parts(const std::string& s_date, int& i_year, unsigned& u_month, unsigned& u_day) {
    if (10 != s_date.size()) {
        return false;
    }
    if ('-' != s_date[4] || '-' != s_date[7]) {
        return false;
    }
    for (size_t i_index = 0; i_index < s_date.size(); ++i_index) {
        if (4 == i_index || 7 == i_index) {
            continue;
        }
        if ('0' > s_date[i_index] || '9' < s_date[i_index]) {
            return false;
        }
    }
    i_year = std::stoi(s_date.substr(0, 4));
    const int i_month = std::stoi(s_date.substr(5, 2));
    const int i_day = std::stoi(s_date.substr(8, 2));
    if (1 > i_month || 12 < i_month || 1 > i_day || 31 < i_day) {
        return false;
    }
    static const int a_days_in_month[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool is_leap = 0 == (i_year % 4) && (0 != (i_year % 100) || 0 == (i_year % 400));
    int i_max_day = a_days_in_month[i_month];
    if (2 == i_month && is_leap) {
        i_max_day = 29;
    }
    if (i_max_day < i_day) {
        return false;
    }
    u_month = static_cast<unsigned>(i_month);
    u_day = static_cast<unsigned>(i_day);
    return true;
}

long long days_from_civil(int i_year, unsigned u_month, unsigned u_day) {
    int i_adjusted_year = i_year - (2 >= u_month ? 1 : 0);
    const int i_era = (0 <= i_adjusted_year ? i_adjusted_year : i_adjusted_year - 399) / 400;
    const unsigned u_year_of_era = static_cast<unsigned>(i_adjusted_year - i_era * 400);
    const unsigned u_day_of_year =
        (153 * (u_month + (2 < u_month ? static_cast<unsigned>(-3) : 9)) + 2) / 5 + u_day - 1;
    const unsigned u_day_of_era =
        u_year_of_era * 365 + u_year_of_era / 4 - u_year_of_era / 100 + u_day_of_year;
    return static_cast<long long>(i_era) * 146097 + static_cast<long long>(u_day_of_era) - 719468;
}

bool civil_from_days(long long i_days, int& i_year, unsigned& u_month, unsigned& u_day) {
    const long long i_shifted = i_days + 719468;
    const long long i_era = (0 <= i_shifted ? i_shifted : i_shifted - 146096) / 146097;
    const unsigned u_day_of_era = static_cast<unsigned>(i_shifted - i_era * 146097);
    const unsigned u_year_of_era =
        (u_day_of_era - u_day_of_era / 1460 + u_day_of_era / 36524 - u_day_of_era / 146096) / 365;
    long long i_result_year = static_cast<long long>(u_year_of_era) + i_era * 400;
    const unsigned u_day_of_year =
        u_day_of_era - (365 * u_year_of_era + u_year_of_era / 4 - u_year_of_era / 100);
    const unsigned u_month_prime = (5 * u_day_of_year + 2) / 153;
    u_day = u_day_of_year - (153 * u_month_prime + 2) / 5 + 1;
    u_month = 10 > u_month_prime ? u_month_prime + 3 : u_month_prime - 9;
    i_result_year += (2 >= u_month) ? 1 : 0;
    if (1 > i_result_year || 9999 < i_result_year) {
        return false;
    }
    i_year = static_cast<int>(i_result_year);
    return true;
}

std::string format_date(int i_year, unsigned u_month, unsigned u_day) {
    char a_buffer[32];
    std::snprintf(a_buffer, sizeof(a_buffer), "%04d-%02u-%02u", i_year, u_month, u_day);
    return std::string(a_buffer);
}

} // namespace

std::string clock_utc_timestamp() {
    const std::time_t time_now = std::time(nullptr);
    std::tm tm_utc{};
    if (nullptr == gmtime_r(&time_now, &tm_utc)) {
        return std::string();
    }
    char a_buffer[32];
    if (0 == std::strftime(a_buffer, sizeof(a_buffer), "%Y-%m-%dT%H:%M:%SZ", &tm_utc)) {
        return std::string();
    }
    return std::string(a_buffer);
}

std::string clock_utc_today() {
    const std::string s_timestamp = clock_utc_timestamp();
    if (10 > s_timestamp.size()) {
        return std::string();
    }
    return s_timestamp.substr(0, 10);
}

bool clock_utc_is_valid_date(const std::string& s_date) {
    int i_year = 0;
    unsigned u_month = 0;
    unsigned u_day = 0;
    return parse_date_parts(s_date, i_year, u_month, u_day);
}

bool clock_utc_add_days(const std::string& s_date, int i_days, std::string& s_result) {
    int i_year = 0;
    unsigned u_month = 0;
    unsigned u_day = 0;
    if (!parse_date_parts(s_date, i_year, u_month, u_day)) {
        return false;
    }
    const long long i_result_days = days_from_civil(i_year, u_month, u_day) + i_days;
    int i_result_year = 0;
    unsigned u_result_month = 0;
    unsigned u_result_day = 0;
    if (!civil_from_days(i_result_days, i_result_year, u_result_month, u_result_day)) {
        return false;
    }
    s_result = format_date(i_result_year, u_result_month, u_result_day);
    return true;
}

bool clock_utc_compare_dates(const std::string& s_left, const std::string& s_right, int& i_result) {
    int i_left_year = 0;
    unsigned u_left_month = 0;
    unsigned u_left_day = 0;
    int i_right_year = 0;
    unsigned u_right_month = 0;
    unsigned u_right_day = 0;
    if (!parse_date_parts(s_left, i_left_year, u_left_month, u_left_day) ||
        !parse_date_parts(s_right, i_right_year, u_right_month, u_right_day)) {
        return false;
    }
    const long long i_left_days = days_from_civil(i_left_year, u_left_month, u_left_day);
    const long long i_right_days = days_from_civil(i_right_year, u_right_month, u_right_day);
    if (i_left_days < i_right_days) {
        i_result = -1;
    } else if (i_left_days > i_right_days) {
        i_result = 1;
    } else {
        i_result = 0;
    }
    return true;
}

} // namespace intent
