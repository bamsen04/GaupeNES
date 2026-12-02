#pragma once
#include "cpu.h"
#include "bus.h"
#include "ppu.h"
#include "stopwatch.h"
#include "controller.h"
#include <SDL2/SDL.h>
#include <atomic>
#include <thread>
#include <mutex>
#include <vector>

class Emulator
{
public:
    ~Emulator() { stop(); }

    void prepare();
    void reset();
    void run();
    void start();
    void stop();
    bool pollNmi();

    void presentFrame(const uint32_t *pixels);
    bool getFrame(uint32_t *out);

    uint8_t rom[0x8000] = {};
    uint8_t header[0x10] = {};
    
    Controller controller1{SDL_SCANCODE_W, SDL_SCANCODE_D, SDL_SCANCODE_S, SDL_SCANCODE_A,
                           SDL_SCANCODE_SPACE, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RETURN, SDL_SCANCODE_RSHIFT};
private:
    void limitFrameRate();
    void runDots(int dots);
    void tickIdleCycle();
    void sampleNmi();

    bool nmiLast = false;
    bool nmiPenultimate = false;

    double nextFrameAt = 0;
    Stopwatch frameTimer;

    std::mutex frameMutex;
    std::vector<uint32_t> frontBuffer = std::vector<uint32_t>(256 * 240);
    bool frameReady = false;

    std::thread thread;
    std::atomic<bool> stopRequested{false};

    Cpu cpu;
    Bus bus;
    Ppu ppu;

    int cyclesTicked = 0;
};