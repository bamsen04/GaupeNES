#include "ui/mainframe.h"
#include <wx/wx.h>

class App : public wxApp
{
public:
    bool OnInit() override
    {
        if (!wxApp::OnInit())
            return false;

        SetAppName("GaupeNES");

        auto *frame = new MainFrame;
        frame->Show();
        if (argc > 1)
            frame->openRom(argv[1]);
        return true;
    }
};

wxIMPLEMENT_APP(App);
