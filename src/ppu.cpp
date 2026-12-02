#include "ppu.h"
#include "emulator.h"
#include "bus.h"
#include <cstring>

static const uint32_t palTable[64] = {
    0xFF656565,
    0xFF002A84,
    0xFF1513A2,
    0xFF3A019E,
    0xFF59007A,
    0xFF6A003E,
    0xFF680800,
    0xFF531D00,
    0xFF323400,
    0xFF0D4600,
    0xFF004F00,
    0xFF004C09,
    0xFF003F4B,
    0xFF000000,
    0xFF000000,
    0xFF000000,
    0xFFAEAEAE,
    0xFF175FD6,
    0xFF4341FF,
    0xFF7529FA,
    0xFF9E1DCA,
    0xFFB4207B,
    0xFFB13322,
    0xFF964E00,
    0xFF6A6C00,
    0xFF398400,
    0xFF0F9000,
    0xFF008D33,
    0xFF007B8C,
    0xFF000000,
    0xFF000000,
    0xFF000000,
    0xFFFEFEFE,
    0xFF66AFFF,
    0xFF9390FF,
    0xFFC578FF,
    0xFFEE6CFF,
    0xFFFF6FCA,
    0xFFFF8271,
    0xFFE69E25,
    0xFFBABC00,
    0xFF88D501,
    0xFF5EE132,
    0xFF47DD82,
    0xFF4ACBDC,
    0xFF4E4E4E,
    0xFF000000,
    0xFF000000,
    0xFFFEFEFE,
    0xFFC0DEFF,
    0xFFD2D1FF,
    0xFFE7C7FF,
    0xFFF8C2FF,
    0xFFFFC3E9,
    0xFFFFCBC4,
    0xFFF5D7A5,
    0xFFE2E394,
    0xFFCEED96,
    0xFFBCF2AA,
    0xFFB3F1CB,
    0xFFB4E9F0,
    0xFFB6B6B6,
    0xFF000000,
    0xFF000000,
};

Ppu::Ppu()
{
    memset(oam, 0xFF, 0x100);
}

void Ppu::loadChr(const uint8_t *data, size_t size)
{
    memcpy(chrData, data, size > 0x2000 ? 0x2000 : size);
}

bool Ppu::isInVblank() { return ppuVblank; }
void Ppu::clearPpuVblank() { ppuVblank = false; }
bool Ppu::getNmiPending() { return shouldDoNmi; }
void Ppu::clearNmi() { shouldDoNmi = false; }

uint8_t Ppu::read(uint16_t address)
{
    address &= 0x2007;
    switch (address)
    {
    case 0x2002: // PPUSTATUS
    {
        if (ppuScanline == 241 && ppuDot == 1)
            suppressVblank = true;

        uint8_t status = 0;
        bool spriteFlagsSampledLate = ppuScanline == 261 && ppuDot >= 1;

        status |= ppuVblank ? 0x80 : 0;
        status |= (ppuStatusSpriteZeroHit && !spriteFlagsSampledLate) ? 0x40 : 0;
        status |= (ppuStatusOverflow && !spriteFlagsSampledLate) ? 0x20 : 0;
        status |= getIoBus() & 0x1f;

        ppuVblank = false;
        writeLatch = false;
        refreshIoBus(status, 0xE0);
        return status;
    }
    case 0x2007:
    {
        uint8_t temp = readBuffer;
        bool isPalette = vramAddress >= 0x3F00;
        if (isPalette)
        {
            temp = readMemory(vramAddress);
            if (ppuMaskGreyscale)
                temp &= 0x30;
            readBuffer = readMemory(vramAddress - 0x1000);
        }
        else
        {
            readBuffer = readMemory(vramAddress);
        }

        vramAddress += ppuVramInc32Mode ? 32 : 1;
        vramAddress &= 0x3FFF;

        if (isPalette)
        {
            refreshIoBus(temp, 0x3F);
            return (temp & 0x3F) | (getIoBus() & 0xc0);
        }

        refreshIoBus(temp, 0xFF);
        return temp;
    }
    case 0x2004:
    {
        uint8_t oamValue = oam[ppuOamAddress];
        refreshIoBus(oamValue, 0xFF);
        return oamValue;
    }
    }
    return getIoBus();
}

