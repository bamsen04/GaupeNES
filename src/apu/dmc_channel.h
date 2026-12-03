#pragma once
#include <stdint.h>

class Bus;
class Emulator;

class DmcChannel
{
public:
    DmcChannel(Bus* _bus, Emulator* emu);
    void reset() { *this = DmcChannel(bus, emulator); }

    bool irqFlag = false;
    int outputLevel = 0;
    int bytesRemaning = 0;
    bool dmaRequested = false;
    bool isRefillDma = false;
    int dmaTimer = 0;

    void writeFlags(uint8_t value);
    void writeLoad(uint8_t value);
    void writeAddress(uint8_t value);
    void writeLength(uint8_t value);
    void setEnabled(bool newEnabled);
    void dmaRead();
    void clockTimer();
    void tick();

private:
    void restart();
    void fillBuffer();
    void clockOutputUnit();

    bool irqEnabled = false;
    bool loop = false;
    int rate = 428;
    int timerCounter = 0;
    int sampleAddress = 0xC000;
    int sampleLength = 1;
    int currentAddress = 0;
    uint8_t sampleBuffer = 0;
    bool bufferEmpty = true;
    int shiftRegister = 0;
    int bitsRemaning = 8;
    bool silence = true;

    Bus* bus;
    Emulator* emulator;
};
