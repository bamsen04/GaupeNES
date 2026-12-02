#pragma once
#include <stdint.h>

class Cpu;
class Emulator;

class Bus
{
public:
    void write(uint16_t address, uint8_t value);
    uint8_t read(uint16_t address);

    uint8_t fetch();
    uint16_t fetch16();
    
    Cpu* cpu;
    Emulator* emulator;
private:

    uint8_t lastBusValue;
};