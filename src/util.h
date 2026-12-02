#pragma once
#include <stdint.h>

// big endian
constexpr uint16_t toUint16B(uint8_t high, uint8_t low)
{
    return static_cast<uint16_t>((high << 8) | low);
}

// little endian
constexpr uint16_t toUint16L(uint8_t low, uint8_t high)
{
    return toUint16B(high, low);
}