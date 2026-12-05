#include "group.hpp"

std::ostream &
operator<< (std::ostream &os, const Group &g)
{
  return os << "[\n"
            << "id: " << g.groupId << '\n'
            << "name: " << g.groupName << '\n'
            << ']';
};