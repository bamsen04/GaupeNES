#include "apu.h"
#include "emulator.h"

const double CPU_HZ = 1789773.0;
const double SAMPLE_RATE = 48000.0;
const double CYCLES_PER_SAMPLE = CPU_HZ / SAMPLE_RATE;

Apu::Apu(Emulator* emulator)
    : highpass1(true, 90.0, SAMPLE_RATE),
      highpass2(true, 440.0, SAMPLE_RATE),
      lowpass(false, 14000.0, SAMPLE_RATE),
      pulse1(true), pulse2(false), noise(), dmc(&emulator->bus, emulator)
{
    buildTables();
    audio.start(static_cast<int>(SAMPLE_RATE));
}

void Apu::reset()
{
    triangle.reset();
    pulse1.reset();
    pulse2.reset();
    noise.reset();
    dmc.reset();
    frameCycle = 0;
    fiveStepMode = false;
    frameIrqInhibit = false;
    frameIrq = false;
    oddCycle = false;
    cycleCounter = 0;
    sampleSum = 0;
    sampleCount = 0;
}

void Apu::write(uint16_t address, uint8_t value)
{
    switch (address)
    {
    case 0x4000: pulse1.writeControl(value); break;
    case 0x4001: pulse1.writeSweep(value); break;
    case 0x4002: pulse1.writeTimerLow(value); break;
    case 0x4003: pulse1.writeTimerHigh(value); break;

    case 0x4004: pulse2.writeControl(value); break;
    case 0x4005: pulse2.writeSweep(value); break;
    case 0x4006: pulse2.writeTimerLow(value); break;
    case 0x4007: pulse2.writeTimerHigh(value); break;

    case 0x400C: noise.writeControl(value); break;
    case 0x400E: noise.writePeriod(value); break;
    case 0x400F: noise.writeLength(value); break;

    case 0x4008: triangle.writeControl(value); break;
    case 0x400A: triangle.writeTimerLow(value); break;
    case 0x400B: triangle.writeTimerHigh(value); break;

    case 0x4010: dmc.writeFlags(value); break;
    case 0x4011: dmc.writeLoad(value); break;
    case 0x4012: dmc.writeAddress(value); break;
    case 0x4013: dmc.writeLength(value); break;

    case 0x4015:
        pulse1.setEnabled((value & 0x1) != 0);
        pulse2.setEnabled((value & 0x2) != 0);
        triangle.setEnabled((value & 0x4) != 0);
        noise.setEnabled((value & 0x08) != 0);
        dmc.setEnabled((value & 0x10) != 0);
        break;

    case 0x4017:
        fiveStepMode = (value & 0x80) != 0;
        frameIrqInhibit = (value & 0x40) != 0;
        if (frameIrqInhibit)
            frameIrq = false;
        frameCycleCounter = oddCycle ? 3 : 2;
        if (fiveStepMode)
        {
            clockQuaterFramer();
            clockHalfFrame();
        }
        break;
    default:
        break;
    }
}

uint8_t Apu::readStatus()
{
    uint8_t status = 0;
    if (pulse1.lengthCounter > 0) status |= 0x01;
    if (pulse2.lengthCounter > 0) status |= 0x02;
    if (triangle.lengthCounter > 0) status |= 0x04;
    if (noise.lengthCounter > 0) status |= 0x08;
    if (dmc.bytesRemaning > 0) status |= 0x10;
    if (frameIrq) status |= 0x40;
    if (dmc.irqFlag) status |= 0x80;

    clearFrameIrqPending = true;
    return status;
}

void Apu::emulate()
{
    dmc.tick();

    if (clearFrameIrqPending && oddCycle) {
        clearFrameIrqPending = false;
        frameIrq = false;
    }

    clockFrameCounter();

    triangle.clockTimer();
    noise.clockTimer();
    dmc.clockTimer();

    if (oddCycle) {
        pulse1.clockTimer();
        pulse2.clockTimer();
    }
    oddCycle = !oddCycle;

    sampleSum += mix();
    sampleCount++;
    cycleCounter++;
    if (cycleCounter >= CYCLES_PER_SAMPLE)
    {
        cycleCounter -= CYCLES_PER_SAMPLE;

        double sample = sampleSum / sampleCount;
        sampleSum = 0;
        sampleCount = 0;

        sample = highpass1.process(sample);
        sample = highpass2.process(sample);
        sample = lowpass.process(sample);

        audio.push(static_cast<float>(sample));
    }
}

double Apu::mix()
{
    int pulses = pulse1.output() + pulse2.output();
    int tnd = 3 * triangle.output() + 2 * noise.output() + dmc.outputLevel;
    return pulseTable[pulses] + tndTable[tnd];
}

void Apu::clockFrameCounter()
{
    if (frameCycleCounter > 0) {
        frameCycleCounter--;
        if (frameCycleCounter == 0) frameCycle = 0;
    }

    frameCycle++;
    switch (frameCycle)
    {
        case 7457:
            clockQuaterFramer();
            break;
        case 14913:
            clockQuaterFramer();
            clockHalfFrame();
            break;
        case 22371:
            clockQuaterFramer();
            break;
        case 29829:
            if (!fiveStepMode) {
                clockQuaterFramer();
                clockHalfFrame();
                if (!frameIrqInhibit)
                    frameIrq = true;
            }
            break;
        case 29828:
        case 29830:
            if (!fiveStepMode) {
                if (!frameIrqInhibit)
                    frameIrq = true;
                frameCycle = frameCycle == 29830 ? 0 : frameCycle;
            }
            break;
        case 37281:
            clockQuaterFramer();
            clockHalfFrame();
            break;
        case 37282:
            frameCycle = 0;
            break;
    }
}

void Apu::clockQuaterFramer()
{
    pulse1.clockEnvelope();
    pulse2.clockEnvelope();
    noise.clockEnvelope();
    triangle.clockLinear();
}

void Apu::clockHalfFrame()
{
    pulse1.clockLength();
    pulse1.clockSweep();
    pulse2.clockLength();
    pulse2.clockSweep();
    triangle.clockLength();
    noise.clockLength();
}

void Apu::buildTables()
{
    for (int i = 1; i < 203; i++)
        tndTable[i] = 163.67 / (24329.0 / i + 100);

    for (int i = 1; i < 31; i++)
        pulseTable[i] = 95.52 / (8128.0 / i + 100);
}
