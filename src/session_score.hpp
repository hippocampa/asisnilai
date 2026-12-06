#pragma once

#include <cstdint>
#include <string>

struct SessionScore
{
  std::uint32_t sessionId;
  std::string studentId;
  double score;
};
