#include "inspector/RomHeader.h"

namespace {

bool checksumsMatch(const std::vector<uint8_t>& rom, size_t base)
{
    if (base + 0x30 > rom.size())
        return false;
    const uint16_t complement = rom[base + 0x1c] | (rom[base + 0x1d] << 8);
    const uint16_t checksum = rom[base + 0x1e] | (rom[base + 0x1f] << 8);
    return static_cast<uint16_t>(complement ^ checksum) == 0xffff;
}

}

RomHeader parseRomHeader(const std::vector<uint8_t>& rom)
{
    RomHeader h;
    h.copierHeader = (rom.size() % 1024) == 512;
    const size_t offset = h.copierHeader ? 512 : 0;
    const size_t candidates[] = {0x7fc0 + offset, 0xffc0 + offset};
    size_t base = candidates[0];
    for (size_t candidate : candidates) {
        if (checksumsMatch(rom, candidate)) {
            base = candidate;
            break;
        }
    }
    if (base + 0x30 > rom.size())
        return h;

    h.valid = true;
    for (int i = 0; i < 21; ++i) {
        const char c = static_cast<char>(rom[base + i]);
        h.title += (c >= 32 && c < 127) ? c : '.';
    }
    while (!h.title.empty() && h.title.back() == ' ')
        h.title.pop_back();
    const uint8_t map = rom[base + 0x15];
    h.mapping = (map & 1) ? "HiROM" : "LoROM";
    h.romSizeKb = 1 << rom[base + 0x17];
    h.sramSizeKb = rom[base + 0x18] ? 1 << rom[base + 0x18] : 0;
    h.complement = rom[base + 0x1c] | (rom[base + 0x1d] << 8);
    h.checksum = rom[base + 0x1e] | (rom[base + 0x1f] << 8);
    return h;
}
