#pragma once
#include "emulator.h"
#include <wx/wx.h>

class GamePanel;

class MainFrame : public wxFrame
{
public:
    MainFrame();

    void openRom(const wxString &path);

private:
    void onLoadRom(wxCommandEvent &event);
    void onReset(wxCommandEvent &event);
    void onClose(wxCloseEvent &event);

    Emulator emulator;
    GamePanel *panel;
    wxTimer timer;
    wxString currentRom;
};
