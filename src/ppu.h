#pragma once
#include <stdint.h>
#include <stddef.h>

#define IO_BUS_DECAY_DOTS 3000000
#define NMI_VBLANK_DELAY 0
#define NMI_CANCEL_WINDOW 1

class Bus;
class Emulator;

class Ppu {

public:
    Ppu();

    Bus* bus;
    Emulator* emulator;

    void loadChr(const uint8_t* data, size_t size);
    bool isInVblank();
    void clearPpuVblank();
    bool getNmiPending();
    void clearNmi();

    uint8_t read(uint16_t address);
    uint8_t readMemory(uint16_t address);
    void write(uint16_t address, uint8_t value);
    void writeOamData(uint8_t value);

    void emulate();
private:
    void spriteEvaluation();    
    uint8_t fetchSpritePlane(int slot);
    uint16_t getSpriteAddress(uint8_t secondaryOamSlot);
    void incrementScrollY();
    void resetXScroll();
    void resetYScroll();
    void refreshIoBus(uint8_t value, uint8_t mask);
    uint8_t getIoBus();

    uint8_t ppuRam[0x4000] = {};
    uint8_t paletteRam[0x20] = {};
    uint8_t oam[0x100] = {};
    uint8_t secondaryOam[0x20] = {};
    uint8_t chrData[0x2000] = {};
    
    bool corruptOamRow[32] = {};
    bool oamCorruptionPending = false;
    bool ppuOddFrame = true;

    bool writeLatch = false;
    uint16_t transferAddress = 0;
    uint16_t vramAddress = 0;
    uint8_t readBuffer = 0;

    bool ppuMask8pxMaskBg = false;
    bool ppuMask8pxSprites = false;
    bool ppuMaskRenderBg = false;
    bool ppuMaskRenderSprites = false;

    bool ppuVramInc32Mode = false;
    bool ppuSpritePatternTable = false;
    bool ppuBackgroundPatternTable = false;
    bool ppuUse8x16Sprites = false;
    bool ppuEnableNmi = false;

    int ppuDot = 0;
    int ppuScanline = 0;

    uint16_t ppuShiftRegisterPatternL = 0;
    uint16_t ppuShiftRegisterPatternH = 0;
    uint16_t ppuShiftRegisterAttributeL = 0;
    uint16_t ppuShiftRegisterAttributeH = 0;

    uint8_t ppu8StepPatternLowBitPlane = 0;
    uint8_t ppu8StepPatternHighBitPlane = 0;
    uint8_t ppu8StepAttribute = 0;
    uint8_t ppu8StepTemp = 0;
    uint8_t ppu8StepNextChar = 0;

    uint8_t ppuSpriteEvalTemp = 0;
    uint8_t ppuSecondaryOamAddress = 0;
    uint8_t ppuSecondaryOamSize = 0;
    uint8_t ppuOamAddress = 0;
    uint8_t ppuSpriteEvalTick = 0;
    bool ppuSpriteEvalOamOverflowed = false;
    bool ppuSecondaryOamFull = false;
    bool ppuMaskGreyscale = false;
    uint8_t ppuMaskEmphasis = 0;

    uint8_t ppuSpriteShiftRegisterL[8] = {};
    uint8_t ppuSpriteShiftRegisterH[8] = {};
    uint8_t ppuSpriteAttribute[8] = {};
    uint8_t ppuSpritePattern[8] = {};
    uint8_t ppuSpriteXPosition[8] = {};
    uint8_t ppuSpriteYPosition[8] = {};

    bool ppuStatusOverflow = false;
    bool ppuStatusSpriteZeroHit = false;
    bool ppuScanlineContainsSpriteZero = false;
    bool spriteZeroOnNextLine = false;

    uint8_t ppuScrollFineX = 0;
    uint8_t ioBus = 0;
    uint64_t totalDots = 0;
    uint64_t ioBusRefreshedAt[8] = {};

    uint16_t ppuAddressBus = 0;
    bool ppuVblank = false;
    bool nmiDecector = false;
    bool shouldDoNmi = false;
    bool suppressVblank = false;
    int vblankAge = 0;
    uint64_t nmiEdgeDot = INT64_MIN / 2;

    uint32_t pixels[240 * 256] = {};
};