#include "main_frame.hpp"

#include <exception>
#include <filesystem>
#include <utility>

#include "dialogs.hpp"
#include "grades_page.hpp"
#include "groups_page.hpp"
#include "report.hpp"
#include "sessions_page.hpp"
#include "storage.hpp"
#include "students_page.hpp"
#include "wx_util.hpp"

#include <wx/app.h>
#include <wx/artprov.h>
#include <wx/choicdlg.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/menu.h>
#include <wx/msgdlg.h>
#include <wx/notebook.h>
#include <wx/sizer.h>
#include <wx/statusbr.h>
#include <wx/stdpaths.h>
#include <wx/toolbar.h>

#include <wx/msw/registry.h>

#include <shlobj.h>

namespace
{

constexpr int ID_EXPORT_FULL = wxID_HIGHEST + 1;
constexpr int ID_EXPORT_GROUP = ID_EXPORT_FULL + 1;
constexpr int ID_EXPORT_STUDENT = ID_EXPORT_GROUP + 1;
constexpr int ID_EXPORT_RECAP = ID_EXPORT_STUDENT + 1;
constexpr int ID_PAGE_STUDENTS = ID_EXPORT_RECAP + 1;
constexpr int ID_PAGE_GROUPS = ID_PAGE_STUDENTS + 1;
constexpr int ID_PAGE_SESSIONS = ID_PAGE_GROUPS + 1;
constexpr int ID_PAGE_GRADES = ID_PAGE_SESSIONS + 1;
constexpr int ID_TOOLBAR_ADD = ID_PAGE_GRADES + 1;
constexpr int ID_TOOLBAR_EDIT = ID_TOOLBAR_ADD + 1;
constexpr int ID_TOOLBAR_DELETE = ID_TOOLBAR_EDIT + 1;
constexpr int ID_IMPORT_STUDENTS = ID_TOOLBAR_DELETE + 1;
constexpr int ID_IMPORT_GROUPS = ID_IMPORT_STUDENTS + 1;
constexpr int ID_FOCUS_SEARCH = ID_IMPORT_GROUPS + 1;
constexpr int ID_ASSOCIATE_FILES = ID_FOCUS_SEARCH + 1;

// Writes the default (unnamed) value of a registry key, creating the key
// if needed.
bool
writeClassDefaultValue (const wxString &keyPath, const wxString &value)
{
  wxRegKey key (wxRegKey::HKCU, keyPath);
  if (!key.Exists () && !key.Create ())
    {
      return false;
    }
  return key.SetValue (wxEmptyString, value);
}

} // namespace

