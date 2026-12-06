#include "utils.hpp"

#include <cctype>
#include <cstddef>
#include <iomanip>
#include <sstream>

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

bool
containsIgnoreCase (std::string_view haystack, std::string_view needle)
{
  if (needle.empty ())
    {
      return true;
    }

  if (needle.size () > haystack.size ())
    {
      return false;
    }

  const auto lower = [] (unsigned char c)
    { return static_cast<unsigned char> (std::tolower (c)); };

  for (std::size_t i = 0; i + needle.size () <= haystack.size (); ++i)
    {
      std::size_t j = 0;
      while (j < needle.size ()
             && lower (haystack[i + j]) == lower (needle[j]))
        {
          ++j;
        }
      if (j == needle.size ())
        {
          return true;
        }
    }

  return false;
}

bool
equalsIgnoreCase (std::string_view a, std::string_view b)
{
  if (a.size () != b.size ())
    {
      return false;
    }
  for (std::size_t i = 0; i < a.size (); ++i)
    {
      if (std::tolower (static_cast<unsigned char> (a[i]))
          != std::tolower (static_cast<unsigned char> (b[i])))
        {
          return false;
        }
    }
  return true;
}

std::string
formatTimestamp (std::time_t timestamp)
{
  std::tm local{};
#ifdef _WIN32
  localtime_s (&local, &timestamp);
#else
  localtime_r (&timestamp, &local);
#endif

  std::ostringstream out;
  out << std::put_time (&local, "%Y-%m-%d %H:%M");
  return out.str ();
}
} // namespace utils
