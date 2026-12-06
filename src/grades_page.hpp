#pragma once

#include <string>
#include <vector>

#include "app_data.hpp"
#include "page_base.hpp"

class MainFrame;
class wxButton;
class wxChoice;
class wxDatePickerCtrl;
class wxListCtrl;

class GradesPage : public PageBase
{
public:
  GradesPage (MainFrame &frame, wxWindow *parent);

  void RefreshData () override;
  void FocusSearch () override;

private:
  void RebuildGroupChoice ();
  void RebuildTables ();
  void ResetFilters ();

  [[nodiscard]] GradeFilter BuildFilter () const;

  MainFrame &m_frame;
  wxChoice *m_groupChoice = nullptr;
  std::vector<std::string> m_choiceGroupIds;
  wxChoice *m_modeChoice = nullptr;
  wxDatePickerCtrl *m_fromInput = nullptr;
  wxDatePickerCtrl *m_toInput = nullptr;
  wxButton *m_resetButton = nullptr;
  wxListCtrl *m_studentsList = nullptr;
  wxListCtrl *m_groupsList = nullptr;
};
