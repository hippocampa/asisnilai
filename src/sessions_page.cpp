#include "sessions_page.hpp"

#include <algorithm>

#include "dialogs.hpp"
#include "main_frame.hpp"
#include "utils.hpp"
#include "wx_util.hpp"

#include <wx/button.h>
#include <wx/choice.h>
#include <wx/datectrl.h>
#include <wx/dateevt.h>
#include <wx/datetime.h>
#include <wx/listctrl.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

namespace
{

// Midnight of the given day, local time, as a Unix timestamp.
std::time_t
startOfDay (const wxDateTime &date)
{
  wxDateTime day = date;
  day.ResetTime ();
  return day.GetTicks ();
}

} // namespace

SessionsPage::SessionsPage (MainFrame &frame, wxWindow *parent)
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

  m_list = new wxListCtrl (this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                           wxLC_REPORT | wxLC_SINGLE_SEL);
  m_list->InsertColumn (0, "Date & time", wxLIST_FORMAT_LEFT, 150);
  m_list->InsertColumn (1, "Group", wxLIST_FORMAT_LEFT, 200);
  m_list->InsertColumn (2, "Mode", wxLIST_FORMAT_LEFT, 90);
  m_list->InsertColumn (3, "Grades", wxLIST_FORMAT_RIGHT, 80);
  m_list->InsertColumn (4, "Average", wxLIST_FORMAT_RIGHT, 80);
  root->Add (m_list, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);
  SetSizer (root);

  m_groupChoice->Bind (wxEVT_CHOICE,
                       [this] (wxCommandEvent &) { RebuildList (); });
  m_modeChoice->Bind (wxEVT_CHOICE,
                      [this] (wxCommandEvent &) { RebuildList (); });
  m_fromInput->Bind (wxEVT_DATE_CHANGED,
                     [this] (wxDateEvent &) { RebuildList (); });
  m_toInput->Bind (wxEVT_DATE_CHANGED,
                   [this] (wxDateEvent &) { RebuildList (); });
  m_resetButton->Bind (wxEVT_BUTTON,
                       [this] (wxCommandEvent &) { ResetFilters (); });
  m_list->Bind (wxEVT_LIST_ITEM_ACTIVATED,
                [this] (wxListEvent &) { EditSelected (); });
}

void
SessionsPage::RefreshData ()
{
  RebuildGroupChoice ();
  RebuildList ();
}

void
SessionsPage::OnToolbarAdd ()
{
  AddSession ();
}

void
SessionsPage::OnToolbarEdit ()
{
  EditSelected ();
}

void
SessionsPage::OnToolbarDelete ()
{
  DeleteSelected ();
}

void
SessionsPage::AddSession ()
{
  AppData &data = m_frame.GetData ();
  if (data.groups.empty ())
    {
      wxMessageBox ("Create a group before recording a consultation session.",
                    "Add Session", wxOK | wxICON_INFORMATION, this);
      return;
    }

  SessionDialog dialog (this, data, nullptr);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }

  Session session = dialog.GetSession ();
  session.id = data.NextSessionId ();
  data.sessions.push_back (session);
  for (auto score : dialog.GetScores ())
    {
      score.sessionId = session.id;
      data.scores.push_back (score);
    }
  m_frame.MarkDirty ();
  m_frame.RefreshAll ();
  m_frame.SetStatus ("Consultation session added.");
}

void
SessionsPage::EditSelected ()
{
  const std::uint32_t id = SelectedSessionId ();
  if (id == 0)
    {
      m_frame.SetStatus ("Select a session first.");
      return;
    }

  AppData &data = m_frame.GetData ();
  Session *session = data.FindSession (id);
  if (session == nullptr)
    {
      return;
    }

  SessionDialog dialog (this, data, session);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }

  *session = dialog.GetSession ();
  data.RemoveScoresOfSession (session->id);
  for (const auto &score : dialog.GetScores ())
    {
      data.scores.push_back (score);
    }
  m_frame.MarkDirty ();
  m_frame.RefreshAll ();
  m_frame.SetStatus ("Consultation session updated.");
}

void
SessionsPage::DeleteSelected ()
{
  const std::uint32_t id = SelectedSessionId ();
  if (id == 0)
    {
      m_frame.SetStatus ("Select a session first.");
      return;
    }

  const AppData &data = m_frame.GetData ();
  const Session *session = data.FindSession (id);
  if (session == nullptr)
    {
      return;
    }

  const SessionStats stats = data.StatsForSession (id);
  const Group *group = data.FindGroup (session->groupId);
  const wxString message = wxString::Format (
      "Delete the consultation session of %s on %s?\n\n%d grade entries "
      "will also be removed.",
      group != nullptr ? toWx (group->name) : toWx (session->groupId),
      toWx (utils::formatTimestamp (session->timestamp)), stats.gradedCount);
  if (wxMessageDialog (this, message, "Delete Session",
                       wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION)
          .ShowModal ()
      != wxID_YES)
    {
      return;
    }

  m_frame.GetData ().RemoveSession (id);
  m_frame.MarkDirty ();
  m_frame.RefreshAll ();
  m_frame.SetStatus ("Consultation session deleted.");
}

void
SessionsPage::RebuildGroupChoice ()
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
SessionsPage::RebuildList ()
{
  const std::uint32_t previous = SelectedSessionId ();
  const GradeFilter filter = BuildFilter ();
  const AppData &data = m_frame.GetData ();

  m_rowSessionIds.clear ();
  m_list->DeleteAllItems ();

  long row = 0;
  for (const Session *session : data.AllSessionsOrdered ())
    {
      if (!filter.Matches (*session))
        {
          continue;
        }

      m_list->InsertItem (row,
                          toWx (utils::formatTimestamp (session->timestamp)));
      const Group *group = data.FindGroup (session->groupId);
      m_list->SetItem (row, 1,
                       group != nullptr ? toWx (group->name)
                                        : toWx (session->groupId));
      m_list->SetItem (row, 2,
                       toWx (std::string (sessionModeName (session->mode))));
      const SessionStats stats = data.StatsForSession (session->id);
      m_list->SetItem (row, 3, wxString::Format ("%d", stats.gradedCount));
      m_list->SetItem (row, 4,
                       stats.gradedCount > 0
                           ? wxString::Format ("%.2f", stats.average)
                           : "-");
      m_rowSessionIds.push_back (session->id);
      ++row;
    }

  if (previous != 0)
    {
      auto it = std::find (m_rowSessionIds.begin (), m_rowSessionIds.end (),
                           previous);
      if (it != m_rowSessionIds.end ())
        {
          const long index = static_cast<long> (it - m_rowSessionIds.begin ());
          m_list->SetItemState (index, wxLIST_STATE_SELECTED,
                                wxLIST_STATE_SELECTED);
          m_list->EnsureVisible (index);
        }
    }
}

void
SessionsPage::ResetFilters ()
{
  m_groupChoice->SetSelection (0);
  m_modeChoice->SetSelection (0);
  m_fromInput->SetValue (wxDateTime ());
  m_toInput->SetValue (wxDateTime ());
  RebuildList ();
}

GradeFilter
SessionsPage::BuildFilter () const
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

std::uint32_t
SessionsPage::SelectedSessionId () const
{
  const long selection
      = m_list->GetNextItem (-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
  if (selection < 0
      || selection >= static_cast<long> (m_rowSessionIds.size ()))
    {
      return 0;
    }
  return m_rowSessionIds[static_cast<std::size_t> (selection)];
}
