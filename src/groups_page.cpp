#include "groups_page.hpp"

#include <algorithm>
#include <set>

#include "dialogs.hpp"
#include "main_frame.hpp"
#include "utils.hpp"
#include "wx_util.hpp"

#include <wx/font.h>
#include <wx/listctrl.h>
#include <wx/menu.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/splitter.h>
#include <wx/srchctrl.h>
#include <wx/stattext.h>

namespace
{

constexpr int ID_MENU_ADD = wxID_HIGHEST + 100;
constexpr int ID_MENU_EDIT = ID_MENU_ADD + 1;
constexpr int ID_MENU_DELETE = ID_MENU_EDIT + 1;

void
makeBold (wxStaticText *text)
{
  wxFont font = text->GetFont ();
  font.MakeBold ();
  text->SetFont (font);
}

} // namespace

GroupsPage::GroupsPage (MainFrame &frame, wxWindow *parent)
    : PageBase (parent), m_frame (frame)
{
  auto *root = new wxBoxSizer (wxVERTICAL);

  auto *searchRow = new wxBoxSizer (wxHORIZONTAL);
  searchRow->Add (new wxStaticText (this, wxID_ANY, "Search:"), 0,
                  wxALIGN_CENTER_VERTICAL | wxRIGHT, 6);
  m_search = new wxSearchCtrl (this, wxID_ANY);
  searchRow->Add (m_search, 1, wxEXPAND);
  root->Add (searchRow, 0, wxEXPAND | wxALL, 6);

  auto *splitter = new wxSplitterWindow (this, wxID_ANY, wxDefaultPosition,
                                         wxDefaultSize, wxSP_LIVE_UPDATE);
  splitter->SetMinimumPaneSize (120);

  m_list = new wxListCtrl (splitter, wxID_ANY, wxDefaultPosition,
                           wxDefaultSize, wxLC_REPORT);
  m_list->InsertColumn (0, "Group ID", wxLIST_FORMAT_LEFT, 130);
  m_list->InsertColumn (1, "Name", wxLIST_FORMAT_LEFT, 240);
  m_list->InsertColumn (2, "Members", wxLIST_FORMAT_RIGHT, 80);

  auto *details = new wxPanel (splitter);
  auto *detailsRoot = new wxBoxSizer (wxVERTICAL);
  m_nameLabel = new wxStaticText (details, wxID_ANY, "No group selected");
  makeBold (m_nameLabel);
  detailsRoot->Add (m_nameLabel, 0, wxLEFT | wxRIGHT | wxTOP, 6);

  auto *splitter2 = new wxSplitterWindow (details, wxID_ANY, wxDefaultPosition,
                                          wxDefaultSize, wxSP_LIVE_UPDATE);
  splitter2->SetMinimumPaneSize (80);

  auto *membersPanel = new wxPanel (splitter2);
  auto *membersRoot = new wxBoxSizer (wxVERTICAL);
  membersRoot->Add (new wxStaticText (membersPanel, wxID_ANY, "Members"), 0,
                    wxALL, 2);
  m_members = new wxListCtrl (membersPanel, wxID_ANY, wxDefaultPosition,
                              wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
  m_members->InsertColumn (0, "Student ID", wxLIST_FORMAT_LEFT, 170);
  m_members->InsertColumn (1, "Name", wxLIST_FORMAT_LEFT, 240);
  m_members->InsertColumn (2, "Sessions", wxLIST_FORMAT_RIGHT, 80);
  m_members->InsertColumn (3, "Average", wxLIST_FORMAT_RIGHT, 80);
  membersRoot->Add (m_members, 1, wxEXPAND);
  membersPanel->SetSizer (membersRoot);

  auto *historyPanel = new wxPanel (splitter2);
  auto *historyRoot = new wxBoxSizer (wxVERTICAL);
  historyRoot->Add (
      new wxStaticText (historyPanel, wxID_ANY, "Consultation history"), 0,
      wxALL, 2);
  m_history = new wxListCtrl (historyPanel, wxID_ANY, wxDefaultPosition,
                              wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
  m_history->InsertColumn (0, "Date & time", wxLIST_FORMAT_LEFT, 150);
  m_history->InsertColumn (1, "Mode", wxLIST_FORMAT_LEFT, 90);
  m_history->InsertColumn (2, "Grades", wxLIST_FORMAT_RIGHT, 80);
  m_history->InsertColumn (3, "Average", wxLIST_FORMAT_RIGHT, 80);
  historyRoot->Add (m_history, 1, wxEXPAND);
  historyPanel->SetSizer (historyRoot);

  splitter2->SplitVertically (membersPanel, historyPanel, 200);
  detailsRoot->Add (splitter2, 1, wxEXPAND | wxALL, 6);
  m_statsLabel = new wxStaticText (details, wxID_ANY, "");
  detailsRoot->Add (m_statsLabel, 0, wxLEFT | wxRIGHT | wxBOTTOM, 6);
  details->SetSizer (detailsRoot);

  splitter->SplitHorizontally (m_list, details, 200);
  root->Add (splitter, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 6);
  SetSizer (root);

  m_search->Bind (wxEVT_TEXT,
                  [this] (wxCommandEvent &)
                    {
                      RebuildList ();
                      UpdateDetails ();
                    });
  m_list->Bind (wxEVT_LIST_ITEM_SELECTED,
                [this] (wxListEvent &) { UpdateDetails (); });
  m_list->Bind (wxEVT_LIST_ITEM_ACTIVATED,
                [this] (wxListEvent &) { EditSelected (); });
  m_list->Bind (wxEVT_LIST_ITEM_RIGHT_CLICK, [this] (wxListEvent &event)
                  { ShowContextMenu (event.GetPoint ()); });
  m_list->Bind (wxEVT_CONTEXT_MENU,
                [this] (wxContextMenuEvent &event)
                  {
                    if (event.GetPosition () == wxDefaultPosition)
                      {
                        ShowContextMenu (wxDefaultPosition);
                      }
                    else
                      {
                        ShowContextMenu (
                            m_list->ScreenToClient (event.GetPosition ()));
                      }
                  });
  m_list->Bind (wxEVT_KEY_DOWN,
                [this] (wxKeyEvent &event)
                  {
                    if (event.GetKeyCode () == WXK_DELETE)
                      {
                        DeleteSelected ();
                      }
                    else if (event.GetKeyCode () == WXK_INSERT)
                      {
                        AddGroup ();
                      }
                    else
                      {
                        event.Skip ();
                      }
                  });
  m_list->Bind (
      wxEVT_MENU, [this] (wxCommandEvent &) { AddGroup (); }, ID_MENU_ADD);
  m_list->Bind (
      wxEVT_MENU, [this] (wxCommandEvent &) { EditSelected (); },
      ID_MENU_EDIT);
  m_list->Bind (
      wxEVT_MENU, [this] (wxCommandEvent &) { DeleteSelected (); },
      ID_MENU_DELETE);
}

void
GroupsPage::RefreshData ()
{
  RebuildList ();
  UpdateDetails ();
}

void
GroupsPage::OnToolbarAdd ()
{
  AddGroup ();
}

void
GroupsPage::OnToolbarEdit ()
{
  EditSelected ();
}

void
GroupsPage::OnToolbarDelete ()
{
  DeleteSelected ();
}

void
GroupsPage::FocusSearch ()
{
  m_search->SetFocus ();
}

void
GroupsPage::ShowContextMenu (const wxPoint &position)
{
  wxMenu menu;
  menu.Append (ID_MENU_ADD, "&Add Group...\tIns");
  menu.Append (ID_MENU_EDIT, "&Edit Group...");
  menu.Append (ID_MENU_DELETE, "&Delete Selected\tDel");
  if (position == wxDefaultPosition)
    {
      PopupMenu (&menu);
    }
  else
    {
      PopupMenu (&menu, position);
    }
}

void
GroupsPage::AddGroup ()
{
  GroupDialog dialog (this, m_frame.GetData (), nullptr);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }
  m_frame.GetData ().groups.push_back (dialog.GetResult ());
  m_frame.MarkDirty ();
  m_frame.RefreshAll ();
}

void
GroupsPage::EditSelected ()
{
  const auto ids = SelectedGroupIds ();
  if (ids.empty ())
    {
      m_frame.SetStatus ("Select a group first.");
      return;
    }

  AppData &data = m_frame.GetData ();
  Group *group = data.FindGroup (ids.front ());
  if (group == nullptr)
    {
      return;
    }

  GroupDialog dialog (this, data, group);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }

  // Group IDs are predefined and never change; only the name is edited.
  group->name = dialog.GetResult ().name;
  m_frame.MarkDirty ();
  m_frame.RefreshAll ();
}

