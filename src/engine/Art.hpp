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

} // namespace deco