uint8_t Ppu::readMemory(uint16_t address)
{
    address &= 0x3FFF;
    if (address < 0x2000)
    {
        return chrData[address];
    }
    else if (address < 0x3F00)
    {
        if ((emulator->header[6] & 1) == 0)
            return ppuRam[(address & 0x3FF) | (address & 0x800) >> 1];
        else
            return ppuRam[address & 0x7FF];
    }
    else
    {
        if ((address & 3) == 0)
            return paletteRam[address & 0x0F];
        else
            return paletteRam[address & 0x1F];
    }
}

void Ppu::write(uint16_t address, uint8_t value)
{
    address &= 0x2007;
    refreshIoBus(value, 0xFF);
    switch (address)
    {
    case 0x2000: // PPUCTRL
        transferAddress = (transferAddress & 0xF3FF) | ((value & 3) << 10);
        ppuVramInc32Mode = (value & 4) != 0;
        ppuSpritePatternTable = (value & 8) != 0;
        ppuBackgroundPatternTable = (value & 0x10) != 0;
        ppuUse8x16Sprites = (value & 0x20) != 0;
        ppuEnableNmi = (value & 0x80) != 0;

        if (!ppuEnableNmi && shouldDoNmi && totalDots - nmiEdgeDot <= NMI_CANCEL_WINDOW)
            shouldDoNmi = false;
        break;
    case 0x2001:
    {
        // oam corruption
        bool wasRendering = ppuMaskRenderBg || ppuMaskRenderSprites;
        bool willRender = (value & 0x18) != 0;
        bool onRenderLine = ppuScanline < 240 || ppuScanline == 261;
        if (wasRendering && !willRender && onRenderLine && ppuDot >= 1 && ppuDot <= 320)
        {
            int row;
            if (ppuDot <= 64)
                row = ppuDot >> 1;
            else if (ppuDot <= 256)
                row = ppuSecondaryOamFull ? 0 : (ppuSecondaryOamAddress + 3) & 0x1C;
            else
                row = ppuSecondaryOamAddress;
            corruptOamRow[row & 0x1F] = true;
        }
        else if (!wasRendering && willRender)
            oamCorruptionPending = true;

        ppuMaskGreyscale = (value & 0x1) != 0;
        ppuMask8pxMaskBg = (value & 0x2) != 0;
        ppuMask8pxSprites = (value & 0x4) != 0;
        ppuMaskRenderBg = (value & 0x8) != 0;
        ppuMaskRenderSprites = (value & 0x10) != 0;
        ppuMaskEmphasis = value >> 5;
        break;
    }
    case 0x2002: // PPUSTATUS
        break;
    case 0x2003: // OAMADDR
        ppuOamAddress = value;
        break;
    case 0x2004: // OAMDATA
        oam[ppuOamAddress++] = value;
        break;
    case 0x2005: // PPUSCROLL
        if (!writeLatch)
        {
            ppuScrollFineX = value & 7;
            transferAddress = (transferAddress & 0x7FE0) | (value >> 3);
        }
        else
        {
            transferAddress = (transferAddress & 0xC1F) | ((value & 0xF8) << 2) | ((value & 7) << 12);
        }

        writeLatch = !writeLatch;
        break;
    case 0x2006: // PPUADDR
        if (!writeLatch)
            transferAddress = (transferAddress & 0xFF) | ((value & 0x3f) << 8);
        else
        {
            transferAddress = ((transferAddress & 0x7F00) | value);
            vramAddress = transferAddress;
        }
        writeLatch = !writeLatch;
        break;
    case 0x2007: // PPUDATA
        if (vramAddress < 0x2000)
        {
            // pattern table
            // write to pattern table if supported
            if (emulator->header[5] == 0)
                chrData[vramAddress] = value;
        }
        else if (vramAddress < 0x3F00)
        {
            // nametable
            if ((emulator->header[6] & 1) == 0)
            {
                // horizontal mapping
                ppuRam[(vramAddress & 0x3FF) | (vramAddress & 0x800) >> 1] = value;
            }
            else
            {
                // vertical mapping
                ppuRam[vramAddress & 0x7FF] = value;
            }
        }
        else
        {
            // palette ram
            if ((vramAddress & 3) == 0)
                paletteRam[vramAddress & 0x0F] = value;
            else
                paletteRam[vramAddress & 0x1F] = value;
        }

        vramAddress += ppuVramInc32Mode ? 32 : 1;
        vramAddress &= 0x3FFF;
        break;
    default:
        break;
    }
}