void
GroupsPage::DeleteSelected ()
{
  const auto ids = SelectedGroupIds ();
  if (ids.empty ())
    {
      m_frame.SetStatus ("Select a group first.");
      return;
    }

  const AppData &data = m_frame.GetData ();
  int sessionCount = 0;
  int memberCount = 0;
  int gradeCount = 0;
  for (const auto &id : ids)
    {
      memberCount += static_cast<int> (data.MembersOf (id).size ());
      for (const Session *session : data.SessionsOfGroup (id))
        {
          ++sessionCount;
          gradeCount += data.StatsForSession (session->id).gradedCount;
        }
    }

  const wxString message = wxString::Format (
      "Delete %d group(s)?\n\nTheir %d consultation session(s) with %d "
      "grade entries will be removed, and %d member(s) will be unassigned.",
      static_cast<int> (ids.size ()), sessionCount, gradeCount, memberCount);
  if (wxMessageDialog (this, message, "Delete Groups",
                       wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION)
          .ShowModal ()
      != wxID_YES)
    {
      return;
    }

  for (const auto &id : ids)
    {
      m_frame.GetData ().RemoveGroup (id);
    }
  m_frame.MarkDirty ();
  m_frame.RefreshAll ();
  m_frame.SetStatus (wxString::Format ("%d group(s) deleted.",
                                       static_cast<int> (ids.size ())));
}

