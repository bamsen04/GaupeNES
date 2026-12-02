#include "controller.h"
#include <SDL2/SDL.h>

Controller::Controller(int u, int r, int d, int l, int buttonA, int buttonB, int start, int select)
    : up(u), right(r), down(d), left(l), a(buttonA), b(buttonB), start(start), select(select)
{
    keys = SDL_GetKeyboardState(NULL);
}

void Controller::write()
{
    shiftRegister = read();
}

uint8_t Controller::strobe()
{
    uint8_t bit = shiftRegister & 1;
    shiftRegister = (shiftRegister >> 1) | 0x80;
    return bit;
}

uint8_t Controller::read()
{
    uint8_t controller = 0;

    if (keys[a])
        controller |= 0b1;
    if (keys[b])
        controller |= 0b10;
    if (keys[select])
        controller |= 0b100;
    if (keys[start])
        controller |= 0b1000;
    if (keys[up])
        controller |= 0b10000;
    if (keys[down])
        controller |= 0b100000;
    if (keys[left])
        controller |= 0b1000000;
    if (keys[right])
        controller |= 0b10000000;

    return controller;
}