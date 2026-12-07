#include "profile/GameProfile.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

#include "emulator/PpuProbe.h"

namespace {

constexpr const char* kTileClasses[] = {"empty", "floor", "wall", "object", "fire"};
constexpr const char* kSpriteRoles[] = {"unknown", "player", "enemy", "prop", "ignore"};

struct FloatKey {
    const char* key;
    float GameProfile::*field;
    float low;
    float high;
};

constexpr FloatKey kFloatKeys[] = {
    {"pixels_per_unit", &GameProfile::pixelsPerUnit, 1, 256}, {"wall_height", &GameProfile::wallHeight, 1, 64},
    {"object_height", &GameProfile::objectHeight, 1, 64},     {"min_opacity", &GameProfile::minOpacity, 0, 1},
    {"reset_ratio", &GameProfile::resetRatio, 0, 1},          {"fire_warm_ratio", &GameProfile::fireWarmRatio, 0, 2},
    {"fov", &GameProfile::fov, 30, 120},                      {"eye_height", &GameProfile::eyeHeight, 1, 256},
    {"move_speed", &GameProfile::moveSpeed, 1, 1000},         {"eye_back", &GameProfile::eyeBack, 0, 128},
};

struct IntKey {
    const char* key;
    int GameProfile::*field;
    int low;
    int high;
};

constexpr IntKey kIntKeys[] = {
    {"tile_interval", &GameProfile::tileInterval, 1, 60},
    {"group_gap", &GameProfile::groupGap, 0, 16},
    {"max_step", &GameProfile::maxStep, 1, 256},
    {"elevation", &GameProfile::elevation, 0, 1},
    {"wall_shift", &GameProfile::wallShift, 0, 16},
};

std::string trim(const std::string& s)
{
    const size_t first = s.find_first_not_of(" \t\r");
    if (first == std::string::npos)
        return {};
    return s.substr(first, s.find_last_not_of(" \t\r") - first + 1);
}

std::string upper(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

template <size_t N>
int indexOf(const char* const (&names)[N], const std::string& name)
{
    for (size_t i = 0; i < N; ++i)
        if (name == names[i])
            return static_cast<int>(i);
    throw std::invalid_argument("unknown name '" + name + "'");
}

int wildcard(const std::string& s)
{
    return s == "*" ? -1 : std::stoi(s, nullptr, 0);
}

uint32_t parseAddress(const std::string& s)
{
    const unsigned long address = std::stoul(s, nullptr, 0);
    if (address >= kWramSize)
        throw std::out_of_range("address outside WRAM");
    return static_cast<uint32_t>(address);
}

TileSelector parseSelector(const std::string& range, const std::string& palette)
{
    TileSelector selector;
    if (range != "*") {
        const size_t dash = range.find('-');
        selector.first = std::stoi(range.substr(0, dash), nullptr, 0);
        selector.last = dash == std::string::npos ? selector.first : std::stoi(range.substr(dash + 1), nullptr, 0);
    }
    selector.palette = wildcard(palette);
    return selector;
}

std::vector<std::string> words(const std::string& s)
{
    std::istringstream in(s);
    return {std::istream_iterator<std::string>(in), std::istream_iterator<std::string>()};
}

void applyEntry(GameProfile& p, const std::string& key, const std::string& value)
{
    const std::vector<std::string> w = words(value);
    if (key == "name") {
        p.name = value;
    } else if (key == "title_contains") {
        p.titleContains = value;
    } else if (key == "reference_layer" || key == "overlay_layer") {
        const int layer = std::stoi(value);
        if (layer < 1 || layer > 4)
            throw std::out_of_range(key + " must be 1-4");
        (key == "reference_layer" ? p.referenceLayer : p.overlayLayer) = layer - 1;
    } else if (key == "tile") {
        if (w.size() != 5)
            throw std::invalid_argument("tile needs: layer tiles palette priority class");
        p.tileRules.push_back(TileRule{std::stoi(w[0]) - 1, parseSelector(w[1], w[2]), wildcard(w[3]),
                                       static_cast<TileClass>(indexOf(kTileClasses, w[4]))});
    } else if (key == "facing") {
        if (w.size() != 5)
            throw std::invalid_argument("facing needs: address up right down left");
        p.facing.enabled = true;
        p.facing.address = parseAddress(w[0]);
        for (size_t i = 0; i < 4; ++i)
            p.facing.values[i] = static_cast<uint8_t>(std::stoi(w[i + 1], nullptr, 0));
    } else if (key == "facing_idle") {
        p.facing.idleAddresses.clear();
        for (const std::string& address : w)
            p.facing.idleAddresses.push_back(parseAddress(address));
    } else if (key == "sprite") {
        const bool solo = w.size() == 4 && w[3] == "solo";
        if (w.size() != 3 && !solo)
            throw std::invalid_argument("sprite needs: tiles palette role [solo]");
        p.spriteRules.push_back(
            SpriteRule{parseSelector(w[0], w[1]), static_cast<SpriteRole>(indexOf(kSpriteRoles, w[2])), solo});
    } else {
        for (const FloatKey& k : kFloatKeys) {
            if (key == k.key) {
                p.*k.field = std::clamp(std::stof(value), k.low, k.high);
                return;
            }
        }
        for (const IntKey& k : kIntKeys) {
            if (key == k.key) {
                p.*k.field = std::clamp(std::stoi(value), k.low, k.high);
                return;
            }
        }
        throw std::invalid_argument("unknown key '" + key + "'");
    }
}

}

const char* tileClassName(TileClass cls)
{
    return kTileClasses[static_cast<int>(cls)];
}

const char* spriteRoleName(SpriteRole role)
{
    return kSpriteRoles[static_cast<int>(role)];
}

TileClass GameProfile::classify(int layer, int tile, int palette, bool priority) const
{
    for (const TileRule& r : tileRules)
        if (r.layer == layer && r.tiles.matches(tile, palette) && (r.priority < 0 || r.priority == (priority ? 1 : 0)))
            return r.cls;
    return TileClass::Empty;
}

int GameProfile::spriteType(int tile, int palette) const
{
    for (size_t i = 0; i < spriteRules.size(); ++i)
        if (spriteRules[i].tiles.matches(tile, palette))
            return static_cast<int>(i);
    return -1;
}

SpriteRole GameProfile::spriteRole(int tile, int palette) const
{
    const int type = spriteType(tile, palette);
    return type < 0 ? SpriteRole::Unknown : spriteRules[type].role;
}

bool GameProfile::spriteSolo(int tile, int palette) const
{
    const int type = spriteType(tile, palette);
    return type >= 0 && spriteRules[type].solo;
}

bool loadProfile(const std::string& path, GameProfile& profile, std::string& error)
{
    std::ifstream file(path);
    if (!file) {
        error = "Cannot open " + path;
        return false;
    }
    profile = GameProfile{};
    std::string line;
    for (int number = 1; std::getline(file, line); ++number) {
        line = trim(line);
        if (line.empty())
            continue;
        const size_t equals = line.find('=');
        try {
            if (equals == std::string::npos)
                throw std::invalid_argument("expected key = value");
            applyEntry(profile, trim(line.substr(0, equals)), trim(line.substr(equals + 1)));
        } catch (const std::exception& e) {
            error = path + ":" + std::to_string(number) + ": " + e.what();
            return false;
        }
    }
    return true;
}

GameProfile selectProfile(const std::string& directory, const std::string& romTitle, std::string& error)
{
    namespace fs = std::filesystem;
    GameProfile fallback;
    std::error_code ec;
    for (const fs::directory_entry& entry : fs::directory_iterator(directory, ec)) {
        GameProfile candidate;
        std::string loadError;
        if (!loadProfile((entry.path() / "profile.ini").string(), candidate, loadError)) {
            error = loadError;
            continue;
        }
        if (candidate.titleContains.empty())
            fallback = candidate;
        else if (upper(romTitle).find(upper(candidate.titleContains)) != std::string::npos)
            return candidate;
    }
    if (ec)
        error = "Cannot read profiles in " + directory;
    return fallback;
}
