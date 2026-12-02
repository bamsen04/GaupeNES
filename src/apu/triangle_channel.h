#pragma once
#include <stdint.h>

class TriangleChannel {
public: 
    bool enabled = false;
    int lengthCounter = 0;

    void reset() { *this = TriangleChannel(); }
    void writeControl(uint8_t value);
    void writeTimerLow(uint8_t value);
    void writeTimerHigh(uint8_t value);
    void setEnabled(bool newState);
    void clockTimer();
    void clockLinear();
    void clockLength();
    int output();
private:
    bool controlFlag = false;
    int linearReloadValue = 0;
    bool linearReload = false;
    int linearCounter = 0;
    int timerPeriod = 0;
    int timerCounter = 0;
    int step = 0;
};