MainFrame::MainFrame ()
    : wxFrame (nullptr, wxID_ANY, "AsisNilai", wxDefaultPosition,
               wxDefaultSize, wxDEFAULT_FRAME_STYLE)
{
  SetMinSize (wxSize (860, 540));

  BuildMenu ();
  BuildToolbar ();
  CreateStatusBar ();
  SetStatus ("Ready");

  m_notebook = new wxNotebook (this, wxID_ANY);
  m_studentsPage = new StudentsPage (*this, m_notebook);
  m_groupsPage = new GroupsPage (*this, m_notebook);
  m_sessionsPage = new SessionsPage (*this, m_notebook);
  m_gradesPage = new GradesPage (*this, m_notebook);
  m_notebook->AddPage (m_studentsPage, "Students");
  m_notebook->AddPage (m_groupsPage, "Groups");
  m_notebook->AddPage (m_sessionsPage, "Sessions");
  m_notebook->AddPage (m_gradesPage, "Grades");

  auto *root = new wxBoxSizer (wxVERTICAL);
  root->Add (m_notebook, 1, wxEXPAND);
  SetSizer (root);
  SetSize (wxSize (1020, 660));
  SetIcon (wxIcon ("ASISNILAI"));
  Centre (wxBOTH);

  Bind (wxEVT_MENU, &MainFrame::OnNew, this, wxID_NEW);
  Bind (wxEVT_MENU, &MainFrame::OnOpen, this, wxID_OPEN);
  Bind (wxEVT_MENU, &MainFrame::OnSave, this, wxID_SAVE);
  Bind (wxEVT_MENU, &MainFrame::OnSaveAs, this, wxID_SAVEAS);
  Bind (wxEVT_MENU, &MainFrame::OnQuit, this, wxID_EXIT);
  Bind (wxEVT_MENU, &MainFrame::OnAbout, this, wxID_ABOUT);
  Bind (wxEVT_MENU, &MainFrame::OnExportFull, this, ID_EXPORT_FULL);
  Bind (wxEVT_MENU, &MainFrame::OnExportGroup, this, ID_EXPORT_GROUP);
  Bind (wxEVT_MENU, &MainFrame::OnExportStudent, this, ID_EXPORT_STUDENT);
  Bind (wxEVT_MENU, &MainFrame::OnExportRecap, this, ID_EXPORT_RECAP);
  Bind (wxEVT_MENU, &MainFrame::OnPageCommand, this, ID_PAGE_STUDENTS);
  Bind (wxEVT_MENU, &MainFrame::OnPageCommand, this, ID_PAGE_GROUPS);
  Bind (wxEVT_MENU, &MainFrame::OnPageCommand, this, ID_PAGE_SESSIONS);
  Bind (wxEVT_MENU, &MainFrame::OnPageCommand, this, ID_PAGE_GRADES);
  Bind (wxEVT_MENU, &MainFrame::OnToolbarCommand, this, ID_TOOLBAR_ADD);
  Bind (wxEVT_MENU, &MainFrame::OnToolbarCommand, this, ID_TOOLBAR_EDIT);
  Bind (wxEVT_MENU, &MainFrame::OnToolbarCommand, this, ID_TOOLBAR_DELETE);
  Bind (wxEVT_MENU, &MainFrame::OnImportStudents, this, ID_IMPORT_STUDENTS);
  Bind (wxEVT_MENU, &MainFrame::OnImportGroups, this, ID_IMPORT_GROUPS);
  Bind (wxEVT_MENU, &MainFrame::OnFocusSearch, this, ID_FOCUS_SEARCH);
  Bind (wxEVT_MENU, &MainFrame::OnAssociateFiles, this, ID_ASSOCIATE_FILES);
  Bind (wxEVT_NOTEBOOK_PAGE_CHANGED, &MainFrame::OnNotebookPageChanged, this,
        m_notebook->GetId ());
  Bind (wxEVT_CLOSE_WINDOW, &MainFrame::OnClose, this);

  RefreshAll ();
  UpdateTitle ();
}

void
MainFrame::MarkDirty ()
{
  m_dirty = true;
  UpdateTitle ();
}

void
MainFrame::RefreshAll ()
{
  m_studentsPage->RefreshData ();
  m_groupsPage->RefreshData ();
  m_sessionsPage->RefreshData ();
  m_gradesPage->RefreshData ();
  UpdateToolbarForCurrentPage ();
}

void
MainFrame::SetStatus (const wxString &text)
{
  if (wxStatusBar *status = GetStatusBar ())
    {
      status->SetStatusText (text);
    }
}

bool
MainFrame::OpenFile (const std::string &path)
{
  AppData loaded;
  try
    {
      storage::Load (loaded, path);
    }
  catch (const std::exception &error)
    {
      wxMessageBox ("Could not open the file:\n" + toWx (error.what ()),
                    "Open Failed", wxOK | wxICON_ERROR, this);
      return false;
    }

  m_data = std::move (loaded);
  m_filePath = path;
  m_dirty = false;
  RefreshAll ();
  UpdateTitle ();
  SetStatus ("Opened " + toWx (path));
  return true;
}

