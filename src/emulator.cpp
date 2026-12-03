#include "emulator.h"
#include <string>
#include <fstream>
#include <cstring>
#include <iostream>
#include <chrono>

#define FRAME_MS 16.6666667

Emulator::Emulator() : apu(this)
{
}

bool Emulator::loadRom(const std::filesystem::path &path, std::string &error)
{
    stop();

    std::error_code ec;
    if (!std::filesystem::exists(path, ec))
    {
        error = "File not found";
        return false;
    }

    const auto fileSize = std::filesystem::file_size(path, ec);
    if (ec || fileSize < 0x10)
    {
        error = "Not a valid NES rom";
        return false;
    }

    std::vector<uint8_t> contents(fileSize);
    std::ifstream romFile(path, std::ios::binary);
    if (!romFile || !romFile.read(reinterpret_cast<char *>(contents.data()), static_cast<std::streamsize>(fileSize)))
    {
        error = "Failed to read file";
        return false;
    }

    if (std::memcmp(contents.data(), "NES\x1A", 4) != 0)
    {
        error = "Not an iNES rom";
        return false;
    }

    const size_t prgSize = contents[4] * 0x4000u;
    const size_t chrSize = contents[5] * 0x2000u;
    if (prgSize == 0 || 0x10 + prgSize + chrSize > contents.size())
    {
        error = "Invalid or truncated rom";
        return false;
    }

    const int mapper = (contents[6] >> 4) | (contents[7] & 0xF0);
    if (mapper != 0)
    {
        error = "Unsupported mapper " + std::to_string(mapper) + " (only mapper 0 is supported)";
        return false;
    }

    cpu = Cpu();
    bus = Bus();
    ppu = Ppu();
    apu.reset();
    cpu.bus = &bus;
    cpu.emulator = this;
    bus.cpu = &cpu;
    bus.emulator = this;
    bus.ppu = &ppu;
    ppu.bus = &bus;
    ppu.emulator = this;

    std::memcpy(header, contents.data(), 0x10);
    for (size_t i = 0; i < 0x8000; i++)
        rom[i] = contents[0x10 + (i % prgSize)];
    if (chrSize > 0)
        ppu.loadChr(contents.data() + 0x10 + prgSize, chrSize);

    nmiLast = false;
    nmiPenultimate = false;
    cyclesTicked = 0;
    nextFrameAt = 0;
    {
        std::lock_guard<std::mutex> lock(frameMutex);
        frameReady = false;
    }

    reset();
    start();
    return true;
}

void Emulator::reset()
{
    frameTimer.Restart();
    nextFrameAt = 0;
    cpu.reset();
}

void Emulator::run()
{
    while (!cpu.halted && !stopRequested.load(std::memory_order_relaxed))
    {
        cpu.emulate();

        while (cyclesTicked < cpu.cycles + cpu.stallCycles)
            tickIdleCycle();

        cyclesTicked = 0;
        cpu.cycles = 0;
        cpu.stallCycles = 0;
    }
}

void Emulator::start()
{
    if (thread.joinable())
        return;
    stopRequested = false;
    thread = std::thread(&Emulator::run, this);
}

void Emulator::stop()
{
    stopRequested = true;
    if (thread.joinable())
        thread.join();
}

void Emulator::limitFrameRate()
{
    nextFrameAt += FRAME_MS;
    double now = frameTimer.ElapsedMilliseconds();

    if (now - nextFrameAt > 100)
    {
        nextFrameAt = now;
        return;
    }

    double remaining = nextFrameAt - now;
    if (remaining > 2)
        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(remaining) - 2));

    while (frameTimer.ElapsedMilliseconds() < nextFrameAt)
        std::this_thread::sleep_for(std::chrono::microseconds(200));
}

void Emulator::presentFrame(const uint32_t *pixels)
{
    {
        std::lock_guard<std::mutex> lock(frameMutex);
        std::memcpy(frontBuffer.data(), pixels, 256 * 240 * sizeof(uint32_t));
        frameReady = true;
    }
    limitFrameRate();
}

bool Emulator::getFrame(uint32_t *out)
{
    std::lock_guard<std::mutex> lock(frameMutex);
    if (!frameReady)
        return false;
    std::memcpy(out, frontBuffer.data(), 256 * 240 * sizeof(uint32_t));
    frameReady = false;
    return true;
}

void Emulator::runDots(int dots)
{
    for (int i = 0; i < dots; i++)
        ppu.emulate();
}

void Emulator::tickIdleCycle()
{
    if (apu.getDmcDmaRequested()) {
        bus.runDmcDma(cpu.programCounter);
    }

    cyclesTicked++;
    apu.emulate();
    runDots(3);
    sampleNmi();
}

void Emulator::sampleNmi()
{
    nmiPenultimate = nmiLast;
    nmiLast = ppu.getNmiPending();
}

bool Emulator::pollNmi()
{
    if (!nmiPenultimate)
        return false;

    ppu.clearNmi();
    nmiLast = false;
    nmiPenultimate = false;
    return true;
}
