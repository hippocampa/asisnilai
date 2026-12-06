#pragma once

#include <string>

#include <wx/string.h>

// The document is UTF-8 throughout; wxWidgets strings are converted at the
// UI boundary only.
[[nodiscard]] inline wxString
toWx (const std::string &text)
{
  return wxString::FromUTF8 (text);
}

[[nodiscard]] inline std::string
fromWx (const wxString &text)
{
  return std::string (text.ToUTF8 ());
}