bool
MainFrame::ConfirmDiscardChanges (const wxString &action)
{
  if (!m_dirty)
    {
      return true;
    }

  const wxString name = m_filePath.empty () ? wxString ("the untitled "
                                                        "document")
                                            : toWx (m_filePath);
  wxMessageDialog dialog (
      this, "Save changes to " + name + " before you " + action + "?",
      "Unsaved Changes", wxYES_NO | wxCANCEL | wxICON_QUESTION);
  dialog.SetYesNoLabels ("Save", "Discard");

  switch (dialog.ShowModal ())
    {
    case wxID_YES:
      return Save ();
    case wxID_NO:
      return true;
    default:
      return false;
    }
}

bool
MainFrame::SaveTo (const std::string &path)
{
  try
    {
      storage::Save (m_data, path);
    }
  catch (const std::exception &error)
    {
      wxMessageBox ("Could not save the file:\n" + toWx (error.what ()),
                    "Save Failed", wxOK | wxICON_ERROR, this);
      return false;
    }

  m_dirty = false;
  UpdateTitle ();
  SetStatus ("Saved " + toWx (path));
  return true;
}

bool
MainFrame::Save ()
{
  if (m_filePath.empty ())
    {
      return SaveAs ();
    }
  return SaveTo (m_filePath);
}

bool
MainFrame::SaveAs ()
{
  wxFileDialog dialog (this, "Save As", "", "untitled.asnl",
                       "AsisNilai document (*.asnl)|*.asnl",
                       wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
  if (dialog.ShowModal () != wxID_OK)
    {
      return false;
    }

  const std::string path = fromWx (dialog.GetPath ());
  if (!SaveTo (path))
    {
      return false;
    }
  m_filePath = path;
  UpdateTitle ();
  return true;
}

void
MainFrame::New ()
{
  if (!ConfirmDiscardChanges ("create a new document"))
    {
      return;
    }
  m_data = AppData ();
  m_filePath.clear ();
  m_dirty = false;
  RefreshAll ();
  UpdateTitle ();
  SetStatus ("New document created.");
}

void
MainFrame::Open ()
{
  if (!ConfirmDiscardChanges ("open another document"))
    {
      return;
    }

  wxFileDialog dialog (this, "Open", "", "",
                       "AsisNilai document (*.asnl)|*.asnl|All files "
                       "(*.*)|*.*",
                       wxFD_OPEN | wxFD_FILE_MUST_EXIST);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }
  OpenFile (fromWx (dialog.GetPath ()));
}

void
MainFrame::UpdateTitle ()
{
  wxString name = "Untitled";
  if (!m_filePath.empty ())
    {
      name = wxFileName (toWx (m_filePath)).GetFullName ();
    }
  SetTitle ("AsisNilai - " + name + (m_dirty ? wxString (" *") : ""));
}

void
MainFrame::OnNew (wxCommandEvent &)
{
  New ();
}

void
MainFrame::OnOpen (wxCommandEvent &)
{
  Open ();
}

void
MainFrame::OnSave (wxCommandEvent &)
{
  Save ();
}

void
MainFrame::OnSaveAs (wxCommandEvent &)
{
  SaveAs ();
}

void
MainFrame::OnQuit (wxCommandEvent &)
{
  Close (false);
}

void
MainFrame::OnAbout (wxCommandEvent &)
{
  wxMessageBox ("AsisNilai 1.2.1\n\n"
                "A desktop application for managing and tracking student "
                "group consultation sessions.\n\n"
                "All data is stored offline in the custom .asnl binary "
                "format.",
                "About AsisNilai", wxOK | wxICON_INFORMATION, this);
}

void
MainFrame::OnToolbarCommand (wxCommandEvent &event)
{
  auto *page = static_cast<PageBase *> (m_notebook->GetCurrentPage ());
  if (page == nullptr)
    {
      return;
    }

  switch (event.GetId ())
    {
    case ID_TOOLBAR_ADD:
      page->OnToolbarAdd ();
      break;
    case ID_TOOLBAR_EDIT:
      page->OnToolbarEdit ();
      break;
    case ID_TOOLBAR_DELETE:
      page->OnToolbarDelete ();
      break;
    default:
      break;
    }
}

