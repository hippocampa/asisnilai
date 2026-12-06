#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "app_data.hpp"

#include <wx/choice.h>
#include <wx/datectrl.h>
#include <wx/dialog.h>
#include <wx/scrolwin.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

struct ImportSummary
{
  int imported = 0;
  int invalidLines = 0;
  int duplicates = 0;
  int unknownGroups = 0;

  [[nodiscard]] int
  TotalSkipped () const
  {
    return invalidLines + duplicates + unknownGroups;
  }
};

class ImportDialog : public wxDialog
{
public:
  enum class Target
  {
    Students,
    Groups
  };

  ImportDialog (wxWindow *parent, AppData &data, Target target);

  [[nodiscard]] const ImportSummary &GetSummary () const;
  [[nodiscard]] std::vector<Student> TakeImportedStudents ();
  [[nodiscard]] std::vector<Group> TakeImportedGroups ();

private:
  void OnLoadFile (wxCommandEvent &event);
  void OnOk (wxCommandEvent &event);

  AppData &m_data;
  Target m_target;
  ImportSummary m_summary;
  wxTextCtrl *m_text = nullptr;
  std::vector<Student> m_students;
  std::vector<Group> m_groups;
};

class StudentDialog : public wxDialog
{
public:
  // existing == nullptr creates a new student, otherwise edits it.
  StudentDialog (wxWindow *parent, const AppData &data,
                 const Student *existing);

  [[nodiscard]] Student GetResult () const;

private:
  void OnOk (wxCommandEvent &event);

  const AppData &m_data;
  std::string m_originalId;
  Student m_result;
  wxTextCtrl *m_idInput = nullptr;
  wxTextCtrl *m_nameInput = nullptr;
  wxChoice *m_groupChoice = nullptr;
  std::vector<std::string> m_choiceGroupIds;
};

class GroupDialog : public wxDialog
{
public:
  GroupDialog (wxWindow *parent, const AppData &data, const Group *existing);

  [[nodiscard]] Group GetResult () const;

private:
  void OnOk (wxCommandEvent &event);

  const AppData &m_data;
  std::string m_originalName;
  Group m_result;
  wxStaticText *m_idLabel = nullptr;
  wxTextCtrl *m_nameInput = nullptr;
};

class SessionDialog : public wxDialog
{
public:
  SessionDialog (wxWindow *parent, const AppData &data,
                 const Session *existing);

  [[nodiscard]] Session GetSession () const;
  [[nodiscard]] const std::vector<SessionScore> &GetScores () const;

private:
  void OnOk (wxCommandEvent &event);
  void OnGroupSelected (wxCommandEvent &event);
  void RebuildForSelectedGroup ();

  struct GradeRow
  {
    const Student *student = nullptr;
    bool member = true;
    bool hasScore = false;
    double score = 0.0;
  };

  void ShowGradeInputs (const std::vector<GradeRow> &rows,
                        const wxString &emptyHint);

  const AppData &m_data;
  std::uint32_t m_sessionId = 0;
  std::string m_groupId;
  bool m_editing = false;
  Session m_result;
  std::vector<SessionScore> m_resultScores;
  wxChoice *m_groupChoice = nullptr;
  std::vector<std::string> m_choiceGroupIds;
  wxDatePickerCtrl *m_dateInput = nullptr;
  wxSpinCtrl *m_hourInput = nullptr;
  wxSpinCtrl *m_minuteInput = nullptr;
  wxChoice *m_modeChoice = nullptr;
  wxScrolledWindow *m_gradesArea = nullptr;
  std::vector<std::pair<std::string, wxTextCtrl *>> m_gradeInputs;
};
