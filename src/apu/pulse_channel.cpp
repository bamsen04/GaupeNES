#include "pulse_channel.h"
#include "length_table.h"

PulseChannel::PulseChannel(bool isPulse1) : envelope()
{
    pulse1 = isPulse1;
}

void PulseChannel::writeControl(uint8_t value)
{
    duty = value >> 6;
    lengthHalt = (value & 0x20) != 0;
    envelope.loop = lengthHalt;
    envelope.constantVolume = (value & 0x10) != 0;
    envelope.period = value & 0x0F;
}

void PulseChannel::writeSweep(uint8_t value)
{
    sweepEnabled = (value & 0x80) != 0;
    sweepPeriod = (value >> 4) & 7;
    sweepNegate = (value & 0x08) != 0;
    sweepShift = value & 7;
    sweepReload = true;
}

void PulseChannel::writeTimerLow(uint8_t value)
{
    timerPeriod = (timerPeriod & 0x700) | value;
}

void PulseChannel::writeTimerHigh(uint8_t value)
{
    timerPeriod = (timerPeriod & 0xFF) | ((value & 7) << 8);
    step = 0;
    envelope.start = true;
    if (enabled)
        lengthCounter = lengthTable[value >> 3];
}

void PulseChannel::setEnabled(bool newState)
{
    enabled = newState;
    if (!enabled)
        lengthCounter = 0;
}

void PulseChannel::clockTimer()
{
    if (timerCounter == 0)
    {
        timerCounter = timerPeriod;
        step = (step + 1) & 7;
    }
    else
    {
        timerCounter--;
    }
}

void PulseChannel::clockEnvelope()
{
    envelope.clock();
}

void PulseChannel::clockLength()
{
    if (!lengthHalt && lengthCounter > 0)
        lengthCounter--;
}

void PulseChannel::clockSweep()
{
    if (sweepDivider == 0 && sweepEnabled && sweepShift > 0 && !sweepMuting())
        timerPeriod = sweepTarget();

    if (sweepDivider == 0 || sweepReload)
    {
        sweepDivider = sweepPeriod;
        sweepReload = false;
    }
    else
        sweepDivider--;
}

int PulseChannel::output()
{
    if (!enabled || lengthCounter == 0)
        return 0;
    if (sweepMuting())
        return 0;
    if (dutyTable[duty * 8 + step] == 0)
        return 0;
    return envelope.getOutput();
}

int PulseChannel::sweepTarget()
{
    int change = timerPeriod >> sweepShift;
    if (sweepNegate)
        return timerPeriod - change - (pulse1 ? 1 : 0);
    return timerPeriod + change;
}

bool PulseChannel::sweepMuting()
{
    return timerPeriod < 8 || sweepTarget() > 0x7FF;
}
