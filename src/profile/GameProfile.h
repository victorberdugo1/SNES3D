#pragma once

#include <cstdint>
#include <string>
#include <vector>

enum class TileClass { Empty, Floor, Wall, Object, Fire };
enum class SpriteRole { Unknown, Player, Enemy, Prop, Ignore };

const char* tileClassName(TileClass cls);
const char* spriteRoleName(SpriteRole role);

struct TileSelector {
    int first = 0;
    int last = 0x3ff;
    int palette = -1;
    bool matches(int tile, int pal) const { return tile >= first && tile <= last && (palette < 0 || palette == pal); }
};

struct TileRule {
    int layer = 0;
    TileSelector tiles;
    int priority = -1;
    TileClass cls = TileClass::Empty;
};

struct SpriteRule {
    TileSelector tiles;
    SpriteRole role = SpriteRole::Unknown;
    bool solo = false;
};

struct FacingRule {
    bool enabled = false;
    uint32_t address = 0;
    uint8_t values[4] = {};
    std::vector<uint32_t> idleAddresses;
};

struct GameProfile {
    std::string name = "No profile";
    std::string titleContains;
    std::vector<TileRule> tileRules;
    std::vector<SpriteRule> spriteRules;
    FacingRule facing;
    int referenceLayer = 1;
    int overlayLayer = -1;
    float pixelsPerUnit = 16;
    float wallHeight = 24;
    float objectHeight = 12;
    float minOpacity = 0.15f;
    float resetRatio = 0.6f;
    float fireWarmRatio = 0.5f;
    int tileInterval = 4;
    int groupGap = 1;
    int maxStep = 24;
    int elevation = 0;
    int wallShift = 0;
    float fov = 70;
    float eyeHeight = 22;
    float eyeBack = 0;
    float moveSpeed = 72;

    TileClass classify(int layer, int tile, int palette, bool priority) const;
    SpriteRole spriteRole(int tile, int palette) const;
    bool spriteSolo(int tile, int palette) const;
    int spriteType(int tile, int palette) const;
};

bool loadProfile(const std::string& path, GameProfile& profile, std::string& error);
GameProfile selectProfile(const std::string& directory, const std::string& romTitle, std::string& error);
