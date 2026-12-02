#pragma once
#include "cpu_enum.h"
#include <stdint.h>

class Bus;
class Emulator;

class Cpu {
public:
    uint16_t programCounter = 0;

    void reset();
    void emulate();

    void write(uint16_t address, uint8_t value);
    uint8_t read(uint16_t address);

    Bus* bus;
    Emulator* emulator;

    bool halted = false;
    
    int cycles = 0;
    int stallCycles = 0;
    int extraCycles = 0;
private:
    uint8_t a = 0, x = 0, y = 0, sp = 0;
    uint16_t outFetchAddress = 0;

    uint8_t cpuFlags = 0x24;
    uint8_t ram[0x800] = {};

    bool getCpuFlag(CpuFlag flag);
    void setCpuFlag(CpuFlag flag, bool state);
    void updateFlagsRegister(uint8_t value);

    void pushStack(uint8_t value);
    uint8_t pullStack();

    uint16_t resolveZp();
    uint16_t resolveZpX();
    uint16_t resolveZpY();
    uint16_t resolveAbs();
    uint16_t resolveAbsX(Access access);
    uint16_t resolveAbsY(Access access);

    uint16_t resolveIndirectX();
    uint16_t resolveIndirectY(Access access);
    uint16_t resolveIndexedAddress(uint16_t baseAddress, uint8_t index, Access access);

    uint8_t fetchZp();
    uint8_t fetchZpX();
    uint8_t fetchZpY();
    uint8_t fetchAbs();
    uint8_t fetchAbsX(Access access);
    uint8_t fetchAbsY(Access access);
    uint8_t fetchIndirectX(bool isStore);
    uint8_t fetchIndirectY(Access access);

    void rmwWrite(uint16_t address, uint8_t original, uint8_t result);

    // operations
    uint8_t opAsl(uint8_t input);
    uint8_t opLsr(uint8_t input);
    uint8_t opRol(uint8_t input);
    uint8_t opRor(uint8_t input);
    uint8_t opInc(uint8_t input);
    uint8_t opDec(uint8_t input);
    void opOra(uint8_t input);
    void opAnd(uint8_t input);
    void opXor(uint8_t input);
    void opAdc(uint8_t input);
    void opSbc(uint8_t input);
    void opBit(uint8_t input);
    void opCmp(uint8_t input, uint8_t reg);
};