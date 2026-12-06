#pragma once

#include <string>

#include "app_data.hpp"

// Reading or writing a .asnl file throws std::runtime_error with a
// user-presentable message on any failure; data passed to Save is never
// modified.
namespace storage
{
void Save (const AppData &data, const std::string &path);
void Load (AppData &data, const std::string &path);
} // namespace storage
