#pragma once

#include <string>

#include <wx/bookctrl.h>
#include <wx/frame.h>

#include "app_data.hpp"

class StudentsPage;
class GroupsPage;
class SessionsPage;
class GradesPage;
class wxNotebook;
class wxToolBar;
struct ImportSummary;

class MainFrame : public wxFrame
{
public:
  MainFrame ();

  // Pages read and mutate the document through these; RefreshData on every
  // page is invoked so all views and grade summaries stay consistent.
  [[nodiscard]] AppData &
  GetData ()
  {
    return m_data;
  }
  void MarkDirty ();
  void RefreshAll ();
  void SetStatus (const wxString &text);

  bool OpenFile (const std::string &path);

private:
  // Returns false when the user cancels (e.g. during Quit with unsaved
  // changes).
  bool ConfirmDiscardChanges (const wxString &action);
  bool SaveTo (const std::string &path);
  bool Save ();
  bool SaveAs ();
  void New ();
  void Open ();
  void UpdateTitle ();

  void OnNew (wxCommandEvent &event);
  void OnOpen (wxCommandEvent &event);
  void OnSave (wxCommandEvent &event);
  void OnSaveAs (wxCommandEvent &event);
  void OnQuit (wxCommandEvent &event);
  void OnAbout (wxCommandEvent &event);
  void OnToolbarCommand (wxCommandEvent &event);
  void OnPageCommand (wxCommandEvent &event);
  void OnFocusSearch (wxCommandEvent &event);
  void OnAssociateFiles (wxCommandEvent &event);
  void OnImportStudents (wxCommandEvent &event);
  void OnImportGroups (wxCommandEvent &event);
  void OnNotebookPageChanged (wxBookCtrlEvent &event);
  void UpdateToolbarForCurrentPage ();
  void ShowImportSummary (const wxString &title, const ImportSummary &summary,
                          const wxString &noun);
  void OnExportFull (wxCommandEvent &event);
  void OnExportGroup (wxCommandEvent &event);
  void OnExportStudent (wxCommandEvent &event);
  void OnExportRecap (wxCommandEvent &event);
  void OnClose (wxCloseEvent &event);

  void BuildMenu ();
  void BuildToolbar ();
  void ExportHtml (const wxString &title, const std::string &html);

  AppData m_data;
  std::string m_filePath;
  bool m_dirty = false;

  wxNotebook *m_notebook = nullptr;
  StudentsPage *m_studentsPage = nullptr;
  GroupsPage *m_groupsPage = nullptr;
  SessionsPage *m_sessionsPage = nullptr;
  GradesPage *m_gradesPage = nullptr;
};
