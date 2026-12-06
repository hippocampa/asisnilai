#pragma once

#include <cstdint>
#include <ctime>
#include <string>

#include "session_mode.hpp"

struct Session
{
  std::uint32_t id;
  std::string groupId;
  std::time_t timestamp; // seconds since the Unix epoch, UTC
  SessionMode mode;
};
