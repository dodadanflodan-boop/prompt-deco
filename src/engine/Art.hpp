#pragma once
// Compound drawings used by the engine. Everything here is plain decoration.
#include <functional>

#include "Engine.hpp"

namespace deco {

struct Canvas {
    std::function<void(Piece)> add;
    std::function<bool()> full;
    std::function<bool(int, int)> blocked;          // half-block cell holds gameplay
    std::function<double(double, double, int)> noise; // stable value in [0, 1)
};

// The part of the level being decorated.
struct Area {
    double minX, maxX, base, top, density;
};

void drawBlock(Canvas const& c, Blocks style, double x, double y);
void drawSpike(Canvas const& c, LayoutObject const& spike, int rings);
void drawFog(Canvas const& c, Area const& a);
void drawLineArt(Canvas const& c, Area const& a);
void drawCastle(Canvas const& c, Area const& a);
void drawReef(Canvas const& c, Area const& a);
void drawForest(Canvas const& c, Area const& a);
void drawCrystals(Canvas const& c, Area const& a);
void drawSkyline(Canvas const& c, Area const& a);
// Smaller things floating, hanging and glowing between the big shapes.
void drawAmbient(Canvas const& c, Area const& a, bool hanging);


// ---- the extreme demon style (Demon.cpp) ----
inline constexpr double kSectionLength = 3000; // level units between colour changes
// solid(cx, cy) says whether a half-block cell is filled by a block or slope.
void drawDemonBlock(Canvas const& c, LayoutObject const& block, std::function<bool(int, int)> const& solid,
                    double levelStart);
void drawDemonSpike(Canvas const& c, LayoutObject const& spike);
// spread > 1 leaves wider gaps, for very long levels.
void drawDemonWorld(Canvas const& c, Area const& a, double spread);


// ---- the layered nature art style (Nature.cpp) ----
void drawWildBlock(Canvas const& c, LayoutObject const& block, std::function<bool(int, int)> const& solid);
void drawWildSlope(Canvas const& c, double ax, double ay, double bx, double by);
void drawWildSpike(Canvas const& c, LayoutObject const& spike);
void drawWildOrb(Canvas const& c, LayoutObject const& orb);
void drawWildWorld(Canvas const& c, Area const& a, double spread);

// ---- the glowing white art style (Radiant.cpp) ----
void drawRadiantBlock(Canvas const& c, LayoutObject const& block, std::function<bool(int, int)> const& solid);
void drawRadiantSpike(Canvas const& c, LayoutObject const& spike);
void drawRadiantWorld(Canvas const& c, Area const& a, double spread);

// ---- the blue ice art style (Frost.cpp) ----
void drawFrostBlock(Canvas const& c, LayoutObject const& block, std::function<bool(int, int)> const& solid);
void drawFrostSpike(Canvas const& c, LayoutObject const& spike);
void drawFrostWorld(Canvas const& c, Area const& a, double spread);

// ---- the black and white machine style (Mono.cpp) ----
void drawMonoBlock(Canvas const& c, LayoutObject const& block, std::function<bool(int, int)> const& solid);
void drawMonoSpike(Canvas const& c, LayoutObject const& spike);
void drawMonoWorld(Canvas const& c, Area const& a, double spread);

} // namespace deco
