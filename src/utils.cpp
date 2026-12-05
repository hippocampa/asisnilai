#include "utils.hpp"

#include <cctype>
#include <cstddef>

namespace utils
{
std::string
trimStr (std::string_view str)
{
  std::size_t start = 0;
  std::size_t end = str.size ();

  while (start < end && std::isspace (static_cast<unsigned char> (str[start])))
    {
      ++start;
    }

  while (end > start
         && std::isspace (static_cast<unsigned char> (str[end - 1])))
    {
      --end;
    }

  return std::string (str.substr (start, end - start));
}
}