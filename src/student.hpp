#pragma once

#include <string>

struct Student
{
  std::string id;
  std::string name;
  std::string groupId; // empty when the student is not assigned to a group
};
