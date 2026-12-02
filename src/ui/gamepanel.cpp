#include "gamepanel.h"
#include "emulator.h"
#include <wx/dcbuffer.h>
#include <algorithm>

GamePanel::GamePanel(wxWindow *parent, Emulator &emulator)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxWANTS_CHARS),
      emulator(emulator),
      argb(256 * 240),
      image(256, 240)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetMinSize(wxSize(256, 240));

    Bind(wxEVT_PAINT, &GamePanel::onPaint, this);
    Bind(wxEVT_KEY_DOWN, &GamePanel::onKeyDown, this);
    Bind(wxEVT_KEY_UP, &GamePanel::onKeyUp, this);
    Bind(wxEVT_KILL_FOCUS, &GamePanel::onKillFocus, this);
    Bind(wxEVT_SIZE, &GamePanel::onSize, this);
    Bind(wxEVT_LEFT_DOWN, &GamePanel::onMouseDown, this);
}

void GamePanel::update()
{
    if (!emulator.getFrame(argb.data()))
        return;

    unsigned char *out = image.GetData();
    for (size_t i = 0; i < argb.size(); i++)
    {
        const uint32_t pixel = argb[i];
        out[i * 3] = static_cast<unsigned char>(pixel >> 16);
        out[i * 3 + 1] = static_cast<unsigned char>(pixel >> 8);
        out[i * 3 + 2] = static_cast<unsigned char>(pixel);
    }

    hasFrame = true;
    dirty = true;
    Refresh(false);
}

void GamePanel::onPaint(wxPaintEvent &)
{
    wxAutoBufferedPaintDC dc(this);
    dc.SetBackground(*wxBLACK_BRUSH);
    dc.Clear();

    const wxSize size = GetClientSize();

    if (!hasFrame)
        return;

    if (size.x < 1 || size.y < 1)
        return;

    const double scale = std::min(size.x / 256.0, size.y / 240.0);
    const int w = std::max(1, static_cast<int>(256 * scale));
    const int h = std::max(1, static_cast<int>(240 * scale));
    if (dirty || w != scaledFactor || h != scaledHeight)
    {
        scaled = wxBitmap(image.Scale(w, h, wxIMAGE_QUALITY_NEAREST));
        scaledFactor = w;
        scaledHeight = h;
        dirty = false;
    }

    dc.DrawBitmap(scaled, (size.x - w) / 2, (size.y - h) / 2);
}

void GamePanel::onKeyDown(wxKeyEvent &event)
{
    emulator.controller1.keyEvent(event.GetKeyCode(), true);
}

void GamePanel::onKeyUp(wxKeyEvent &event)
{
    emulator.controller1.keyEvent(event.GetKeyCode(), false);
}

void GamePanel::onKillFocus(wxFocusEvent &event)
{
    emulator.controller1.releaseAll();
    event.Skip();
}

void GamePanel::onSize(wxSizeEvent &event)
{
    Refresh(false);
    event.Skip();
}

void GamePanel::onMouseDown(wxMouseEvent &event)
{
    SetFocus();
    event.Skip();
}
