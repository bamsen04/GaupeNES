#include "emulator.h"

int main() {
    Emulator emu;
    emu.prepare();
    emu.reset();
    emu.run();
}