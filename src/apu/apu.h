#pragma once
#include "triangle_channel.h"
#include "pulse_channel.h"
#include "noise_channel.h"
#include "dmc_channel.h"
#include "filter.h"
#include "ui/audio.h"

class Emulator;

class Apu
{
public:
    Apu(Emulator* emulator);
    void write(uint16_t address, uint8_t value);
    uint8_t readStatus();
    void emulate();
    void reset();

    bool getDmcDmaRequested() { return dmc.dmaRequested; }
    bool getDmcDmaRefill() { return dmc.isRefillDma; }
    void dmcDmaRead() { dmc.dmaRead(); }
    bool getIrqPending() { return frameIrq || dmc.irqFlag; }
    
    bool oddCycle = false;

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
    DmcChannel dmc;
    Audio audio;

    int frameCycle = 0;
    bool fiveStepMode = false;
    bool frameIrqInhibit = false;
    bool frameIrq = false;
    double cycleCounter = 0;
    double sampleSum = 0;
    int sampleCount = 0;
    int frameCycleCounter = 0;
    bool clearFrameIrqPending = false;
};