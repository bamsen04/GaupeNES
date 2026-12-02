#include "controller.h"

void Controller::keyEvent(int keyCode, bool down)
{
    for (int i = 0; i < ButtonCount; i++)
    {
        if (keys[i] != keyCode)
            continue;
        const uint8_t bit = static_cast<uint8_t>(1u << i);
        if (down)
            pressed.fetch_or(bit);
        else
            pressed.fetch_and(static_cast<uint8_t>(~bit));
    }
}

void Controller::write()
{
    shiftRegister = pressed.load();
}

uint8_t Controller::strobe()
{
    uint8_t bit = shiftRegister & 1;
    shiftRegister = (shiftRegister >> 1) | 0x80;
    return bit;
}
