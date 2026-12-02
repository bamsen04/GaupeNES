#pragma once
#include <wx/wx.h>
#include <vector>
#include <stdint.h>

class Emulator;

class GamePanel : public wxPanel
{
public:
    GamePanel(wxWindow *parent, Emulator &emulator);

    void update();

private:
    void onPaint(wxPaintEvent &event);
    void onKeyDown(wxKeyEvent &event);
    void onKeyUp(wxKeyEvent &event);
    void onKillFocus(wxFocusEvent &event);
    void onSize(wxSizeEvent &event);
    void onMouseDown(wxMouseEvent &event);

    Emulator &emulator;
    std::vector<uint32_t> argb;
    wxImage image;
    wxBitmap scaled;
    int scaledFactor = 0;
    int scaledHeight = 0;
    bool dirty = false;
    bool hasFrame = false;
};