void
MainFrame::OnPageCommand (wxCommandEvent &event)
{
  const int page = event.GetId () - ID_PAGE_STUDENTS;
  m_notebook->SetSelection (page);
  m_notebook->GetCurrentPage ()->SetFocus ();
}

void
MainFrame::OnNotebookPageChanged (wxBookCtrlEvent &)
{
  UpdateToolbarForCurrentPage ();
}

void
MainFrame::UpdateToolbarForCurrentPage ()
{
  auto *page = m_notebook->GetCurrentPage ();
  const bool editable = page != nullptr && page != m_gradesPage;
  if (wxToolBar *toolbar = GetToolBar ())
    {
      toolbar->EnableTool (ID_TOOLBAR_ADD, editable);
      toolbar->EnableTool (ID_TOOLBAR_EDIT, editable);
      toolbar->EnableTool (ID_TOOLBAR_DELETE, editable);
    }
}

void
MainFrame::OnFocusSearch (wxCommandEvent &)
{
  auto *page = static_cast<PageBase *> (m_notebook->GetCurrentPage ());
  if (page != nullptr)
    {
      page->FocusSearch ();
    }
}

void
MainFrame::OnAssociateFiles (wxCommandEvent &)
{
  // Per-user association in HKEY_CURRENT_USER, so no administrator rights
  // are needed and uninstalling (the installer removes these keys) undoes
  // it cleanly.
  const wxString exePath = wxStandardPaths::Get ().GetExecutablePath ();
  const wxString progId = "AsisNilai.Document";

  bool ok = true;
  ok = ok && writeClassDefaultValue ("Software\\Classes\\.asnl", progId);
  ok = ok
       && writeClassDefaultValue ("Software\\Classes\\" + progId,
                                  "AsisNilai Data File");
  ok = ok
       && writeClassDefaultValue (
           "Software\\Classes\\" + progId + "\\DefaultIcon", exePath + ",0");
  ok = ok
       && writeClassDefaultValue ("Software\\Classes\\" + progId
                                      + "\\shell\\open\\command",
                                  "\"" + exePath + "\" \"%1\"");
  if (!ok)
    {
      wxMessageBox ("Could not write the file association to the registry.",
                    "File Association", wxOK | wxICON_ERROR, this);
      return;
    }

  SHChangeNotify (SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
  wxMessageBox ("AsisNilai is now the default application for .asnl files.\n"
                "Double-clicking a data file opens it in AsisNilai.",
                "File Association", wxOK | wxICON_INFORMATION, this);
}

void
MainFrame::OnImportStudents (wxCommandEvent &)
{
  ImportDialog dialog (this, m_data, ImportDialog::Target::Students);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }

  const ImportSummary summary = dialog.GetSummary ();
  for (auto &student : dialog.TakeImportedStudents ())
    {
      m_data.students.push_back (std::move (student));
    }
  MarkDirty ();
  RefreshAll ();
  ShowImportSummary ("Import Students", summary, "student");
  SetStatus (wxString::Format ("%d student(s) imported.", summary.imported));
}

void
MainFrame::OnImportGroups (wxCommandEvent &)
{
  ImportDialog dialog (this, m_data, ImportDialog::Target::Groups);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }

  const ImportSummary summary = dialog.GetSummary ();
  for (auto &group : dialog.TakeImportedGroups ())
    {
      group.id = m_data.NextGroupId ();
      m_data.groups.push_back (std::move (group));
    }
  MarkDirty ();
  RefreshAll ();
  ShowImportSummary ("Import Groups", summary, "group");
  SetStatus (wxString::Format ("%d group(s) imported.", summary.imported));
}

