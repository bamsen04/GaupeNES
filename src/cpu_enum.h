#pragma once

enum CpuFlag
{
    Carry = 1 << 0,            // 0x01
    Zero = 1 << 1,             // 0x02
    InterruptDisable = 1 << 2, // 0x04
    Decimal = 1 << 3,          // 0x08
    Break = 1 << 4,            // 0x10
    Unused = 1 << 5,           // 0x20
    Overflow = 1 << 6,         // 0x40
    Negative = 1 << 7          // 0x80
};

enum Access
{
    Read,
    Write,
    Rmw
};