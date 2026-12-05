#pragma once
#include "student.hpp"
#include <vector>

struct Storage
{
  size_t version = 1;
  std::vector<Student> students;
};