void
GroupsPage::RebuildList ()
{
  const auto previous = SelectedGroupIds ();
  const std::string needle = fromWx (m_search->GetValue ());
  const AppData &data = m_frame.GetData ();

  m_rowIds.clear ();
  m_list->DeleteAllItems ();

  long row = 0;
  for (const auto &group : data.groups)
    {
      if (!needle.empty () && !utils::containsIgnoreCase (group.id, needle)
          && !utils::containsIgnoreCase (group.name, needle))
        {
          continue;
        }

      m_list->InsertItem (row, toWx (group.id));
      m_list->SetItem (row, 1, toWx (group.name));
      m_list->SetItem (
          row, 2,
          wxString::Format (
              "%d", static_cast<int> (data.MembersOf (group.id).size ())));
      m_rowIds.push_back (group.id);
      ++row;
    }

  if (!previous.empty ())
    {
      std::set<std::string> keep (previous.begin (), previous.end ());
      for (long index = 0; index < static_cast<long> (m_rowIds.size ());
           ++index)
        {
          if (keep.count (m_rowIds[static_cast<std::size_t> (index)]) > 0)
            {
              m_list->SetItemState (index, wxLIST_STATE_SELECTED,
                                    wxLIST_STATE_SELECTED);
              m_list->EnsureVisible (index);
            }
        }
    }
}

void
GroupsPage::UpdateDetails ()
{
  const AppData &data = m_frame.GetData ();
  const auto ids = SelectedGroupIds ();
  m_members->DeleteAllItems ();
  m_history->DeleteAllItems ();

  const std::string id = ids.empty () ? "" : ids.front ();
  const Group *group = id.empty () ? nullptr : data.FindGroup (id);
  if (group == nullptr)
    {
      m_nameLabel->SetLabel ("No group selected");
      m_statsLabel->SetLabel ("");
      return;
    }

  m_nameLabel->SetLabel (toWx (group->name) + " (" + toWx (group->id) + ")");

  const auto members = data.MembersOf (id);
  long row = 0;
  double averageSum = 0.0;
  int gradedMembers = 0;
  for (const auto *member : members)
    {
      const StudentStats stats
          = data.StatsForStudent (member->id, GradeFilter{});
      if (stats.sessionCount > 0)
        {
          averageSum += stats.average;
          ++gradedMembers;
        }

      m_members->InsertItem (row, toWx (member->id));
      m_members->SetItem (row, 1, toWx (member->name));
      m_members->SetItem (row, 2, wxString::Format ("%d", stats.sessionCount));
      m_members->SetItem (row, 3,
                          stats.sessionCount > 0
                              ? wxString::Format ("%.2f", stats.average)
                              : "-");
      ++row;
    }

  const auto sessions = data.SessionsOfGroup (id);
  row = 0;
  for (const auto *session : sessions)
    {
      const SessionStats stats = data.StatsForSession (session->id);
      m_history->InsertItem (
          row, toWx (utils::formatTimestamp (session->timestamp)));
      m_history->SetItem (
          row, 1, toWx (std::string (sessionModeName (session->mode))));
      m_history->SetItem (row, 2, wxString::Format ("%d", stats.gradedCount));
      m_history->SetItem (row, 3,
                          stats.gradedCount > 0
                              ? wxString::Format ("%.2f", stats.average)
                              : "-");
      ++row;
    }

  if (gradedMembers > 0)
    {
      m_statsLabel->SetLabel (
          wxString::Format ("Group average: %.2f (%d of %d member(s) graded)",
                            averageSum / gradedMembers, gradedMembers,
                            static_cast<int> (members.size ())));
    }
  else
    {
      m_statsLabel->SetLabel ("No member has been graded yet.");
    }
}

std::vector<std::string>
GroupsPage::SelectedGroupIds () const
{
  std::vector<std::string> ids;
  long item = -1;
  while ((item
          = m_list->GetNextItem (item, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED))
         != -1)
    {
      if (item < static_cast<long> (m_rowIds.size ()))
        {
          ids.push_back (m_rowIds[static_cast<std::size_t> (item)]);
        }
    }
  return ids;
}
