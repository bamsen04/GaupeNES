#pragma once
#include "envelope.h"
#include <stdint.h>

class NoiseChannel
{
public:
    NoiseChannel();

    bool enabled = false;
    int lengthCounter = 0;
    
    void writeControl(uint8_t value);
    void writePeriod(uint8_t value);
    void writeLength(uint8_t value);
    void setEnabled(bool newEnabled);
    void clockTimer();
    void clockEnvelope();
    void clockLength();
    int output();
    void reset() { *this = NoiseChannel(); }

private:
    bool lengthHalt = false;
    Envelope envelope;
    bool shortMode = false;
    int timerPeriod = 4;
    int timerCounter = 0;
    int shiftRegister = 1;
};