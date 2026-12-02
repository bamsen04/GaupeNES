#include "triangle_channel.h"
#include "length_table.h"

const uint8_t sequence[] =
{
    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
};

void TriangleChannel::writeControl(uint8_t value)
{
    controlFlag = (value & 0x80) != 0;
    linearReloadValue = value & 0x7F;
}

void TriangleChannel::writeTimerLow(uint8_t value)
{
    timerPeriod = (timerPeriod & 0x700) | value;
}

void TriangleChannel::writeTimerHigh(uint8_t value)
{
    timerPeriod = (timerPeriod & 0xFF) | ((value & 7) << 8);
    linearReload = true;
    if (enabled)
        lengthCounter = lengthTable[value >> 3];
}

void TriangleChannel::setEnabled(bool newState)
{
    enabled = newState;
    if (!enabled)
        lengthCounter = 0;
}

void TriangleChannel::clockTimer()
{
    if (timerCounter == 0) {
        timerCounter = timerPeriod;
        if (lengthCounter > 0 && linearCounter > 0)
            step = (step + 1) & 31;
    } else timerCounter--;
}

void TriangleChannel::clockLinear()
{
    if (linearReload)
        linearCounter = linearReloadValue;
    else if (linearCounter > 0)
        linearCounter--;
    
    if (!controlFlag)
        linearReload = false;
}

void TriangleChannel::clockLength()
{
    if (!controlFlag && lengthCounter > 0)
        lengthCounter--;
}

int TriangleChannel::output()
{
    return sequence[step];
}
