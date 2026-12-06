#include "main_frame.hpp"
#include "wx_util.hpp"

#include <string>

#include <wx/app.h>
#include <wx/cmdline.h>

class App : public wxApp
{
public:
  bool OnInit () override;
  void OnInitCmdLine (wxCmdLineParser &parser) override;
  bool OnCmdLineParsed (wxCmdLineParser &parser) override;

private:
  std::string m_fileToOpen;
};

void
App::OnInitCmdLine (wxCmdLineParser &parser)
{
  wxApp::OnInitCmdLine (parser);
  parser.AddParam ("AsisNilai data file", wxCMD_LINE_VAL_STRING,
                   wxCMD_LINE_PARAM_OPTIONAL);
}

bool
App::OnCmdLineParsed (wxCmdLineParser &parser)
{
  if (!wxApp::OnCmdLineParsed (parser))
    {
      return false;
    }
  if (parser.GetParamCount () > 0)
    {
      m_fileToOpen = fromWx (parser.GetParam (0));
    }
  return true;
}

bool
App::OnInit ()
{
  SetAppName ("AsisNilai");

  if (!wxApp::OnInit ())
    {
      return false;
    }

  auto *frame = new MainFrame ();
  frame->Show (true);

  if (!m_fileToOpen.empty ())
    {
      frame->OpenFile (m_fileToOpen);
    }

  return true;
}

wxIMPLEMENT_APP (App);
