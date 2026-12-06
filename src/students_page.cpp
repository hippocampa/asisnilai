#include "students_page.hpp"

#include <algorithm>
#include <ctime>
#include <set>
#include <utility>

#include "dialogs.hpp"
#include "main_frame.hpp"
#include "utils.hpp"
#include "wx_util.hpp"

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

StudentsPage::StudentsPage (MainFrame &frame, wxWindow *parent)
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
  m_list->InsertColumn (0, "Student ID", wxLIST_FORMAT_LEFT, 170);
  m_list->InsertColumn (1, "Name", wxLIST_FORMAT_LEFT, 280);
  m_list->InsertColumn (2, "Group", wxLIST_FORMAT_LEFT, 170);

  auto *details = new wxPanel (splitter);
  auto *detailsRoot = new wxBoxSizer (wxVERTICAL);
  m_nameLabel = new wxStaticText (details, wxID_ANY, "No student selected");
  makeBold (m_nameLabel);
  detailsRoot->Add (m_nameLabel, 0, wxLEFT | wxRIGHT | wxTOP, 6);
  m_groupLabel = new wxStaticText (details, wxID_ANY, "");
  detailsRoot->Add (m_groupLabel, 0, wxLEFT | wxRIGHT, 6);
  m_history = new wxListCtrl (details, wxID_ANY, wxDefaultPosition,
                              wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
  m_history->InsertColumn (0, "Date & time", wxLIST_FORMAT_LEFT, 150);
  m_history->InsertColumn (1, "Group", wxLIST_FORMAT_LEFT, 160);
  m_history->InsertColumn (2, "Mode", wxLIST_FORMAT_LEFT, 90);
  m_history->InsertColumn (3, "Grade", wxLIST_FORMAT_RIGHT, 80);
  detailsRoot->Add (m_history, 1, wxEXPAND | wxALL, 6);
  m_statsLabel = new wxStaticText (details, wxID_ANY, "");
  detailsRoot->Add (m_statsLabel, 0, wxLEFT | wxRIGHT | wxBOTTOM, 6);
  details->SetSizer (detailsRoot);

  splitter->SplitHorizontally (m_list, details, 300);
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
                        AddStudent ();
                      }
                    else
                      {
                        event.Skip ();
                      }
                  });
  m_list->Bind (
      wxEVT_MENU, [this] (wxCommandEvent &) { AddStudent (); }, ID_MENU_ADD);
  m_list->Bind (
      wxEVT_MENU, [this] (wxCommandEvent &) { EditSelected (); },
      ID_MENU_EDIT);
  m_list->Bind (
      wxEVT_MENU, [this] (wxCommandEvent &) { DeleteSelected (); },
      ID_MENU_DELETE);
}

void
StudentsPage::RefreshData ()
{
  RebuildList ();
  UpdateDetails ();
}

void
StudentsPage::OnToolbarAdd ()
{
  AddStudent ();
}

void
StudentsPage::OnToolbarEdit ()
{
  EditSelected ();
}

void
StudentsPage::OnToolbarDelete ()
{
  DeleteSelected ();
}

void
StudentsPage::FocusSearch ()
{
  m_search->SetFocus ();
}

void
StudentsPage::ShowContextMenu (const wxPoint &position)
{
  wxMenu menu;
  menu.Append (ID_MENU_ADD, "&Add Student...\tIns");
  menu.Append (ID_MENU_EDIT, "&Edit Student...");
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
StudentsPage::AddStudent ()
{
  StudentDialog dialog (this, m_frame.GetData (), nullptr);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }
  m_frame.GetData ().students.push_back (dialog.GetResult ());
  m_frame.MarkDirty ();
  m_frame.RefreshAll ();
}

void
StudentsPage::EditSelected ()
{
  const auto ids = SelectedStudentIds ();
  if (ids.empty ())
    {
      m_frame.SetStatus ("Select a student first.");
      return;
    }

  AppData &data = m_frame.GetData ();
  Student *student = data.FindStudent (ids.front ());
  if (student == nullptr)
    {
      return;
    }

  StudentDialog dialog (this, data, student);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }

  const Student result = dialog.GetResult ();
  if (result.id != student->id)
    {
      data.RenameStudent (student->id, result.id);
    }
  student->name = result.name;
  student->groupId = result.groupId;
  m_frame.MarkDirty ();
  m_frame.RefreshAll ();
}

