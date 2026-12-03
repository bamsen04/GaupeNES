#pragma once
#include "cpu.h"
#include "bus.h"
#include "ppu.h"
#include "stopwatch.h"
#include "controller.h"
#include "apu/apu.h"
#include <atomic>
#include <filesystem>
#include <string>
#include <thread>
#include <mutex>
#include <vector>

class Emulator
{
public:
    Emulator();
    ~Emulator() { stop(); }

    bool loadRom(const std::filesystem::path &path, std::string &error);
    bool isRunning() const { return thread.joinable(); }

    void reset();
    void run();
    void start();
    void stop();
    bool pollNmi();
    void sampleNmi();
    void runDots(int dots);

    void presentFrame(const uint32_t *pixels);
    bool getFrame(uint32_t *out);

    uint8_t rom[0x8000] = {};
    uint8_t header[0x10] = {};

    Controller controller1;
    Apu apu;
    Cpu cpu;
    Bus bus;
    Ppu ppu;

    int cyclesTicked = 0;
    long cpuCycleCount = 0;

private:
    void limitFrameRate();
    void tickIdleCycle();

    bool nmiLast = false;
    bool nmiPenultimate = false;

    double nextFrameAt = 0;
    Stopwatch frameTimer;

    std::mutex frameMutex;
    std::vector<uint32_t> frontBuffer = std::vector<uint32_t>(256 * 240);
    bool frameReady = false;

    std::thread thread;
    std::atomic<bool> stopRequested{false};
};