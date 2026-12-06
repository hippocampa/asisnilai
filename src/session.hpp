#pragma once

#include <chrono>
#include <cstdint>

#include "session_mode.hpp"

struct Session
{
  std::uint32_t id;
  std::uint32_t group_id;
  std::chrono::system_clock::time_point timestamp;
  SessionMode mode;
};