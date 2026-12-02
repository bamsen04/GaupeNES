#pragma once
#include "envelope.h"
#include <stdint.h>

class PulseChannel
{
public:
    PulseChannel(bool isPulse1);
    void writeControl(uint8_t value);
    void writeSweep(uint8_t value);
    void writeTimerLow(uint8_t value);
    void writeTimerHigh(uint8_t value);
    void setEnabled(bool newState);
    void clockTimer();
    void clockEnvelope();
    void clockLength();
    void clockSweep();
    int output();

    void reset() { *this = PulseChannel(pulse1); }

    bool enabled = false;
    int lengthCounter = 0;
    int timerPeriod = 0;

private:
    int sweepTarget();
    bool sweepMuting();

    bool pulse1;

    int timerCounter = 0;
    int step = 0;
    int duty = 0;
    bool lengthHalt = false;
    Envelope envelope;

    bool sweepEnabled = false;
    bool sweepNegate = false;
    bool sweepReload = false;
    int sweepPeriod = 0;
    int sweepShift = 0;
    int sweepDivider = 0;
};