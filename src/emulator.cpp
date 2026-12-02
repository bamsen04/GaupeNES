#include "emulator.h"
#include <string>
#include <fstream>
#include <filesystem>
#include <cstring>
#include <iostream>

void Emulator::prepare()
{
    std::cout << "GaupeNES Preparing\n";

    cpu.bus = &bus;
    bus.cpu = &cpu;
    bus.emulator = this;

    const std::filesystem::path romPath = "roms/6_Instructions2.nes";
    if (!std::filesystem::exists(romPath)) {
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
    std::memcpy(rom, contentsBuffer.data() + 0x10, 0x8000);
    
    std::cout << "GaupeNES Prepared\n";
}

void Emulator::reset() {
    std::cout << "GaupeNES Resetting\n";
    
    cpu.reset();

    std::cout << "GaupeNES Reset OK\n";
}

void Emulator::run() {
    std::cout << "GaupeNES Starting...\n";
    while (!cpu.halted) {
        cpu.emulate();
    }
}