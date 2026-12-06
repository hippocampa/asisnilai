#pragma once

#include <cstdint>
#include <string>

struct SessionScore
{
  std::string student_id;
  std::uint32_t session_id;
  float score;
};