void Ppu::writeOamData(uint8_t value)
{
    for (int i = 0; i < 256; i++)
    {
        oam[(ppuOamAddress + i) & 0xFF] = bus->read((value << 8) + i);
    }
}

void Ppu::emulate()
{
    if (ppuScanline == 0 && ppuDot == 0 && ppuOddFrame && (ppuMaskRenderBg || ppuMaskRenderSprites))
        ppuDot = 1;
    
    totalDots++;

    if (ppuVblank)
    {
        if (vblankAge < 100)
            vblankAge++;
    }
    else
        vblankAge = 0;

    bool prev = nmiDecector;
    nmiDecector = ppuEnableNmi & ppuVblank & (vblankAge > NMI_VBLANK_DELAY);
    if (!prev && nmiDecector)
    {
        shouldDoNmi = true;
        nmiEdgeDot = (vblankAge == NMI_VBLANK_DELAY + 1) ? totalDots : INT64_MIN / 2;
    }

    bool renderingEnabled = ppuMaskRenderBg || ppuMaskRenderSprites;
    bool renderLine = ppuScanline < 240 || ppuScanline == 261;

    if (oamCorruptionPending && renderingEnabled && renderLine)
    {
        oamCorruptionPending = false;
        for (int i = 0; i < 32; i++)
        {
            if (corruptOamRow[i])
            {
                memcpy(oam + i * 8, oam, 8);
                secondaryOam[i] = secondaryOam[0];
                corruptOamRow[i] = false;
            }
        }
    }

    if (ppuScanline == 260 && ppuDot == 340) ppuOddFrame = !ppuOddFrame;

    if (ppuDot == 1 && ppuScanline == 241)
    {
        if (!suppressVblank)
            ppuVblank = true;
        suppressVblank = false;

        emulator->presentFrame(pixels);
    }
    else if (ppuDot == 1 && ppuScanline == 261)
    {
        ppuVblank = false;
        ppuStatusOverflow = false;
        ppuStatusSpriteZeroHit = false;
    }

    if (renderLine && renderingEnabled)
    {
        if (ppuScanline == 261 || ppuScanline < 240)
            spriteEvaluation();

        if ((ppuDot > 0 && ppuDot <= 256) || (ppuDot > 320 && ppuDot <= 336))
        {
            if (ppuMaskRenderBg)
            {
                ppuShiftRegisterPatternL <<= 1;
                ppuShiftRegisterPatternH <<= 1;
                ppuShiftRegisterAttributeL <<= 1;
                ppuShiftRegisterAttributeH <<= 1;
            }

            switch ((ppuDot - 1) & 7)
            {
            case 0:
                ppuShiftRegisterPatternL = (ppuShiftRegisterPatternL & 0xFF00) | ppu8StepPatternLowBitPlane;
                ppuShiftRegisterPatternH = (ppuShiftRegisterPatternH & 0xFF00) | ppu8StepPatternHighBitPlane;
                ppuShiftRegisterAttributeL = (ppuShiftRegisterAttributeL & 0xFF00) | ((ppu8StepAttribute & 1) == 1 ? 0xFF : 0);
                ppuShiftRegisterAttributeH = (ppuShiftRegisterAttributeH & 0xFF00) | ((ppu8StepAttribute & 2) == 2 ? 0xFF : 0);
                ppuAddressBus = 0x2000 | (vramAddress & 0x0FFF);
                ppu8StepTemp = readMemory(ppuAddressBus);
                break;
            case 1:
                ppu8StepNextChar = ppu8StepTemp;
                break;
            case 2:
                ppuAddressBus = (0x23c0 | (vramAddress & 0xc00) | ((vramAddress >> 4) & 0x38) | ((vramAddress >> 2) & 0x07));
                ppu8StepTemp = readMemory(ppuAddressBus);
                break;
            case 3:
                ppu8StepAttribute = ppu8StepTemp;
                if ((vramAddress & 3) >= 2)
                {
                    ppu8StepAttribute >>= 2;
                }
                if (((vramAddress >> 5) & 3) >= 2)
                {
                    ppu8StepAttribute >>= 4;
                }
                ppu8StepAttribute &= 3;
                break;
            case 4:
                ppuAddressBus = (((vramAddress >> 12) & 7) | (ppu8StepNextChar * 16) | (ppuBackgroundPatternTable ? 0x1000 : 0));
                ppu8StepTemp = readMemory(ppuAddressBus);
                break;
            case 5:
                ppu8StepPatternLowBitPlane = ppu8StepTemp;
                ppuAddressBus += 8;
                break;
            case 6:
                ppu8StepTemp = readMemory(ppuAddressBus);
                break;
            case 7:
                ppu8StepPatternHighBitPlane = ppu8StepTemp;
                if ((vramAddress & 0x001F) == 31)
                {
                    vramAddress &= 0xFFE0;
                    vramAddress ^= 0x0400;
                }
                else
                    vramAddress++;
                break;
            }
        }

        if (ppuDot == 256)
            incrementScrollY();
        else if (ppuDot == 257)
            resetXScroll();
        if (ppuDot >= 280 && ppuDot <= 304 && ppuScanline == 261)
            resetYScroll();
    }

    if (ppuScanline < 240 && ppuDot > 0 && ppuDot <= 256)
    {
        uint8_t palHi = 0, palLow = 0;
        if (ppuMaskRenderBg && (ppuDot > 8 || ppuMask8pxMaskBg))
        {
            uint8_t col0 = (ppuShiftRegisterPatternL >> (15 - ppuScrollFineX) & 1);
            uint8_t col1 = (ppuShiftRegisterPatternH >> (15 - ppuScrollFineX) & 1);
            palLow = (col1 << 1) | col0;

            uint8_t pal0 = (ppuShiftRegisterAttributeL >> (15 - ppuScrollFineX) & 1);
            uint8_t pal1 = (ppuShiftRegisterAttributeH >> (15 - ppuScrollFineX) & 1);
            palHi = (pal1 << 1) | pal0;

            if (palLow == 0 & palHi != 0)
                palHi = 0;
        }

        uint8_t spritePalHi = 0, spritePalLow = 0;
        bool spritePriority = false;
        if (ppuMaskRenderSprites && (ppuDot > 8 || ppuMask8pxSprites))
        {
            for (int i = 0; i < 8; i++)
            {
                if (ppuSpriteXPosition[i] == 0 && i < (ppuSecondaryOamSize / 4))
                {
                    bool spixelL = (ppuSpriteShiftRegisterL[i] & 0x80) != 0;
                    bool spixelH = (ppuSpriteShiftRegisterH[i] & 0x80) != 0;
                    spritePalLow = 0;
                    if (spixelL)
                        spritePalLow = 1;
                    if (spixelH)
                        spritePalLow |= 2;

                    spritePalHi = ((ppuSpriteAttribute[i] & 0x3) | 0x4);
                    spritePriority = ((ppuSpriteAttribute[i] >> 5) & 1) == 0;
                }
                else
                    continue;
                if (spritePalLow != 0)
                {
                    if (i == 0 && spriteZeroOnNextLine && palLow != 0 && ppuMaskRenderBg && ppuDot < 256)
                    {
                        ppuStatusSpriteZeroHit = true;
                    }
                    break;
                }
            }
        }

        if ((spritePriority && spritePalLow != 0) || palLow == 0)
        {
            palLow = spritePalLow;
            palHi = spritePalHi;
            if (palLow == 0)
                palHi = 0;
        }

        uint8_t paletteIndex = palHi * 4 + palLow;
        if (!ppuMaskRenderBg && !ppuMaskRenderSprites && vramAddress >= 0x3F00 && vramAddress < 0x4000)
            paletteIndex = vramAddress & 0x1F;
        if ((paletteIndex & 0x13) == 0x10)
            paletteIndex &= 0x0F;
        int colourIndex = paletteRam[paletteIndex] & (ppuMaskGreyscale ? 0x30 : 0x3F);
        uint32_t colour = palTable[colourIndex];
        if (ppuMaskEmphasis != 0)
        {
            float r = (colour >> 16) & 0xFF;
            float g = (colour >> 8) & 0xFF;
            float b = colour & 0xFF;
            if (ppuMaskEmphasis & 0x1)
            {
                g *= 0.75f;
                b *= 0.75f;
            }
            if (ppuMaskEmphasis & 0x2)
            {
                r *= 0.75f;
                b *= 0.75f;
            }
            if (ppuMaskEmphasis & 0x4)
            {
                r *= 0.75f;
                g *= 0.75f;
            }
            colour = 0xFF000000 | (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(b);
        }
        pixels[ppuScanline * 256 + (ppuDot - 1)] = colour;

        for (int i = 0; i < 8; i++)
        {
            if (ppuSpriteXPosition[i] > 0)
                ppuSpriteXPosition[i]--;
            else
            {
                ppuSpriteShiftRegisterL[i] <<= 1;
                ppuSpriteShiftRegisterH[i] <<= 1;
            }
        }
    }

    ppuDot++;
    if (ppuDot > 340)
    {
        ppuDot = 0;
        ppuScanline++;
        if (ppuScanline > 261)
        {
            ppuScanline = 0;
        }
    }
}

void Ppu::spriteEvaluation()
{
    // no sprite evaluation on the pre-render line
    if (ppuScanline == 261 && ppuDot > 0 && ppuDot <= 256)
        return;

    if (ppuDot == 0)
    {
        ppuSecondaryOamAddress = 0;
        ppuSecondaryOamFull = false;
        ppuSpriteEvalOamOverflowed = false;
        ppuSpriteEvalTick = 0;
        ppuScanlineContainsSpriteZero = false;
    }
    else if (ppuDot > 0 && ppuDot <= 64)
    {
        if ((ppuDot & 1) == 1)
        {
            ppuSpriteEvalTemp = 0xFF;
        }
        else
        {
            secondaryOam[ppuSecondaryOamAddress] = ppuSpriteEvalTemp;
            ppuSecondaryOamAddress++;
            ppuSecondaryOamAddress &= 0x1F;
        }
    }
    else if (ppuDot > 64 && ppuDot <= 256)
    {
        if ((ppuDot & 1) == 1)
        {
            ppuSpriteEvalTemp = oam[ppuOamAddress];
        }
        else
        {
            if (!ppuSpriteEvalOamOverflowed)
            {
                if (!ppuSecondaryOamFull && ppuSecondaryOamAddress < 0x20)
                {
                    secondaryOam[ppuSecondaryOamAddress] = ppuSpriteEvalTemp;
                }
                if (ppuSpriteEvalTick == 0)
                {
                    if (ppuScanline - ppuSpriteEvalTemp >= 0 && ppuScanline - ppuSpriteEvalTemp < (ppuUse8x16Sprites ? 16 : 8))
                    {
                        if (!ppuSecondaryOamFull)
                        {
                            ppuSecondaryOamAddress++;
                            ppuOamAddress++;
                            if (ppuDot == 66)
                            {
                                ppuScanlineContainsSpriteZero = true;
                            }
                        }
                        else
                        {
                            ppuStatusOverflow = true;
                        }
                        ppuSpriteEvalTick++;
                    }
                    else
                    {
                        ppuOamAddress += 4;
                    }
                }
                else
                {
                    ppuSecondaryOamAddress++;
                    ppuOamAddress++;
                    if (ppuSecondaryOamAddress == 0x20)
                    {
                        ppuSecondaryOamFull = true;
                    }
                    ppuSpriteEvalTick++;
                    ppuSpriteEvalTick &= 3;
                }
                if (ppuOamAddress == 0)
                {
                    ppuSpriteEvalOamOverflowed = true;
                }
            }
        }
    }
    else if (ppuDot > 256 && ppuDot <= 320)
    {
        ppuOamAddress = 0;
        if (ppuDot == 257)
        {
            ppuSecondaryOamSize = ppuSecondaryOamAddress;
            spriteZeroOnNextLine = ppuScanlineContainsSpriteZero;
        }

        int slot = (ppuDot - 257) >> 3;
        int src = slot * 4;

        switch ((ppuDot - 257) & 7)
        {
        case 0:
            ppuSpriteYPosition[slot] = secondaryOam[src];
            break;
        case 1:
            ppuSpritePattern[slot] = secondaryOam[src + 1];
            break;
        case 2:
            ppuSpriteAttribute[slot] = secondaryOam[src + 2];
            break;
        case 3:
            ppuSpriteXPosition[slot] = secondaryOam[src + 3];
            break;
        case 4:
            ppuAddressBus = getSpriteAddress(slot);
            break;
        case 5:
            ppuSpriteShiftRegisterL[slot] = fetchSpritePlane(slot);
            break;
        case 6:
            ppuAddressBus += 8;
            break;
        case 7:
            ppuSpriteShiftRegisterH[slot] = fetchSpritePlane(slot);
            break;
        }
    }
}

uint8_t Ppu::fetchSpritePlane(int slot)
{
    uint8_t data = readMemory(ppuAddressBus);
    uint8_t row = static_cast<uint8_t>(ppuScanline - ppuSpriteYPosition[slot]);
    if (ppuScanline == 261 || row >= (ppuUse8x16Sprites ? 16 : 8))
        data = 0;
    if (((ppuSpriteAttribute[slot] >> 6) & 1) == 1)
    {
        data = (((data & 0xF0) >> 4) | ((data & 0xF) << 4));
        data = (((data & 0xCC) >> 2) | ((data & 0x33) << 2));
        data = (((data & 0xAA) >> 1) | ((data & 0x55) << 1));
    }
    return data;
}

uint16_t Ppu::getSpriteAddress(uint8_t secondaryOamSlot)
{

    if (!ppuUse8x16Sprites)
    {
        if (((ppuSpriteAttribute[secondaryOamSlot] >> 7) & 1) == 0)
        {
            return ((ppuSpritePatternTable ? 0x1000 : 0) + (ppuSpritePattern[secondaryOamSlot] << 4) + (ppuScanline - ppuSpriteYPosition[secondaryOamSlot]));
        }
        else
        {
            return ((ppuSpritePatternTable ? 0x1000 : 0) + (ppuSpritePattern[secondaryOamSlot] << 4) + ((7 - (ppuScanline - ppuSpriteYPosition[secondaryOamSlot])) & 7));
        }
    }
    if (((ppuSpriteAttribute[secondaryOamSlot] >> 7) & 1) == 0)
    {
        if (ppuScanline - ppuSpriteYPosition[secondaryOamSlot] < 8)
        {
            return ((((ppuSpritePattern[secondaryOamSlot] & 1) == 1) ? 0x1000 : 0) | ((ppuSpritePattern[secondaryOamSlot] & 0xFE) << 4) + (ppuScanline - ppuSpriteYPosition[secondaryOamSlot]));
        }
        else
        {
            return ((((ppuSpritePattern[secondaryOamSlot] & 1) == 1) ? 0x1000 : 0) | (((ppuSpritePattern[secondaryOamSlot] & 0xFE) << 4) + 16) + ((ppuScanline - ppuSpriteYPosition[secondaryOamSlot]) & 7));
        }
    }
    else
    {
        if (ppuScanline - ppuSpriteYPosition[secondaryOamSlot] < 8)
        {
            return ((((ppuSpritePattern[secondaryOamSlot] & 1) == 1) ? 0x1000 : 0) | (((ppuSpritePattern[secondaryOamSlot] & 0xFE) << 4) + 16) - ((ppuScanline - ppuSpriteYPosition[secondaryOamSlot]) & 7) + 7);
        }
        else
        {
            return ((((ppuSpritePattern[secondaryOamSlot] & 1) == 1) ? 0x1000 : 0) | (((ppuSpritePattern[secondaryOamSlot] & 0xFE) << 4) + 7) - ((ppuScanline - ppuSpriteYPosition[secondaryOamSlot]) & 7));
        }
    }
}

void Ppu::incrementScrollY()
{
    if ((vramAddress & 0x7000) != 0x7000)
    {
        vramAddress += 0x1000;
    }
    else
    {
        vramAddress &= 0x0FFF;
        int y = (vramAddress & 0x03E0) >> 5;
        if (y == 29)
        {
            y = 0;
            vramAddress ^= 0x0800;
        }
        else
        {
            y++;
            y &= 0x1F;
        }
        vramAddress = ((vramAddress & 0xFC1F) | (y << 5));
    }
}

void Ppu::resetXScroll()
{
    vramAddress = ((vramAddress & 0b0111101111100000) | (transferAddress & 0b0000010000011111));
}

void Ppu::resetYScroll()
{
    vramAddress = ((vramAddress & 0b0000010000011111) | (transferAddress & 0b0111101111100000));
}

void Ppu::refreshIoBus(uint8_t value, uint8_t mask)
{
    ioBus = ((ioBus & ~mask) | (value & mask));
    for (int i = 0; i < 8; i++)
    {
        if ((mask & (1 << i)) != 0)
            ioBusRefreshedAt[i] = totalDots;
    }
}

uint8_t Ppu::getIoBus()
{
    for (int i = 0; i < 8; i++)
    {
        if (totalDots - ioBusRefreshedAt[i] > IO_BUS_DECAY_DOTS)
            ioBus &= ~(1 << i);
    }
    return ioBus;
}
