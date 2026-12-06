#pragma once

#include <wx/panel.h>

// Base class of the four notebook pages so the toolbar's Add/Edit/Delete
// buttons can be dispatched to whichever page is active.
class PageBase : public wxPanel
{
public:
  explicit PageBase (wxWindow *parent) : wxPanel (parent) {}
  ~PageBase () override = default;

  virtual void RefreshData () = 0;
  virtual void
  OnToolbarAdd ()
  {
  }
  virtual void
  OnToolbarEdit ()
  {
  }
  virtual void
  OnToolbarDelete ()
  {
  }
  // Ctrl-F: focus the search or filter control of this page.
  virtual void
  FocusSearch ()
  {
  }
};
