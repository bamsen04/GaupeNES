#include "mainframe.h"
#include "gamepanel.h"
#include <wx/filedlg.h>
#include <wx/filename.h>

namespace
{
    enum
    {
        ID_LOAD_ROM = wxID_HIGHEST + 1,
        ID_RESET
    };
}

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "GaupeNES")
{
    Controller &pad = emulator.controller1;
    pad.setKey(Controller::Up, 'W');
    pad.setKey(Controller::Down, 'S');
    pad.setKey(Controller::Left, 'A');
    pad.setKey(Controller::Right, 'D');
    pad.setKey(Controller::A, WXK_SPACE);
    pad.setKey(Controller::B, WXK_SHIFT);
    pad.setKey(Controller::Start, WXK_RETURN);
    pad.setKey(Controller::Select, WXK_BACK);

    auto *file = new wxMenu;
    file->Append(ID_LOAD_ROM, "&Load ROM...\tCtrl+O");
    file->Append(ID_RESET, "&Reset\tCtrl+R");

    auto *bar = new wxMenuBar;
    bar->Append(file, "&File");
    SetMenuBar(bar);

    panel = new GamePanel(this, emulator);
    SetClientSize(512, 480);
    SetMinClientSize(wxSize(256, 240));
    Centre();

    Bind(wxEVT_MENU, &MainFrame::onLoadRom, this, ID_LOAD_ROM);
    Bind(wxEVT_MENU, &MainFrame::onReset, this, ID_RESET);
    Bind(wxEVT_CLOSE_WINDOW, &MainFrame::onClose, this);
    Bind(wxEVT_ACTIVATE, [this](wxActivateEvent &event)
         {
             if (event.GetActive())
                 panel->SetFocus();
             event.Skip();
         });
    Bind(wxEVT_MENU_CLOSE, [this](wxMenuEvent &event)
         {
             CallAfter([this] { panel->SetFocus(); });
             event.Skip();
         });

    timer.Bind(wxEVT_TIMER, [this](wxTimerEvent &) { panel->update(); });
    timer.Start(8);

    panel->SetFocus();
}

void MainFrame::openRom(const wxString &path)
{
    std::string error;
    if (!emulator.loadRom(std::filesystem::path(path.ToStdWstring()), error))
    {
        wxMessageBox(error, "Could not load ROM", wxOK | wxICON_ERROR, this);
        return;
    }

    currentRom = path;
    SetTitle("GaupeNES - " + wxFileName(path).GetName());
    panel->SetFocus();
}

void MainFrame::onLoadRom(wxCommandEvent &)
{
    wxFileDialog dialog(this, "Load ROM", "", "", "NES roms (*.nes)|*.nes|All files|*.*",
                        wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dialog.ShowModal() == wxID_OK)
        openRom(dialog.GetPath());
}

void MainFrame::onReset(wxCommandEvent &)
{
    if (!currentRom.empty())
        openRom(currentRom);
}

void MainFrame::onClose(wxCloseEvent &event)
{
    timer.Stop();
    emulator.stop();
    event.Skip();
}
