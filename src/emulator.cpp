#include "emulator.h"
#include <string>
#include <fstream>
#include <filesystem>
#include <cstring>
#include <iostream>
#include <chrono>
#include <SDL2/SDL.h>

#define FRAME_MS 16.6666667

void Emulator::prepare()
{
    std::cout << "GaupeNES Preparing\n";

    cpu.bus = &bus;
    cpu.emulator = this;
    bus.cpu = &cpu;
    bus.emulator = this;
    bus.ppu = &ppu;
    ppu.bus = &bus;
    ppu.emulator = this;

    const std::filesystem::path romPath = "C:\\Users\\johan\\Documents\\_NES\\Super Mario Bros. (World).nes";
    if (!std::filesystem::exists(romPath))
    {
        std::cout << "Rom not found: " << std::filesystem::absolute(romPath) << "\n";
        cpu.halted = true;
        return;
    }

    const auto fileSize = std::filesystem::file_size(romPath);
    std::vector<uint8_t> contentsBuffer(fileSize);

    std::ifstream romFile(romPath, std::ios::binary);
    if (!romFile)
    {
        std::cerr << "Failed to open rom\n";
    }

    romFile.read(reinterpret_cast<char *>(contentsBuffer.data()), static_cast<std::streamsize>(fileSize));

    std::memcpy(header, contentsBuffer.data(), 0x10);
    const size_t prgSize = header[4] * 0x4000u;
    const size_t chrSize = header[5] * 0x2000u;
    if (prgSize == 0 || 0x10 + prgSize + chrSize > contentsBuffer.size())
    {
        std::cerr << "Invalid or unsupported rom\n";
        cpu.halted = true;
        return;
    }
    for (size_t i = 0; i < 0x8000; i++)
        rom[i] = contentsBuffer[0x10 + (i % prgSize)]; // mirrors 16KB PRG
    if (chrSize > 0)
        ppu.loadChr(contentsBuffer.data() + 0x10 + prgSize, chrSize);

    std::cout << "GaupeNES Prepared\n";
}

void Emulator::reset()
{
    std::cout << "GaupeNES Resetting\n";

    frameTimer.Start();
    cpu.reset();

    std::cout << "GaupeNES Reset OK\n";
}

void Emulator::run()
{
    std::cout << "GaupeNES Starting...\n";
    while (!cpu.halted && !stopRequested.load(std::memory_order_relaxed))
    {
        cpu.emulate();

        while (cyclesTicked < cpu.cycles + cpu.stallCycles)
            tickIdleCycle();

        cyclesTicked = 0;
        cpu.cycles = 0;
        cpu.stallCycles = 0;
    }
    std::cout << "GaupeNES Stopped\n";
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
        SDL_Delay(1);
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
    cyclesTicked++;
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