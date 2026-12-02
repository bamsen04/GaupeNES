#pragma once
#include "cpu.h"
#include "bus.h"

class Emulator {
public: 
    void prepare();
    void reset();
    void run();

    uint8_t rom[0x8000] = {};
private:
    Cpu cpu;
    Bus bus;

    uint8_t header[0x10] = {};
};