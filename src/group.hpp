#pragma once

#include <cstddef>
#include <ostream>
#include <string>

struct Group
{
  size_t groupId;
  std::string groupName;
};

std::ostream &operator<< (std::ostream &os, const Group &g);