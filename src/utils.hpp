#pragma once

#include <ctime>
#include <string>
#include <string_view>

namespace utils
{
[[nodiscard]] std::string trimStr (std::string_view str);

[[nodiscard]] bool containsIgnoreCase (std::string_view haystack,
                                       std::string_view needle);

[[nodiscard]] bool equalsIgnoreCase (std::string_view a, std::string_view b);

[[nodiscard]] std::string formatTimestamp (std::time_t timestamp);
} // namespace utils
