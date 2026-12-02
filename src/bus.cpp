#include "bus.h"
#include "cpu.h"
#include "emulator.h"
#include "util.h"
#include "ppu.h"

void Bus::write(uint16_t address, uint8_t value)
{
    lastBusValue = value;

    if (address == 0x4014)
    {
        ppu->writeOamData(value);
        cpu->stallCycles += 513;
    }
    else if ((address >= 0x4000 && address <= 0x4013) || address == 0x4015 || address == 0x4017)
        ;
    else if (address < 0x2000)
        cpu->write(address, value);
    else if (address < 0x4000)
        ppu->write(address, value);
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
    else if (address < 0x4000)
    {
        value = ppu->read(address);
        deviceAnswered = true;
    }
    else if (address == 0x4016 || address == 0x4017)
    {
        value = 0; // controllers not implemented yet
        deviceAnswered = true;
    }
    else if (address >= 0x8000)
    {
        value = emulator->rom[address & 0x7FFF];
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
