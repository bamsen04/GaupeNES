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
    else if (address == 0x4016)
        emulator->controller1.write();
    else if ((address >= 0x4000 && address <= 0x4013) || address == 0x4015 || address == 0x4017)
        emulator->apu.write(address, value);
    else if (address < 0x2000)
        cpu->write(address, value);
    else if (address < 0x4000)
        ppu->write(address, value);
}

void Bus::cpuWrite(uint16_t address, uint8_t value)
{
    emulator->cyclesTicked++;
    emulator->cpuCycleCount++;
    emulator->apu.emulate();
    emulator->runDots(2);
    write(address, value);
    emulator->runDots(1);
    emulator->sampleNmi();
}

uint8_t Bus::read(uint16_t address)
{
    uint8_t value = 0;

    if (address < 0x2000)
    {
        value = cpu->read(address);
    }
    else if (address < 0x4000)
    {
        value = ppu->read(address);
    }
    else if (address == 0x4015)
    {
        return (lastBusValue & 0xe0) | emulator->apu.readStatus();
    }
    else if (address == 0x4016)
    {
        value = (lastBusValue & 0xe0) | emulator->controller1.strobe();
    }
    else if (address == 0x4017)
    {
        value = lastBusValue & 0xe0;
    }
    else if (address >= 0x8000)
    {
        value = emulator->rom[address & 0x7FFF];
    }
    else
    {
        value = lastBusValue;
    }

    lastBusValue = value;
    return value;
}

uint8_t Bus::cpuRead(uint16_t address)
{
    if (emulator->apu.getDmcDmaRequested()) {
        runDmcDma(address);
    }

    emulator->cyclesTicked++;
    emulator->cpuCycleCount++;
    emulator->apu.emulate();
    emulator->runDots(1);
    uint8_t value = read(address);
    emulator->runDots(2);
    emulator->sampleNmi();
    return value;
}

uint8_t Bus::fetch()
{
    uint8_t value = cpuRead(cpu->programCounter);
    cpu->programCounter++;
    return value;
}

uint16_t Bus::fetch16()
{
    uint8_t low = fetch();
    uint8_t high = fetch();
    return toUint16L(low, high);
}

void Bus::runDmcDma(uint16_t address)
{
    stallCycleRead(address);
    stallCycleRead(address);
    if ((emulator->cpuCycleCount & 1) != 1)
        stallCycleRead(address);

    emulator->cyclesTicked++;
    emulator->cpuCycleCount++;
    cpu->stallCycles++;
    emulator->apu.emulate();
    emulator->runDots(1);
    emulator->apu.dmcDmaRead();
    emulator->runDots(2);
    emulator->sampleNmi();
}

void Bus::stallCycleRead(uint16_t address)
{
    emulator->cyclesTicked++;
    emulator->cpuCycleCount++;
    cpu->stallCycles++;
    emulator->apu.emulate();
    emulator->runDots(1);
    read(address);
    emulator->runDots(2);
    emulator->sampleNmi();
}
