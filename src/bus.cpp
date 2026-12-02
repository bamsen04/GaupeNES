#include "bus.h"
#include "cpu.h"
#include "emulator.h"
#include "util.h"

void Bus::write(uint16_t address, uint8_t value)
{
    if (address < 0x2000)
    {
        cpu->write(address, value);
    }

    lastBusValue = value;
}

uint8_t Bus::read(uint16_t address)
{
    uint8_t value = 0;
    bool deviceAnswered = false;

    if (address < 0x2000)
    {
        value = cpu->read(address);
        deviceAnswered = true;
    }
    else if (address >= 0x8000)
    {
        value = emulator->rom[address - 0x8000];
        deviceAnswered = true;
    }

    if (!deviceAnswered)
    {
        // open bus
        value = lastBusValue;
    }

    lastBusValue = value;
    return value;
}

uint8_t Bus::fetch()
{
    uint8_t value = read(cpu->programCounter);
    cpu->programCounter++;
    return value;
}

uint16_t Bus::fetch16()
{
    uint8_t low = fetch();
    uint8_t high = fetch();
    return toUint16L(low, high);
}
