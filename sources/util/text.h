#ifndef INTENT_UTIL_TEXT_H
#define INTENT_UTIL_TEXT_H

#include <string>
#include <vector>

namespace intent {

std::string text_trim(const std::string& s_input);
std::vector<std::string> text_split(const std::string& s_input, char c_delimiter);
std::string text_join(const std::vector<std::string>& list_values, const std::string& s_separator);
bool text_starts_with(const std::string& s_input, const std::string& s_prefix);
bool text_ends_with(const std::string& s_input, const std::string& s_suffix);
std::string text_replace_all(const std::string& s_input, const std::string& s_from,
                             const std::string& s_to);

} // namespace intent

#endif // INTENT_UTIL_TEXT_H
