#pragma once
#include <stdint.h>

class Controller
{
private:
    int up;
    int right;
    int down;
    int left;
    int a;
    int b;
    int start;
    int select;

    const uint8_t* keys = nullptr;
    uint8_t shiftRegister = 0;
    uint8_t read();

public:
    Controller(int u, int r, int d, int l, int buttonA, int buttonB, int start, int select);
    void write();
    uint8_t strobe();
};