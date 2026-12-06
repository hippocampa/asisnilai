#include "dialogs.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>

#include "utils.hpp"
#include "wx_util.hpp"

#include <wx/button.h>
#include <wx/datetime.h>
#include <wx/filedlg.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

namespace
{

// Parses "87.5" or "87,5" into a grade; anything else is rejected.
bool
parseScore (const std::string &text, double &value)
{
  std::string normalized = text;
  std::replace (normalized.begin (), normalized.end (), ',', '.');
  try
    {
      std::size_t consumed = 0;
      value = std::stod (normalized, &consumed);
      return consumed == normalized.size ();
    }
  catch (const std::exception &)
    {
      return false;
    }
}

std::vector<std::string>
splitOn (const std::string &text, char delimiter)
{
  std::vector<std::string> parts;
  std::string current;
  for (char c : text)
    {
      if (c == delimiter)
        {
          parts.push_back (current);
          current.clear ();
        }
      else
        {
          current.push_back (c);
        }
    }
  parts.push_back (current);
  return parts;
}

} // namespace

StudentDialog::StudentDialog (wxWindow *parent, const AppData &data,
                              const Student *existing)
    : wxDialog (parent, wxID_ANY,
                existing != nullptr ? "Edit Student" : "Add Student"),
      m_data (data), m_originalId (existing != nullptr ? existing->id : "")
{
  auto *root = new wxBoxSizer (wxVERTICAL);
  auto *form = new wxFlexGridSizer (2, 6, 8);
  form->AddGrowableCol (1);

  form->Add (new wxStaticText (this, wxID_ANY, "Student ID:"), 0,
             wxALIGN_CENTER_VERTICAL);
  m_idInput = new wxTextCtrl (this, wxID_ANY);
  if (existing != nullptr)
    {
      m_idInput->SetValue (toWx (existing->id));
    }
  form->Add (m_idInput, 0, wxEXPAND);

  form->Add (new wxStaticText (this, wxID_ANY, "Name:"), 0,
             wxALIGN_CENTER_VERTICAL);
  m_nameInput = new wxTextCtrl (this, wxID_ANY);
  if (existing != nullptr)
    {
      m_nameInput->SetValue (toWx (existing->name));
    }
  form->Add (m_nameInput, 0, wxEXPAND);

  form->Add (new wxStaticText (this, wxID_ANY, "Group:"), 0,
             wxALIGN_CENTER_VERTICAL);
  m_groupChoice = new wxChoice (this, wxID_ANY);
  m_choiceGroupIds.push_back ("");
  m_groupChoice->Append ("(no group)");
  int select = 0;
  for (const auto &group : data.groups)
    {
      m_choiceGroupIds.push_back (group.id);
      m_groupChoice->Append (toWx (group.id + " - " + group.name));
      if (existing != nullptr && group.id == existing->groupId)
        {
          select = static_cast<int> (m_choiceGroupIds.size ()) - 1;
        }
    }
  m_groupChoice->SetSelection (select);
  form->Add (m_groupChoice, 0, wxEXPAND);

  root->Add (form, 0, wxEXPAND | wxALL, 10);
  root->Add (CreateButtonSizer (wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 10);
  SetSizerAndFit (root);
  SetSize (wxSize (560, -1));

  m_idInput->SetFocus ();

  Bind (wxEVT_BUTTON, &StudentDialog::OnOk, this, wxID_OK);
}

Student
StudentDialog::GetResult () const
{
  return m_result;
}

void
StudentDialog::OnOk (wxCommandEvent &)
{
  const std::string id = utils::trimStr (fromWx (m_idInput->GetValue ()));
  const std::string name = utils::trimStr (fromWx (m_nameInput->GetValue ()));

  if (id.empty ())
    {
      wxMessageBox ("Student ID cannot be empty.", "Invalid Input",
                    wxOK | wxICON_EXCLAMATION, this);
      return;
    }
  if (name.empty ())
    {
      wxMessageBox ("Student name cannot be empty.", "Invalid Input",
                    wxOK | wxICON_EXCLAMATION, this);
      return;
    }
  // Duplicate NIM check is case-insensitive so "S001" and "s001" cannot
  // both be registered.
  if (!utils::equalsIgnoreCase (id, m_originalId))
    {
      for (const auto &student : m_data.students)
        {
          if (utils::equalsIgnoreCase (student.id, id))
            {
              wxMessageBox (
                  wxString::Format ("A student with ID %s already exists.",
                                    toWx (id)),
                  "Invalid Input", wxOK | wxICON_EXCLAMATION, this);
              return;
            }
        }
    }

  const int selection = m_groupChoice->GetSelection ();
  m_result.id = id;
  m_result.name = name;
  m_result.groupId
      = selection > 0 ? m_choiceGroupIds[static_cast<std::size_t> (selection)]
                      : "";
  EndModal (wxID_OK);
}

GroupDialog::GroupDialog (wxWindow *parent, const AppData &data,
                          const Group *existing)
    : wxDialog (parent, wxID_ANY,
                existing != nullptr ? "Edit Group" : "Add Group"),
      m_data (data), m_originalName (existing != nullptr ? existing->name : "")
{
  // The ID is predefined and read-only; new groups get the next free one.
  m_result.id = existing != nullptr ? existing->id : data.NextGroupId ();

  auto *root = new wxBoxSizer (wxVERTICAL);
  auto *form = new wxFlexGridSizer (2, 6, 8);
  form->AddGrowableCol (1);

  form->Add (new wxStaticText (this, wxID_ANY, "Name:"), 0,
             wxALIGN_CENTER_VERTICAL);
  m_nameInput = new wxTextCtrl (this, wxID_ANY);
  if (existing != nullptr)
    {
      m_nameInput->SetValue (toWx (existing->name));
    }
  form->Add (m_nameInput, 0, wxEXPAND);

  form->Add (new wxStaticText (this, wxID_ANY, "ID:"), 0,
             wxALIGN_CENTER_VERTICAL);
  m_idLabel = new wxStaticText (
      this, wxID_ANY, toWx (m_result.id + " (assigned automatically)"));
  form->Add (m_idLabel, 0, wxALIGN_CENTER_VERTICAL);

  root->Add (form, 0, wxEXPAND | wxALL, 10);
  root->Add (CreateButtonSizer (wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 10);
  SetSizerAndFit (root);
  SetSize (wxSize (560, -1));

  m_nameInput->SetFocus ();

  Bind (wxEVT_BUTTON, &GroupDialog::OnOk, this, wxID_OK);
}

Group
GroupDialog::GetResult () const
{
  return m_result;
}

void
GroupDialog::OnOk (wxCommandEvent &)
{
  const std::string name = utils::trimStr (fromWx (m_nameInput->GetValue ()));

  if (name.empty ())
    {
      wxMessageBox ("Group name cannot be empty.", "Invalid Input",
                    wxOK | wxICON_EXCLAMATION, this);
      return;
    }

  if (!utils::equalsIgnoreCase (name, m_originalName))
    {
      for (const auto &group : m_data.groups)
        {
          if (utils::equalsIgnoreCase (group.name, name))
            {
              const wxString message
                  = wxString::Format ("A group named %s already exists.\n\n"
                                      "Keep this name anyway?",
                                      toWx (name));
              if (wxMessageBox (message, "Duplicate Name",
                                wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION,
                                this)
                  != wxID_YES)
                {
                  return;
                }
              break;
            }
        }
    }

  m_result.name = name;
  EndModal (wxID_OK);
}

SessionDialog::SessionDialog (wxWindow *parent, const AppData &data,
                              const Session *existing)
    : wxDialog (parent, wxID_ANY,
                existing != nullptr ? "Edit Consultation Session"
                                    : "Add Consultation Session"),
      m_data (data), m_sessionId (existing != nullptr ? existing->id : 0),
      m_editing (existing != nullptr)
{
  auto *root = new wxBoxSizer (wxVERTICAL);
  auto *form = new wxFlexGridSizer (2, 6, 8);
  form->AddGrowableCol (1);

  form->Add (new wxStaticText (this, wxID_ANY, "Group:"), 0,
             wxALIGN_CENTER_VERTICAL);
  m_groupChoice = new wxChoice (this, wxID_ANY);
  m_choiceGroupIds.push_back ("");
  m_groupChoice->Append ("(select a group)");
  int select = 0;
  for (const auto &group : data.groups)
    {
      m_choiceGroupIds.push_back (group.id);
      m_groupChoice->Append (toWx (group.id + " - " + group.name));
      if (existing != nullptr && group.id == existing->groupId)
        {
          select = static_cast<int> (m_choiceGroupIds.size ()) - 1;
        }
    }
  m_groupChoice->SetSelection (select);
  form->Add (m_groupChoice, 0, wxEXPAND);

  form->Add (new wxStaticText (this, wxID_ANY, "Date:"), 0,
             wxALIGN_CENTER_VERTICAL);
  m_dateInput = new wxDatePickerCtrl (this, wxID_ANY);
  form->Add (m_dateInput, 0, wxEXPAND);

  form->Add (new wxStaticText (this, wxID_ANY, "Time:"), 0,
             wxALIGN_CENTER_VERTICAL);
  auto *timeRow = new wxBoxSizer (wxHORIZONTAL);
  m_hourInput
      = new wxSpinCtrl (this, wxID_ANY, wxEmptyString, wxDefaultPosition,
                        wxDefaultSize, wxSP_ARROW_KEYS, 0, 23, 9);
  m_hourInput->SetMinSize (wxSize (56, -1));
  m_minuteInput
      = new wxSpinCtrl (this, wxID_ANY, wxEmptyString, wxDefaultPosition,
                        wxDefaultSize, wxSP_ARROW_KEYS, 0, 59, 0);
  m_minuteInput->SetMinSize (wxSize (56, -1));
  timeRow->Add (m_hourInput, 0, wxRIGHT, 4);
  timeRow->Add (new wxStaticText (this, wxID_ANY, ":"), 0,
                wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
  timeRow->Add (m_minuteInput, 0);
  form->Add (timeRow, 0);

  form->Add (new wxStaticText (this, wxID_ANY, "Mode:"), 0,
             wxALIGN_CENTER_VERTICAL);
  m_modeChoice = new wxChoice (this, wxID_ANY);
  m_modeChoice->Append ("Online");
  m_modeChoice->Append ("Offline");
  form->Add (m_modeChoice, 0, wxEXPAND);

  root->Add (form, 0, wxEXPAND | wxALL, 10);

  root->Add (new wxStaticText (this, wxID_ANY,
                               "Member grades (leave blank to skip):"),
             0, wxLEFT | wxRIGHT | wxTOP, 10);
  m_gradesArea = new wxScrolledWindow (this, wxID_ANY, wxDefaultPosition,
                                       wxDefaultSize, wxVSCROLL);
  m_gradesArea->SetScrollRate (0, 8);
  // A minimum height is essential: the dialog is fitted while this area
  // is still empty, so without it the area collapses and clips all rows.
  m_gradesArea->SetMinSize (wxSize (-1, 240));
  root->Add (m_gradesArea, 1, wxEXPAND | wxLEFT | wxRIGHT, 10);
  root->Add (CreateButtonSizer (wxOK | wxCANCEL), 0, wxEXPAND | wxALL, 10);
  SetSizerAndFit (root);
  SetSize (wxSize (640, -1));

  if (existing != nullptr)
    {
      m_groupId = existing->groupId;
      m_groupChoice->Enable (false);

      const wxDateTime moment (existing->timestamp);
      m_dateInput->SetValue (moment);
      m_hourInput->SetValue (moment.GetHour ());
      m_minuteInput->SetValue (moment.GetMinute ());
      m_modeChoice->SetSelection (existing->mode == SessionMode::Online ? 0
                                                                        : 1);

      std::map<std::string, const SessionScore *> scoreMap;
      for (const auto *score : m_data.ScoresOfSession (existing->id))
        {
          scoreMap[score->studentId] = score;
        }

      std::vector<GradeRow> rows;
      for (const auto *member : m_data.MembersOf (m_groupId))
        {
          GradeRow row;
          row.student = member;
          const auto it = scoreMap.find (member->id);
          if (it != scoreMap.end ())
            {
              row.hasScore = true;
              row.score = it->second->score;
              scoreMap.erase (it);
            }
          rows.push_back (row);
        }
      // Students who left the group keep their recorded grades visible so
      // they are not silently dropped on save.
      for (const auto &entry : scoreMap)
        {
          const Student *student = m_data.FindStudent (entry.first);
          if (student != nullptr)
            {
              GradeRow row;
              row.student = student;
              row.member = false;
              row.hasScore = true;
              row.score = entry.second->score;
              rows.push_back (row);
            }
        }
      ShowGradeInputs (rows, "This group has no members yet.");
    }
  else
    {
      m_modeChoice->SetSelection (0);
      RebuildForSelectedGroup ();
    }

  m_groupChoice->Bind (wxEVT_CHOICE, &SessionDialog::OnGroupSelected, this);
  Bind (wxEVT_BUTTON, &SessionDialog::OnOk, this, wxID_OK);
}

Session
SessionDialog::GetSession () const
{
  return m_result;
}

const std::vector<SessionScore> &
SessionDialog::GetScores () const
{
  return m_resultScores;
}

void
SessionDialog::OnGroupSelected (wxCommandEvent &)
{
  if (m_editing)
    {
      return;
    }
  RebuildForSelectedGroup ();
}

void
SessionDialog::RebuildForSelectedGroup ()
{
  const int selection = m_groupChoice->GetSelection ();
  const std::string groupId
      = selection > 0 ? m_choiceGroupIds[static_cast<std::size_t> (selection)]
                      : "";

  std::vector<GradeRow> rows;
  if (!groupId.empty ())
    {
      for (const auto *member : m_data.MembersOf (groupId))
        {
          GradeRow row;
          row.student = member;
          rows.push_back (row);
        }
    }
  ShowGradeInputs (rows, groupId.empty ()
                             ? "Select a group to enter member grades."
                             : "This group has no members yet.");
}

void
SessionDialog::ShowGradeInputs (const std::vector<GradeRow> &rows,
                                const wxString &emptyHint)
{
  m_gradesArea->DestroyChildren ();
  m_gradeInputs.clear ();

  auto *grid = new wxFlexGridSizer (2, 4, 4);
  grid->AddGrowableCol (0);

  if (rows.empty ())
    {
      grid->Add (new wxStaticText (m_gradesArea, wxID_ANY, emptyHint), 0,
                 wxALIGN_CENTER_VERTICAL);
      grid->AddSpacer (0);
    }

  for (const auto &row : rows)
    {
      std::string label = row.student->id + " - " + row.student->name;
      if (!row.member)
        {
          label += " (not a member)";
        }

      grid->Add (new wxStaticText (m_gradesArea, wxID_ANY, toWx (label)), 0,
                 wxALIGN_CENTER_VERTICAL);
      auto *input = new wxTextCtrl (m_gradesArea, wxID_ANY);
      input->SetMinSize (wxSize (90, -1));
      if (row.hasScore)
        {
          input->SetValue (wxString::Format ("%.2f", row.score));
        }
      grid->Add (input, 0, wxALIGN_CENTER_VERTICAL);
      m_gradeInputs.emplace_back (row.student->id, input);
    }

  m_gradesArea->SetSizer (grid, true);
  // SetSizer alone does not position the children, and the already-shown
  // dialog never receives a size event for this window, so without an
  // explicit Layout all inputs would stay stacked in the top-left corner.
  m_gradesArea->Layout ();
  m_gradesArea->FitInside ();
}

void
SessionDialog::OnOk (wxCommandEvent &)
{
  const int selection = m_groupChoice->GetSelection ();
  if (selection <= 0)
    {
      wxMessageBox ("Please select a group.", "Invalid Input",
                    wxOK | wxICON_EXCLAMATION, this);
      return;
    }
  const std::string groupId
      = m_editing ? m_groupId
                  : m_choiceGroupIds[static_cast<std::size_t> (selection)];

  wxDateTime date = m_dateInput->GetValue ();
  if (!date.IsValid ())
    {
      wxMessageBox ("Please pick a valid date.", "Invalid Input",
                    wxOK | wxICON_EXCLAMATION, this);
      return;
    }
  date.SetHour (static_cast<int> (m_hourInput->GetValue ()));
  date.SetMinute (static_cast<int> (m_minuteInput->GetValue ()));
  date.SetSecond (0);

  m_result.id = m_sessionId;
  m_result.groupId = groupId;
  m_result.timestamp = date.GetTicks ();
  m_result.mode = m_modeChoice->GetSelection () == 0 ? SessionMode::Online
                                                     : SessionMode::Offline;

  m_resultScores.clear ();
  for (const auto &input : m_gradeInputs)
    {
      const std::string text
          = utils::trimStr (fromWx (input.second->GetValue ()));
      if (text.empty ())
        {
          continue;
        }

      double score = 0.0;
      if (!parseScore (text, score) || score < 0.0 || score > 100.0)
        {
          wxMessageBox (
              wxString::Format ("The grade for %s must be a number between "
                                "0 and 100.",
                                toWx (input.first)),
              "Invalid Grade", wxOK | wxICON_EXCLAMATION, this);
          return;
        }
      SessionScore entry;
      entry.sessionId = m_sessionId;
      entry.studentId = input.first;
      entry.score = score;
      m_resultScores.push_back (entry);
    }

  EndModal (wxID_OK);
}

ImportDialog::ImportDialog (wxWindow *parent, AppData &data, Target target)
    : wxDialog (parent, wxID_ANY,
                target == Target::Students ? "Import Students"
                                           : "Import Groups"),
      m_data (data), m_target (target)
{
  auto *root = new wxBoxSizer (wxVERTICAL);

  const wxString help
      = target == Target::Students
            ? wxString ("One student per line, using one of:\n")
                  + "  Name - StudentID\n" + "  Name - StudentID - Group\n"
                  + "\n"
                  + "The group is optional and may be a group ID "
                    "(e.g. G01)\nor an exact group name.\n"
                  + "Lines referencing an unknown group are skipped.\n"
                  + "Example:\n" + "  Alice Smith - 2110512001\n"
                  + "  Bob Jones - 2110512002 - G01\n" + "\n"
                  + "Empty lines and lines starting with # are ignored."
            : wxString ("One group name per line.\n\n")
                  + "The ID (G01, G02, ...) is assigned automatically;\n"
                    "duplicate names are skipped.\n"
                  + "Example:\n" + "  Alpha Group\n" + "  Beta Group\n" + "\n"
                  + "Empty lines and lines starting with # are ignored.";
  root->Add (new wxStaticText (this, wxID_ANY, help), 0, wxALL, 10);

  auto *fileRow = new wxBoxSizer (wxHORIZONTAL);
  auto *loadButton = new wxButton (this, wxID_ANY, "Load from file...");
  fileRow->Add (loadButton, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
  fileRow->Add (new wxStaticText (this, wxID_ANY, "or paste text below:"), 0,
                wxALIGN_CENTER_VERTICAL);
  root->Add (fileRow, 0, wxLEFT | wxRIGHT | wxTOP, 10);

  m_text = new wxTextCtrl (this, wxID_ANY, wxEmptyString, wxDefaultPosition,
                           wxSize (520, 280), wxTE_MULTILINE);
  root->Add (m_text, 1, wxEXPAND | wxALL, 10);
  root->Add (CreateButtonSizer (wxOK | wxCANCEL), 0,
             wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
  SetSizerAndFit (root);
  SetSize (wxSize (600, -1));

  loadButton->Bind (wxEVT_BUTTON, &ImportDialog::OnLoadFile, this);
  Bind (wxEVT_BUTTON, &ImportDialog::OnOk, this, wxID_OK);
}

const ImportSummary &
ImportDialog::GetSummary () const
{
  return m_summary;
}

std::vector<Student>
ImportDialog::TakeImportedStudents ()
{
  return std::move (m_students);
}

std::vector<Group>
ImportDialog::TakeImportedGroups ()
{
  return std::move (m_groups);
}

void
ImportDialog::OnLoadFile (wxCommandEvent &)
{
  wxFileDialog dialog (this, "Choose a text file", "", "",
                       "Text files (*.txt)|*.txt|All files (*.*)|*.*",
                       wxFD_OPEN | wxFD_FILE_MUST_EXIST);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }

  std::ifstream in (fromWx (dialog.GetPath ()), std::ios::binary);
  if (!in.is_open ())
    {
      wxMessageBox ("Could not open the file.", "Import", wxOK | wxICON_ERROR,
                    this);
      return;
    }

  std::string content ((std::istreambuf_iterator<char> (in)),
                       std::istreambuf_iterator<char> ());
  if (content.compare (0, 3, "\xEF\xBB\xBF") == 0)
    {
      content.erase (0, 3);
    }
  m_text->SetValue (toWx (content));
}

void
ImportDialog::OnOk (wxCommandEvent &)
{
  m_students.clear ();
  m_groups.clear ();
  m_summary = ImportSummary{};

  // Case-insensitive sets so "S001" and "s001" count as the same ID.
  std::set<std::string> seenIds;
  std::set<std::string> seenGroupNames;
  std::istringstream stream (fromWx (m_text->GetValue ()));
  std::string raw;
  while (std::getline (stream, raw))
    {
      const std::string line = utils::trimStr (raw);
      if (line.empty () || line[0] == '#')
        {
          continue;
        }

      if (m_target == Target::Students)
        {
          const auto parts = splitOn (line, '-');
          if (parts.size () < 2 || parts.size () > 3)
            {
              ++m_summary.invalidLines;
              continue;
            }

          Student student;
          student.name = utils::trimStr (parts[0]);
          student.id = utils::trimStr (parts[1]);
          const std::string groupRef
              = parts.size () == 3 ? utils::trimStr (parts[2]) : "";
          if (student.name.empty () || student.id.empty ())
            {
              ++m_summary.invalidLines;
              continue;
            }

          std::string lowerId = student.id;
          std::transform (lowerId.begin (), lowerId.end (), lowerId.begin (),
                          [] (unsigned char c)
                            { return static_cast<char> (std::tolower (c)); });
          bool duplicate = seenIds.count (lowerId) > 0;
          for (const auto &existing : m_data.students)
            {
              if (utils::equalsIgnoreCase (existing.id, student.id))
                {
                  duplicate = true;
                  break;
                }
            }
          if (duplicate)
            {
              ++m_summary.duplicates;
              continue;
            }

          if (!groupRef.empty ())
            {
              // The group reference may be an ID (e.g. G01) or the exact
              // group name; IDs take precedence.
              const Group *resolved = nullptr;
              for (const auto &group : m_data.groups)
                {
                  if (utils::equalsIgnoreCase (group.id, groupRef))
                    {
                      resolved = &group;
                      break;
                    }
                }
              if (resolved == nullptr)
                {
                  for (const auto &group : m_data.groups)
                    {
                      if (utils::equalsIgnoreCase (group.name, groupRef))
                        {
                          resolved = &group;
                          break;
                        }
                    }
                }
              if (resolved == nullptr)
                {
                  ++m_summary.unknownGroups;
                  continue;
                }
              student.groupId = resolved->id;
            }

          seenIds.insert (lowerId);
          m_students.push_back (std::move (student));
          ++m_summary.imported;
        }
      else
        {
          // Group lines are just names; IDs are assigned when the import
          // is applied.
          const std::string name = line;
          std::string lowerName = name;
          std::transform (lowerName.begin (), lowerName.end (),
                          lowerName.begin (), [] (unsigned char c)
                            { return static_cast<char> (std::tolower (c)); });

          bool duplicate = seenGroupNames.count (lowerName) > 0;
          for (const auto &existing : m_data.groups)
            {
              if (utils::equalsIgnoreCase (existing.name, name))
                {
                  duplicate = true;
                  break;
                }
            }
          if (duplicate)
            {
              ++m_summary.duplicates;
              continue;
            }

          seenGroupNames.insert (lowerName);
          m_groups.push_back (Group{ "", name });
          ++m_summary.imported;
        }
    }

  if (m_summary.imported == 0)
    {
      wxString message = "Nothing was imported.";
      if (m_summary.invalidLines > 0)
        {
          message += wxString::Format ("\n%d line(s) had an invalid format.",
                                       m_summary.invalidLines);
        }
      if (m_summary.duplicates > 0)
        {
          message += wxString::Format ("\n%d line(s) had a duplicate ID.",
                                       m_summary.duplicates);
        }
      if (m_summary.unknownGroups > 0)
        {
          message
              += wxString::Format ("\n%d line(s) referenced an unknown group.",
                                   m_summary.unknownGroups);
        }
      if (m_summary.TotalSkipped () == 0)
        {
          message = "No entries found.";
        }

      // Keep the dialog open so the text can be fixed and retried.
      wxMessageBox (message, "Import", wxOK | wxICON_EXCLAMATION, this);
      return;
    }

  EndModal (wxID_OK);
}
