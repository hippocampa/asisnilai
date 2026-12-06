#pragma once

#include <string>

#include "app_data.hpp"

// Builds standalone HTML reports with embedded CSS (no external
// dependencies) and writes them to disk. writeFile throws
// std::runtime_error with a user-presentable message on failure.
namespace report
{
[[nodiscard]] std::string BuildFullReport (const AppData &data);
[[nodiscard]] std::string BuildGroupReport (const AppData &data,
                                            const std::string &groupId);
[[nodiscard]] std::string BuildStudentReport (const AppData &data,
                                              const std::string &studentId);
[[nodiscard]] std::string BuildRecapReport (const AppData &data);

void WriteFile (const std::string &html, const std::string &path);
} // namespace report
