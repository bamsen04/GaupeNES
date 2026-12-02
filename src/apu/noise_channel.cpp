#include "noise_channel.h"
#include "length_table.h"

const int periodTable[] =
{
    4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068
};

NoiseChannel::NoiseChannel() : envelope()
{
}

void NoiseChannel::writeControl(uint8_t value)
{
    lengthHalt = (value & 0x20) != 0;
    envelope.loop = lengthHalt;
    envelope.constantVolume = (value & 0x10) != 0;
    envelope.period = value & 0x0F;
}

void NoiseChannel::writePeriod(uint8_t value)
{
    shortMode = (value & 0x80) != 0;
    timerPeriod = periodTable[value & 0xF];
}

void NoiseChannel::writeLength(uint8_t value)
{
    envelope.start = true;
    if (enabled)
        lengthCounter = lengthTable[value >> 3];
}

void NoiseChannel::setEnabled(bool newEnabled)
{
    enabled = newEnabled;
    if (!enabled)
        lengthCounter = 0;
}

void NoiseChannel::clockTimer()
{
    if (timerCounter == 0) {
        timerCounter = timerPeriod - 1;
        int tapBit = shortMode ? 6 : 1;
        int feedback = (shiftRegister & 1) ^ ((shiftRegister >> tapBit) & 1);
        shiftRegister = (shiftRegister >> 1) | (feedback << 14);
    } else {
        timerCounter--;
    }
}

void NoiseChannel::clockEnvelope()
{
    envelope.clock();
}

void NoiseChannel::clockLength()
{
    if (!lengthHalt && lengthCounter > 0)
        lengthCounter--;
}

int NoiseChannel::output()
{
    if (!enabled || lengthCounter == 0) return 0;
    if ((shiftRegister & 1) != 0) return 0;
    return envelope.getOutput();
}
