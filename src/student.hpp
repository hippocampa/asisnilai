#pragma once

#include <iosfwd>
#include <string>
#include <string_view>
#include <vector>

struct Student
{
  std::string id;
  std::string name;
  std::string groupId;
};

std::ostream &operator<< (std::ostream &os, const Student &s);

[[nodiscard]] Student parseStudentStr (std::string_view studentStr,
                                       char delimiter);

[[nodiscard]] std::vector<Student>
getStudentFromFile (const std::string &filePath);