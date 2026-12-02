#pragma once
#include "triangle_channel.h"
#include "pulse_channel.h"
#include "noise_channel.h"
#include "filter.h"
#include "ui/audio.h"

class Apu
{
public:
    Apu();
    void write(uint16_t address, uint8_t value);
    uint8_t readStatus();
    void emulate();
    void reset();

private:
    Filter highpass1;
    Filter highpass2;
    Filter lowpass;

    double mix();
    void clockFrameCounter();
    void clockQuaterFramer();
    void clockHalfFrame();

    void buildTables();

    double tndTable[203] = {};
    double pulseTable[31] = {};

    TriangleChannel triangle;
    PulseChannel pulse1;
    PulseChannel pulse2;
    NoiseChannel noise;
    Audio audio;

    int frameCycle = 0;
    bool fiveStepMode = false;
    bool frameIrqInhibit = false;
    bool frameIrq = false;
    bool oddCycle = false;
    double cycleCounter = 0;
    double sampleSum = 0;
    int sampleCount = 0;
};