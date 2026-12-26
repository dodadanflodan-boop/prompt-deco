#pragma once
// Pure C++ decoration engine: no Geode or game headers, so it can be unit tested.
#include <cstdint>
#include <string>
#include <vector>

namespace deco {

enum class Kind { Solid, Slope, Hazard, Interactive };

// One object of the player's layout, in level coordinates (ground surface is y = 0).
struct LayoutObject {
    double x = 0, y = 0;      // centre of the hitbox
    double w = 30, h = 30;    // size of the hitbox after rotation
    double rotation = 0;      // degrees, clockwise
    bool flipX = false, flipY = false;
    Kind kind = Kind::Solid;
    bool target = true;       // false: only used to avoid drawing over/against it
};

// Colour roles; each one maps to its own colour channel.
enum Role { Fill = 0, Panel, Line, Glow, Accent, Far, FarLight, RoleCount };

// Large background constructions, each built from many objects.
enum class Structure { BlackHole, Planet, Machine, Frames };

struct Piece {
    int id = 0;
    double x = 0, y = 0, rotation = 0, scaleX = 1, scaleY = 1;
    bool flipX = false, flipY = false;
    Role role = Fill;
    int zLayer = 5;   // GD save values: -3 B4, -1 B3, 1 B2, 3 B1, 5 T1, 7 T2
    int zOrder = 0;
};

struct Color {
    std::uint8_t r = 0, g = 0, b = 0;
};

struct Theme {
    std::string key, name;
    Color role[RoleCount];
    Color background, ground;
    float farOpacity = 0.55f;
    std::vector<int> panels;    // 30x30 block designs
    std::vector<int> surface;   // props standing on top of platforms
    std::vector<int> hanging;   // props hanging under platforms
    std::vector<int> scenery;   // large background shapes
    std::vector<int> particles; // small floating details
    bool thickLines = false;
    std::vector<Structure> structures;
    int stars = 0; // extra small lights per screen column
};

struct Options {
    double density = 0.6; // 0..1
    bool glow = true;
    bool scenery = true;
    bool blockDesign = true;
    std::uint32_t seed = 1;
    std::size_t maxPieces = 15000;
};

struct Result {
    std::vector<Piece> pieces;
    bool truncated = false;
};

// A point where the player's speed changes. speed uses the game's numbering:
// 0 normal, 1 slow, 2 double, 3 triple, 4 quadruple.
struct SpeedChange {
    double x = 0;
    int speed = 0;
};

// X positions of the musical beats between minX and maxX (every `every`-th beat).
// songOffset is where in the song the level starts, in seconds.
std::vector<double> beatPositions(std::vector<SpeedChange> changes, int startSpeed, double bpm,
                                  double songOffset, double minX, double maxX, int every);

Result decorate(std::vector<LayoutObject> const& layout, Theme const& theme, Options const& options);

// Themes and offline prompt understanding.
std::vector<Theme> const& themes();
Theme const& themeByKey(std::string const& key); // falls back to the first theme

struct PromptResult {
    Theme theme;
    double densityDelta = 0;
    int glow = -1;    // -1: unchanged, 0: off, 1: on
    int scenery = -1;
};
// forcedKey is a theme key, or "auto" to choose from the words in the prompt.
PromptResult interpretPrompt(std::string const& prompt, std::string const& forcedKey);

bool parseHexColor(std::string const& text, Color& out);
Theme recolor(Theme theme, Color primary, Color const* secondary);

} // namespace deco
