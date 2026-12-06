#pragma once

#include <string>
#include <vector>

#include "page_base.hpp"

class MainFrame;
class wxListCtrl;
class wxSearchCtrl;
class wxStaticText;

class GroupsPage : public PageBase
{
public:
  GroupsPage (MainFrame &frame, wxWindow *parent);

  void RefreshData () override;
  void OnToolbarAdd () override;
  void OnToolbarEdit () override;
  void OnToolbarDelete () override;
  void FocusSearch () override;

private:
  void AddGroup ();
  void EditSelected ();
  void DeleteSelected ();

  void RebuildList ();
  void UpdateDetails ();
  void ShowContextMenu (const wxPoint &position);

  [[nodiscard]] std::vector<std::string> SelectedGroupIds () const;

  MainFrame &m_frame;
  wxSearchCtrl *m_search = nullptr;
  wxListCtrl *m_list = nullptr;
  wxStaticText *m_nameLabel = nullptr;
  wxListCtrl *m_members = nullptr;
  wxListCtrl *m_history = nullptr;
  wxStaticText *m_statsLabel = nullptr;
  std::vector<std::string> m_rowIds;
};
