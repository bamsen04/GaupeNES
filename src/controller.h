#pragma once
#include <atomic>
#include <stdint.h>

class Controller
{
public:
    enum Button
    {
        A,
        B,
        Select,
        Start,
        Up,
        Down,
        Left,
        Right,
        ButtonCount
    };

    void setKey(Button button, int keyCode) { keys[button] = keyCode; }

    void keyEvent(int keyCode, bool down);
    void releaseAll() { pressed.store(0); }

    void write();
    uint8_t strobe();

private:
    int keys[ButtonCount] = {-1, -1, -1, -1, -1, -1, -1, -1};
    std::atomic<uint8_t> pressed{0};
    uint8_t shiftRegister = 0;
};
