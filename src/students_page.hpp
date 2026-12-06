#pragma once

#include <string>
#include <vector>

#include "page_base.hpp"

class MainFrame;
class wxListCtrl;
class wxSearchCtrl;
class wxStaticText;

class StudentsPage : public PageBase
{
public:
  StudentsPage (MainFrame &frame, wxWindow *parent);

  void RefreshData () override;
  void OnToolbarAdd () override;
  void OnToolbarEdit () override;
  void OnToolbarDelete () override;
  void FocusSearch () override;

private:
  void AddStudent ();
  void EditSelected ();
  void DeleteSelected ();

  void RebuildList ();
  void UpdateDetails ();
  void ShowContextMenu (const wxPoint &position);

  [[nodiscard]] std::vector<std::string> SelectedStudentIds () const;

  MainFrame &m_frame;
  wxSearchCtrl *m_search = nullptr;
  wxListCtrl *m_list = nullptr;
  wxStaticText *m_nameLabel = nullptr;
  wxStaticText *m_groupLabel = nullptr;
  wxListCtrl *m_history = nullptr;
  wxStaticText *m_statsLabel = nullptr;
  std::vector<std::string> m_rowIds;
};
