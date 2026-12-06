#pragma once

#include <string_view>

enum class SessionMode
{
  Online,
  Offline
};

inline constexpr std::string_view
sessionModeName (SessionMode mode)
{
  return mode == SessionMode::Online ? "Online" : "Offline";
}
