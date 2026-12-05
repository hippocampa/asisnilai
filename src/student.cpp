#include "student.hpp"
#include "utils.hpp"

#include <cstddef>
#include <fstream>
#include <ostream>
#include <string>
#include <string_view>

std::ostream &
operator<< (std::ostream &os, const Student &s)
{
  return os << "[\n"
            << "id: " << s.id << '\n'
            << "name: " << s.name << '\n'
            << "group: " << s.groupId << '\n'
            << ']';
}

// [[nodiscard]] Student
// parseStudentStr (std::string_view studentStr)
// {
//   std::size_t idx{};

//   while (idx < studentStr.size ()
//          && !std::isspace (static_cast<unsigned char> (studentStr[idx])))
//     {
//       ++idx;
//     }

//   auto name = studentStr.substr (0, idx);

//   while (idx < studentStr.size ()
//          && std::isspace (static_cast<unsigned char> (studentStr[idx])))
//     {
//       ++idx;
//     }

//   auto nim = studentStr.substr (idx);

//   if (name.empty () || nim.empty ())
//     {
//       throw std::invalid_argument ("Invalid student format");
//     }

//   return Student{ std::string (nim), std::string (name) };
// }

[[nodiscard]] Student
parseStudentStr (std::string_view studentStr, char delimiter)
{
  size_t delimIdx = studentStr.find (delimiter);

  // delimIdx+1 because there is supposed to be a space char after "-"
  std::string id
      = utils::trimStr (std::string (studentStr).substr (delimIdx + 1));
  std::string name
      = utils::trimStr (std::string (studentStr).substr (0, delimIdx));

  Student student{ id, name };
  return student;
}

[[nodiscard]] std::vector<Student>
getStudentFromFile (const std::string &filePath)
{
  std::ifstream file (filePath);

  if (!file.is_open ())
    {
      throw std::runtime_error ("Failed to open file: " + filePath);
    }

  std::vector<Student> students{};
  std::string studentInfo{};

  while (std::getline (file, studentInfo))
    {
      studentInfo = utils::trimStr (studentInfo);

      if (studentInfo.empty ())
        {
          continue;
        }

      students.push_back (parseStudentStr (studentInfo, '-'));
    }

  if (file.bad ())
    {
      throw std::runtime_error ("Failed to read file: " + filePath);
    }

  return students;
}