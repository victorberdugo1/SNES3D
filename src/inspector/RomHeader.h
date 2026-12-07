#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct RomHeader {
    bool valid = false;
    std::string title;
    std::string mapping;
    int romSizeKb = 0;
    int sramSizeKb = 0;
    uint16_t checksum = 0;
    uint16_t complement = 0;
    bool copierHeader = false;
};

RomHeader parseRomHeader(const std::vector<uint8_t>& rom);
