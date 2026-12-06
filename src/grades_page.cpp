#include "grades_page.hpp"

#include "main_frame.hpp"
#include "wx_util.hpp"

#include <wx/button.h>
#include <wx/choice.h>
#include <wx/datectrl.h>
#include <wx/dateevt.h>
#include <wx/datetime.h>
#include <wx/listctrl.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

namespace
{

std::time_t
startOfDay (const wxDateTime &date)
{
  wxDateTime day = date;
  day.ResetTime ();
  return day.GetTicks ();
}

} // namespace

GradesPage::GradesPage (MainFrame &frame, wxWindow *parent)
    : PageBase (parent), m_frame (frame)
{
  auto *root = new wxBoxSizer (wxVERTICAL);

  auto *filterRow = new wxBoxSizer (wxHORIZONTAL);
  filterRow->Add (new wxStaticText (this, wxID_ANY, "Group:"), 0,
                  wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
  m_groupChoice = new wxChoice (this, wxID_ANY);
  m_groupChoice->SetMinSize (wxSize (180, -1));
  filterRow->Add (m_groupChoice, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
  filterRow->Add (new wxStaticText (this, wxID_ANY, "Mode:"), 0,
                  wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
  m_modeChoice = new wxChoice (this, wxID_ANY);
  m_modeChoice->Append ("All");
  m_modeChoice->Append ("Online");
  m_modeChoice->Append ("Offline");
  m_modeChoice->SetSelection (0);
  filterRow->Add (m_modeChoice, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
  filterRow->Add (new wxStaticText (this, wxID_ANY, "From:"), 0,
                  wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
  m_fromInput = new wxDatePickerCtrl (this, wxID_ANY, wxDateTime (),
                                      wxDefaultPosition, wxDefaultSize,
                                      wxDP_ALLOWNONE | wxDP_SHOWCENTURY);
  filterRow->Add (m_fromInput, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
  filterRow->Add (new wxStaticText (this, wxID_ANY, "To:"), 0,
                  wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
  m_toInput = new wxDatePickerCtrl (this, wxID_ANY, wxDateTime (),
                                    wxDefaultPosition, wxDefaultSize,
                                    wxDP_ALLOWNONE | wxDP_SHOWCENTURY);
  filterRow->Add (m_toInput, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
  m_resetButton = new wxButton (this, wxID_ANY, "Reset");
  filterRow->Add (m_resetButton, 0, wxALIGN_CENTER_VERTICAL);
  root->Add (filterRow, 0, wxEXPAND | wxALL, 6);

  root->Add (new wxStaticText (this, wxID_ANY, "Students:"), 0,
             wxLEFT | wxRIGHT | wxTOP, 4);
  m_studentsList
      = new wxListCtrl (this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                        wxLC_REPORT | wxLC_SINGLE_SEL);
  m_studentsList->InsertColumn (0, "Student ID", wxLIST_FORMAT_LEFT, 170);
  m_studentsList->InsertColumn (1, "Name", wxLIST_FORMAT_LEFT, 260);
  m_studentsList->InsertColumn (2, "Group", wxLIST_FORMAT_LEFT, 150);
  m_studentsList->InsertColumn (3, "Sessions", wxLIST_FORMAT_RIGHT, 80);
  m_studentsList->InsertColumn (4, "Cumulative", wxLIST_FORMAT_RIGHT, 100);
  m_studentsList->InsertColumn (5, "Average", wxLIST_FORMAT_RIGHT, 80);
  root->Add (m_studentsList, 3, wxEXPAND | wxLEFT | wxRIGHT, 6);

  root->Add (new wxStaticText (this, wxID_ANY, "Groups:"), 0,
             wxLEFT | wxRIGHT | wxTOP, 8);
  m_groupsList = new wxListCtrl (this, wxID_ANY, wxDefaultPosition,
                                 wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
  m_groupsList->InsertColumn (0, "Group ID", wxLIST_FORMAT_LEFT, 130);
  m_groupsList->InsertColumn (1, "Name", wxLIST_FORMAT_LEFT, 220);
  m_groupsList->InsertColumn (2, "Graded students", wxLIST_FORMAT_RIGHT, 120);
  m_groupsList->InsertColumn (3, "Sessions", wxLIST_FORMAT_RIGHT, 80);
  m_groupsList->InsertColumn (4, "Group average", wxLIST_FORMAT_RIGHT, 110);
  root->Add (m_groupsList, 2, wxEXPAND | wxALL, 6);
  SetSizer (root);

  m_groupChoice->Bind (wxEVT_CHOICE,
                       [this] (wxCommandEvent &) { RebuildTables (); });
  m_modeChoice->Bind (wxEVT_CHOICE,
                      [this] (wxCommandEvent &) { RebuildTables (); });
  m_fromInput->Bind (wxEVT_DATE_CHANGED,
                     [this] (wxDateEvent &) { RebuildTables (); });
  m_toInput->Bind (wxEVT_DATE_CHANGED,
                   [this] (wxDateEvent &) { RebuildTables (); });
  m_resetButton->Bind (wxEVT_BUTTON,
                       [this] (wxCommandEvent &) { ResetFilters (); });
}

void
GradesPage::RefreshData ()
{
  RebuildGroupChoice ();
  RebuildTables ();
}

void
GradesPage::FocusSearch ()
{
  m_groupChoice->SetFocus ();
}

void
GradesPage::RebuildGroupChoice ()
{
  const int selection = m_groupChoice->GetSelection ();
  const std::string current
      = selection >= 0
                && selection < static_cast<int> (m_choiceGroupIds.size ())
            ? m_choiceGroupIds[static_cast<std::size_t> (selection)]
            : "";

  m_choiceGroupIds.clear ();
  m_groupChoice->Clear ();
  m_choiceGroupIds.push_back ("");
  m_groupChoice->Append ("All groups");
  int select = 0;
  for (const auto &group : m_frame.GetData ().groups)
    {
      m_groupChoice->Append (toWx (group.id + " - " + group.name));
      m_choiceGroupIds.push_back (group.id);
      if (group.id == current)
        {
          select = static_cast<int> (m_choiceGroupIds.size ()) - 1;
        }
    }
  m_groupChoice->SetSelection (select);
}

void
GradesPage::RebuildTables ()
{
  const GradeFilter filter = BuildFilter ();
  const AppData &data = m_frame.GetData ();

  m_studentsList->DeleteAllItems ();
  long row = 0;
  for (const auto &student : data.students)
    {
      const StudentStats stats = data.StatsForStudent (student.id, filter);
      // With a group filter, keep members plus anyone graded in sessions
      // of that group (e.g. students who changed groups since).
      if (!filter.groupId.empty () && student.groupId != filter.groupId
          && stats.sessionCount == 0)
        {
          continue;
        }

      m_studentsList->InsertItem (row, toWx (student.id));
      m_studentsList->SetItem (row, 1, toWx (student.name));
      wxString groupCell = "-";
      if (!student.groupId.empty ())
        {
          const Group *group = data.FindGroup (student.groupId);
          groupCell
              = group != nullptr ? toWx (group->name) : toWx (student.groupId);
        }
      m_studentsList->SetItem (row, 2, groupCell);
      m_studentsList->SetItem (row, 3,
                               wxString::Format ("%d", stats.sessionCount));
      m_studentsList->SetItem (row, 4,
                               wxString::Format ("%.2f", stats.cumulative));
      m_studentsList->SetItem (row, 5,
                               stats.sessionCount > 0
                                   ? wxString::Format ("%.2f", stats.average)
                                   : "-");
      ++row;
    }

  m_groupsList->DeleteAllItems ();
  row = 0;
  for (const auto &group : data.groups)
    {
      if (!filter.groupId.empty () && group.id != filter.groupId)
        {
          continue;
        }

      const auto members = data.MembersOf (group.id);
      double averageSum = 0.0;
      int gradedStudents = 0;
      for (const auto *member : members)
        {
          const StudentStats stats = data.StatsForStudent (member->id, filter);
          if (stats.sessionCount > 0)
            {
              averageSum += stats.average;
              ++gradedStudents;
            }
        }

      int sessionCount = 0;
      for (const Session *session : data.AllSessionsOrdered ())
        {
          if (session->groupId == group.id && filter.Matches (*session))
            {
              ++sessionCount;
            }
        }

      m_groupsList->InsertItem (row, toWx (group.id));
      m_groupsList->SetItem (row, 1, toWx (group.name));
      m_groupsList->SetItem (row, 2, wxString::Format ("%d", gradedStudents));
      m_groupsList->SetItem (row, 3, wxString::Format ("%d", sessionCount));
      m_groupsList->SetItem (
          row, 4,
          gradedStudents > 0
              ? wxString::Format ("%.2f", averageSum / gradedStudents)
              : "-");
      ++row;
    }
}

void
GradesPage::ResetFilters ()
{
  m_groupChoice->SetSelection (0);
  m_modeChoice->SetSelection (0);
  m_fromInput->SetValue (wxDateTime ());
  m_toInput->SetValue (wxDateTime ());
  RebuildTables ();
}

GradeFilter
GradesPage::BuildFilter () const
{
  GradeFilter filter;

  const int groupSelection = m_groupChoice->GetSelection ();
  if (groupSelection > 0
      && groupSelection < static_cast<int> (m_choiceGroupIds.size ()))
    {
      filter.groupId
          = m_choiceGroupIds[static_cast<std::size_t> (groupSelection)];
    }

  const int modeSelection = m_modeChoice->GetSelection ();
  if (modeSelection == 1 || modeSelection == 2)
    {
      filter.allModes = false;
      filter.mode
          = modeSelection == 1 ? SessionMode::Online : SessionMode::Offline;
    }

  if (m_fromInput->GetValue ().IsValid ())
    {
      filter.from = startOfDay (m_fromInput->GetValue ());
      filter.hasFrom = true;
    }
  if (m_toInput->GetValue ().IsValid ())
    {
      filter.to = startOfDay (m_toInput->GetValue ()) + 86400 - 1;
      filter.hasTo = true;
    }

  return filter;
}
