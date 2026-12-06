#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "app_data.hpp"
#include "page_base.hpp"

class MainFrame;
class wxButton;
class wxChoice;
class wxDatePickerCtrl;
class wxListCtrl;

class SessionsPage : public PageBase
{
public:
  SessionsPage (MainFrame &frame, wxWindow *parent);

  void RefreshData () override;
  void OnToolbarAdd () override;
  void OnToolbarEdit () override;
  void OnToolbarDelete () override;
  void FocusSearch () override;

private:
  void AddSession ();
  void EditSelected ();
  void DeleteSelected ();

  void RebuildGroupChoice ();
  void RebuildList ();
  void ResetFilters ();
  void ShowContextMenu (const wxPoint &position);

  [[nodiscard]] GradeFilter BuildFilter () const;
  [[nodiscard]] std::vector<std::uint32_t> SelectedSessionIds () const;

  MainFrame &m_frame;
  wxChoice *m_groupChoice = nullptr;
  std::vector<std::string> m_choiceGroupIds;
  wxChoice *m_modeChoice = nullptr;
  wxDatePickerCtrl *m_fromInput = nullptr;
  wxDatePickerCtrl *m_toInput = nullptr;
  wxButton *m_resetButton = nullptr;
  wxListCtrl *m_list = nullptr;
  std::vector<std::uint32_t> m_rowSessionIds;
};