void
StudentsPage::DeleteSelected ()
{
  const auto ids = SelectedStudentIds ();
  if (ids.empty ())
    {
      m_frame.SetStatus ("Select a student first.");
      return;
    }

  const AppData &data = m_frame.GetData ();
  int scoreCount = 0;
  for (const auto &id : ids)
    {
      for (const auto &score : data.scores)
        {
          if (score.studentId == id)
            {
              ++scoreCount;
            }
        }
    }

  const wxString message = wxString::Format (
      "Delete %d student(s)?\n\nTheir %d grade entries will also be "
      "removed.",
      static_cast<int> (ids.size ()), scoreCount);
  if (wxMessageDialog (this, message, "Delete Students",
                       wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION)
          .ShowModal ()
      != wxID_YES)
    {
      return;
    }

  for (const auto &id : ids)
    {
      m_frame.GetData ().RemoveStudent (id);
    }
  m_frame.MarkDirty ();
  m_frame.RefreshAll ();
  m_frame.SetStatus (wxString::Format ("%d student(s) deleted.",
                                       static_cast<int> (ids.size ())));
}

void
StudentsPage::RebuildList ()
{
  const auto previous = SelectedStudentIds ();
  const std::string needle = fromWx (m_search->GetValue ());
  const AppData &data = m_frame.GetData ();

  m_rowIds.clear ();
  m_list->DeleteAllItems ();

  long row = 0;
  for (const auto &student : data.students)
    {
      if (!needle.empty () && !utils::containsIgnoreCase (student.id, needle)
          && !utils::containsIgnoreCase (student.name, needle))
        {
          continue;
        }

      m_list->InsertItem (row, toWx (student.id));
      m_list->SetItem (row, 1, toWx (student.name));
      wxString groupCell = "-";
      if (!student.groupId.empty ())
        {
          const Group *group = data.FindGroup (student.groupId);
          groupCell
              = group != nullptr ? toWx (group->name) : toWx (student.groupId);
        }
      m_list->SetItem (row, 2, groupCell);
      m_rowIds.push_back (student.id);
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
StudentsPage::UpdateDetails ()
{
  const AppData &data = m_frame.GetData ();
  const auto ids = SelectedStudentIds ();
  m_history->DeleteAllItems ();

  const std::string id = ids.empty () ? "" : ids.front ();
  const Student *student = id.empty () ? nullptr : data.FindStudent (id);
  if (student == nullptr)
    {
      m_nameLabel->SetLabel ("No student selected");
      m_groupLabel->SetLabel ("");
      m_statsLabel->SetLabel ("");
      return;
    }

  m_nameLabel->SetLabel (toWx (student->name) + " (" + toWx (student->id)
                         + ")");

  wxString groupText = "Group: -";
  if (!student->groupId.empty ())
    {
      const Group *group = data.FindGroup (student->groupId);
      groupText = group != nullptr ? "Group: " + toWx (group->name) + " ("
                                         + toWx (group->id) + ")"
                                   : "Group: " + toWx (student->groupId);
    }
  m_groupLabel->SetLabel (groupText);

  std::vector<std::pair<const Session *, double>> entries;
  for (const auto &score : data.scores)
    {
      if (score.studentId != id)
        {
          continue;
        }
      const Session *session = data.FindSession (score.sessionId);
      if (session != nullptr)
        {
          entries.emplace_back (session, score.score);
        }
    }
  std::sort (entries.begin (), entries.end (),
             [] (const auto &a, const auto &b)
               { return a.first->timestamp < b.first->timestamp; });

  long row = 0;
  for (const auto &entry : entries)
    {
      m_history->InsertItem (
          row, toWx (utils::formatTimestamp (entry.first->timestamp)));
      const Group *group = data.FindGroup (entry.first->groupId);
      m_history->SetItem (row, 1,
                          group != nullptr ? toWx (group->name)
                                           : toWx (entry.first->groupId));
      m_history->SetItem (
          row, 2, toWx (std::string (sessionModeName (entry.first->mode))));
      m_history->SetItem (row, 3, wxString::Format ("%.2f", entry.second));
      ++row;
    }

  const StudentStats stats = data.StatsForStudent (id, GradeFilter{});
  if (stats.sessionCount == 0)
    {
      m_statsLabel->SetLabel ("No graded consultation sessions yet.");
    }
  else
    {
      m_statsLabel->SetLabel (wxString::Format (
          "%d sessions - cumulative %.2f - average %.2f", stats.sessionCount,
          stats.cumulative, stats.average));
    }
}

std::vector<std::string>
StudentsPage::SelectedStudentIds () const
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
