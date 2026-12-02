#pragma once

#include <cstdint>

void tracelog(uint16_t pc, uint8_t opcode, uint8_t a, uint8_t x, uint8_t y, uint8_t sp, uint8_t cpuFlags);