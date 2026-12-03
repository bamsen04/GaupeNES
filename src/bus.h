#pragma once
#include <stdint.h>

class Cpu;
class Emulator;
class Ppu;

class Bus
{
public:
    void write(uint16_t address, uint8_t value);
    void cpuWrite(uint16_t address, uint8_t value);
    uint8_t read(uint16_t address);
    uint8_t cpuRead(uint16_t address);

    uint8_t fetch();
    uint16_t fetch16();
    
    Cpu* cpu = nullptr;
    Emulator* emulator = nullptr;
    Ppu* ppu = nullptr;
private:
    void runDmcDma(uint16_t address);
    void stallCycleRead(uint16_t address);

    uint8_t lastBusValue = 0;
};