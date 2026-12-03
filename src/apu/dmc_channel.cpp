#include "dmc_channel.h"
#include "bus.h"
#include "emulator.h"

int rateTable[] =
    {
        428, 380, 340, 320, 286, 254, 226, 214, 190, 160, 142, 128, 106, 84, 72, 54};

DmcChannel::DmcChannel(Bus *_bus, Emulator *emu) : bus(_bus), emulator(emu)
{
}

void DmcChannel::writeFlags(uint8_t value)
{
    irqEnabled = (value & 0x80) != 0;
    loop = (value & 0x40) != 0;
    rate = rateTable[value & 0xF];
    if (!irqEnabled)
        irqFlag = false;
}

void DmcChannel::writeLoad(uint8_t value)
{
    outputLevel = value & 0x7F;
}

void DmcChannel::writeAddress(uint8_t value)
{
    sampleAddress = 0xC000 + value * 64;
}

void DmcChannel::writeLength(uint8_t value)
{
    sampleLength = value * 16 + 1;
}

void DmcChannel::setEnabled(bool newEnabled)
{
    irqFlag = false;
    if (!newEnabled)
    {
        bytesRemaning = 0;
    }
    else if (bytesRemaning == 0)
    {
        restart();
        fillBuffer();
    }
}

void DmcChannel::dmaRead()
{
    dmaRequested = false;
    sampleBuffer = bus->read(currentAddress);
    bufferEmpty = false;

    currentAddress = currentAddress == 0xFFFF ? 0x8000 : currentAddress + 1;
    bytesRemaning--;
    if (bytesRemaning == 0)
    {
        if (loop)
            restart();
        else if (irqEnabled)
            irqFlag = true;
    }
}

void DmcChannel::clockTimer()
{
    if (timerCounter == 0) {
        timerCounter = rate - 1;
        clockOutputUnit();
    } else {
        timerCounter--;
    }
}

void DmcChannel::restart()
{
    currentAddress = sampleAddress;
    bytesRemaning = sampleLength;
}

void DmcChannel::fillBuffer()
{
    if (!bufferEmpty || bytesRemaning == 0)
        return;

    emulator->cpu.stallCycles += 4;
    sampleBuffer = bus->read(currentAddress);
    bufferEmpty = false;

    currentAddress = currentAddress == 0xFFFF ? 0x8000 : currentAddress + 1;
    bytesRemaning--;
    if (bytesRemaning == 0)
    {
        if (loop)
            restart();
        else if (irqEnabled)
            irqFlag = true;
    }
}

void DmcChannel::clockOutputUnit()
{
    if (!silence) {
        if ((shiftRegister & 1) != 0) {
            if (outputLevel <= 125) {
                outputLevel += 2;
            }
        } else {
            if (outputLevel >= 2)
                outputLevel -= 2;
        }
    }

    shiftRegister >>= 1;
    bitsRemaning--;

    if (bitsRemaning == 0) {
        bitsRemaning = 8;
        if (bufferEmpty) {
            silence = true;
        } else {
            silence = false;
            shiftRegister = sampleBuffer;
            bufferEmpty = true;
            fillBuffer();
        }
    }
}