void
MainFrame::ShowImportSummary (const wxString &title,
                              const ImportSummary &summary,
                              const wxString &noun)
{
  wxString text
      = wxString::Format ("Imported %d %s(s).", summary.imported, noun);
  if (summary.TotalSkipped () > 0)
    {
      text += "\n\nSkipped:";
      if (summary.invalidLines > 0)
        {
          text += wxString::Format ("\n- %d line(s) with an invalid format",
                                    summary.invalidLines);
        }
      if (summary.duplicates > 0)
        {
          text += wxString::Format ("\n- %d duplicate ID(s)",
                                    summary.duplicates);
        }
      if (summary.unknownGroups > 0)
        {
          text += wxString::Format (
              "\n- %d line(s) referencing an unknown group",
              summary.unknownGroups);
        }
    }
  wxMessageBox (text, title, wxOK | wxICON_INFORMATION, this);
}

void
MainFrame::OnExportFull (wxCommandEvent &)
{
  ExportHtml ("Full Report", report::BuildFullReport (m_data));
}

void
MainFrame::OnExportGroup (wxCommandEvent &)
{
  if (m_data.groups.empty ())
    {
      wxMessageBox ("There are no groups to export yet.",
                    "Export Group Report", wxOK | wxICON_INFORMATION, this);
      return;
    }

  wxArrayString choices;
  for (const auto &group : m_data.groups)
    {
      choices.Add (toWx (group.id + " - " + group.name));
    }

  wxSingleChoiceDialog dialog (
      this, "Select the group to export:", "Export Group Report", choices);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }
  const std::string groupId
      = m_data.groups[static_cast<std::size_t> (dialog.GetSelection ())].id;
  ExportHtml ("Group Report", report::BuildGroupReport (m_data, groupId));
}

void
MainFrame::OnExportStudent (wxCommandEvent &)
{
  if (m_data.students.empty ())
    {
      wxMessageBox ("There are no students to export yet.",
                    "Export Student Report", wxOK | wxICON_INFORMATION, this);
      return;
    }

  wxArrayString choices;
  for (const auto &student : m_data.students)
    {
      choices.Add (toWx (student.id + " - " + student.name));
    }

  wxSingleChoiceDialog dialog (
      this, "Select the student to export:", "Export Student Report", choices);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }
  const std::string studentId
      = m_data.students[static_cast<std::size_t> (dialog.GetSelection ())].id;
  ExportHtml ("Student Report",
              report::BuildStudentReport (m_data, studentId));
}

void
MainFrame::OnExportRecap (wxCommandEvent &)
{
  ExportHtml ("Grade Recap", report::BuildRecapReport (m_data));
}

void
MainFrame::OnClose (wxCloseEvent &event)
{
  if (event.CanVeto () && !ConfirmDiscardChanges ("quit"))
    {
      event.Veto ();
      return;
    }
  event.Skip ();
}

