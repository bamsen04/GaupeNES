#pragma once

struct Envelope
{
    bool start = false;
    bool loop = false;
    bool constantVolume = false;
    int period = 0;
    int divider = 0;
    int decay = 0;

    void clock();
    int getOutput();
};