#pragma once

#include <ctime>
#include <string>
#include <string_view>

namespace utils
{
[[nodiscard]] std::string trimStr (std::string_view str);

[[nodiscard]] bool containsIgnoreCase (std::string_view haystack,
                                       std::string_view needle);

[[nodiscard]] std::string formatTimestamp (std::time_t timestamp);
} // namespace utils