void
MainFrame::BuildMenu ()
{
  auto *fileMenu = new wxMenu;
  fileMenu->Append (wxID_NEW, "&New\tCtrl-N", "Create a new empty document");
  fileMenu->Append (wxID_OPEN, "&Open...\tCtrl-O",
                    "Open an existing document");
  fileMenu->Append (wxID_SAVE, "&Save\tCtrl-S", "Save the current document");
  fileMenu->Append (wxID_SAVEAS, "Save &As...\tCtrl-Shift-S",
                    "Save the current document to a new file");
  fileMenu->AppendSeparator ();
  fileMenu->Append (ID_IMPORT_STUDENTS, "&Import Students...\tCtrl-I",
                    "Import students from pasted or loaded text");
  fileMenu->Append (ID_IMPORT_GROUPS, "Import &Groups...",
                    "Import groups from pasted or loaded text");
  fileMenu->AppendSeparator ();

  auto *exportMenu = new wxMenu;
  exportMenu->Append (ID_EXPORT_FULL, "&Full Report...\tCtrl-E",
                      "Export the complete consultation history and grades");
  exportMenu->Append (ID_EXPORT_GROUP, "&Group Report...",
                      "Export one group's members and consultation history");
  exportMenu->Append (ID_EXPORT_STUDENT, "&Student Report...",
                      "Export one student's consultation history and grades");
  exportMenu->Append (ID_EXPORT_RECAP, "Grade &Recap...\tCtrl-R",
                      "Export the overall grade recapitulation");
  fileMenu->AppendSubMenu (exportMenu, "E&xport");
  fileMenu->AppendSeparator ();
  fileMenu->Append (ID_ASSOCIATE_FILES, "&Associate .asnl Files",
                    "Open .asnl files with AsisNilai when double-clicked");
  fileMenu->AppendSeparator ();
  fileMenu->Append (wxID_EXIT, "E&xit\tCtrl-Q", "Close the application");

  auto *viewMenu = new wxMenu;
  viewMenu->Append (ID_PAGE_STUDENTS, "&Students\tCtrl-1",
                    "Show the students page");
  viewMenu->Append (ID_PAGE_GROUPS, "&Groups\tCtrl-2", "Show the groups page");
  viewMenu->Append (ID_PAGE_SESSIONS, "&Sessions\tCtrl-3",
                    "Show the consultation sessions page");
  viewMenu->Append (ID_PAGE_GRADES, "Grades\tCtrl-4",
                    "Show the grade recapitulation page");
  viewMenu->AppendSeparator ();
  viewMenu->Append (ID_FOCUS_SEARCH, "Focus &Search\tCtrl-F",
                    "Focus the search or filter of the current page");

  auto *helpMenu = new wxMenu;
  helpMenu->Append (wxID_ABOUT, "&About AsisNilai\tF1",
                    "Show information about the application");

  auto *menuBar = new wxMenuBar;
  menuBar->Append (fileMenu, "&File");
  menuBar->Append (viewMenu, "&View");
  menuBar->Append (helpMenu, "&Help");
  SetMenuBar (menuBar);
}

void
MainFrame::BuildToolbar ()
{
  auto *toolbar
      = CreateToolBar (wxTB_HORIZONTAL | wxTB_TEXT | wxTB_HORZ_LAYOUT);
  toolbar->AddTool (wxID_NEW, "New",
                    wxArtProvider::GetBitmap (wxART_NEW, wxART_TOOLBAR),
                    "Create a new empty document");
  toolbar->AddTool (wxID_OPEN, "Open",
                    wxArtProvider::GetBitmap (wxART_FILE_OPEN, wxART_TOOLBAR),
                    "Open an existing document");
  toolbar->AddTool (wxID_SAVE, "Save",
                    wxArtProvider::GetBitmap (wxART_FILE_SAVE, wxART_TOOLBAR),
                    "Save the current document");
  toolbar->AddSeparator ();
  toolbar->AddTool (ID_TOOLBAR_ADD, "Add",
                    wxArtProvider::GetBitmap (wxART_PLUS, wxART_TOOLBAR),
                    "Add a record to the current page");
  toolbar->AddTool (ID_TOOLBAR_EDIT, "Edit",
                    wxArtProvider::GetBitmap (wxART_EDIT, wxART_TOOLBAR),
                    "Edit the selected record");
  toolbar->AddTool (ID_TOOLBAR_DELETE, "Delete",
                    wxArtProvider::GetBitmap (wxART_MINUS, wxART_TOOLBAR),
                    "Delete the selected record");
  toolbar->Realize ();
}

void
MainFrame::ExportHtml (const wxString &title, const std::string &html)
{
  wxFileDialog dialog (this, "Export " + title, "", "",
                       "HTML report (*.html)|*.html",
                       wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
  if (dialog.ShowModal () != wxID_OK)
    {
      return;
    }

  const std::string path = fromWx (dialog.GetPath ());
  try
    {
      report::WriteFile (html, path);
    }
  catch (const std::exception &error)
    {
      wxMessageBox ("Could not export the report:\n" + toWx (error.what ()),
                    "Export Failed", wxOK | wxICON_ERROR, this);
      return;
    }

  wxMessageBox ("Report exported to:\n" + toWx (path), "Export Complete",
                wxOK | wxICON_INFORMATION, this);
}
