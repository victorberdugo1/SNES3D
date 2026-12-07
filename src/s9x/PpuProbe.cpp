#include "emulator/PpuProbe.h"

#include <cstring>

#include "snes9x.h"
#include "memmap.h"
#include "ppu.h"
#include "gfx.h"

extern "C" void __real_RenderLine(uint8 line);

namespace {

LineState g_lines[kMaxLines];

LineState captureRegisters()
{
    LineState s;
    s.brightness = PPU.Brightness;
    s.forcedBlank = PPU.ForcedBlanking;
    s.bgMode = PPU.BGMode;
    s.bg3Priority = PPU.BG3Priority;
    s.mainScreen = Memory.FillRAM[0x212c];
    s.subScreen = Memory.FillRAM[0x212d];
    s.objSize = PPU.OBJSizeSelect;
    s.objBase = PPU.OBJNameBase;
    s.objGap = PPU.OBJNameSelect;
    for (int i = 0; i < 4; ++i) {
        s.bg[i].mapAddr = static_cast<uint32_t>(PPU.BG[i].SCBase) << 1;
        s.bg[i].chrAddr = static_cast<uint32_t>(PPU.BG[i].NameBase) << 1;
        s.bg[i].hScroll = PPU.BG[i].HOffset & 0x3ff;
        s.bg[i].vScroll = PPU.BG[i].VOffset & 0x3ff;
        s.bg[i].mapSize = PPU.BG[i].SCSize;
        s.bg[i].tile16 = PPU.BG[i].BGSize != 0;
    }
    return s;
}

}

extern "C" void __wrap_RenderLine(uint8 line)
{
    g_lines[line] = captureRegisters();
    __real_RenderLine(line);
}

PpuState probePpu()
{
    PpuState s;
    s.screenHeight = PPU.ScreenHeight;
    s.regs = captureRegisters();
    std::memcpy(s.lines, g_lines, sizeof(s.lines));
    std::memcpy(s.cgram, PPU.CGDATA, sizeof(s.cgram));
    std::memcpy(s.oam, PPU.OAMData, sizeof(s.oam));
    return s;
}

const uint8_t* probeWram()
{
    return Memory.RAM;
}

const uint8_t* probeVram()
{
    return Memory.VRAM;
}
