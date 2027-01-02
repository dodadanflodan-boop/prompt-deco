// The black and white machine style: a blazing white world, black steel with white
// trim, great eye rings with rainbow rims, blades with eyes and streaks of light.
#include "Art.hpp"
#include "Shapes.hpp"

namespace deco {
using namespace shapes;

namespace {

constexpr int kTri = 3628;  // 30 x 30 solid triangle
constexpr int kDisc = 3621; // 30 x 30 solid circle
constexpr int kHex = 3629;  // 30 x 30 solid hexagon
constexpr int kSoft = 3958; // 32 x 32 soft round light
constexpr int kBlade = 1706; // 60 x 60 saw blade
constexpr int kCog = 1735;  // 51 x 52 cogwheel

void soft(Canvas const& c, double x, double y, double radius, Role role, int zLayer, int zOrder) {
    piece(c, kSoft, x, y, 0, radius / 13, radius / 13, role, zLayer, zOrder);
}

void dot(Canvas const& c, double x, double y, double d, Role role, int zLayer, int zOrder) {
    piece(c, kDisc, x, y, 0, d / 30, d / 30, role, zLayer, zOrder);
}

void solidTriangle(Canvas const& c, double x, double y, double w, double h, Role role, int zLayer, int zOrder,
                   double rotation = 0) {
    piece(c, kTri, x, y, rotation, w / 30, h / 30, role, zLayer, zOrder);
}

// A grey-rimmed black point. Softer than a real spike, so it is not mistaken for one.
void tooth(Canvas const& c, double x, double y, double w, double h, double rotation, int zLayer, int zOrder) {
    solidTriangle(c, x, y, w, h, Accent, zLayer, zOrder, rotation);
    solidTriangle(c, x, y, w * 0.72, h * 0.72, Fill, zLayer, zOrder + 1, rotation);
    solidTriangle(c, x, y, w * 0.34, h * 0.34, Panel, zLayer, zOrder + 2, rotation);
}

bool openSpace(std::function<bool(int, int)> const& solid, double from, double to, double fixed, bool alongX) {
    for (double at = from + 7.5; at < to; at += 15) {
        double const x = alongX ? at : fixed, y = alongX ? fixed : at;
        if (!solid(int(std::floor(x / 15)), int(std::floor(y / 15)))) return true;
    }
    return false;
}

// A blade with a lens in the middle.
void eyeBlade(Canvas const& c, double x, double y, double size, Role body, Role rim, int zLayer, int zOrder) {
    piece(c, kBlade, x, y, 0, size * 1.14 / 60, size * 1.14 / 60, rim, zLayer, zOrder);
    piece(c, kBlade, x, y, 0, size / 60, size / 60, body, zLayer, zOrder + 1);
    dot(c, x, y, size * 0.52, rim, zLayer, zOrder + 2);
    dot(c, x, y, size * 0.42, body, zLayer, zOrder + 3);
    circle(c, x, y, size * 0.14, rim, zLayer, zOrder + 4);
    dot(c, x, y, size * 0.13, rim, zLayer, zOrder + 4);
}

// The great lens: black disc, hard white rings and a thin split-light rim.
void lens(Canvas const& c, double x, double y, double radius) {
    soft(c, x, y, radius * 1.7, Fog, -3, 1);
    dot(c, x, y, radius * 2.2, Extra, -3, 2);
    polygon(c, x - 2.5, y, radius * 1.13, 56, 0, 2.6, Leaf, -3, 3);
    polygon(c, x + 2.5, y, radius * 1.13, 56, 0, 2.6, LeafLight, -3, 3);
    dot(c, x, y, radius * 2, Deep2, -3, 4);
    polygon(c, x, y, radius * 0.96, 56, 0, 3.5, Line, -3, 5);
    polygon(c, x - 1.5, y, radius * 0.91, 56, 0, 1.4, LeafLight, -3, 5);
    polygon(c, x + 1.5, y, radius * 0.91, 56, 0, 1.4, Leaf, -3, 5);
    dot(c, x, y, radius * 1.74, Deep3, -3, 6);
    circle(c, x, y, radius * 0.74, Deep1, -3, 7);
    circle(c, x, y, radius * 0.6, Deep2, -3, 7);
    for (int k = 0; k < 24; ++k) {
        double const at = k * kPi / 12;
        line(c, x + std::cos(at) * radius * 0.76, y + std::sin(at) * radius * 0.76,
             x + std::cos(at) * radius * 0.84, y + std::sin(at) * radius * 0.84, 1.4, Deep1, -3, 7);
    }
}

// The hanging engine with two slit eyes.
void machine(Canvas const& c, double x, double y, double s, double roof) {
    for (int side = -1; side <= 1; side += 2) {
        rect(c, x + side * 44 * s, (y + roof) / 2, 4, roof - y, Deep3, -3, 8);
        rect(c, x + side * 44 * s + 3, (y + roof) / 2, 1, roof - y, Deep1, -3, 9);
    }
    rect(c, x, (y + roof) / 2 + 20, 24 * s, roof - y - 40, Deep3, -3, 8);
    for (int side = -1; side <= 1; side += 2) {
        line(c, x + side * 7 * s, y + 40 * s, x + side * 7 * s, roof, 2, Deep1, -3, 9);
        for (int k = 0; k < 4; ++k)
            tooth(c, x + side * (62 * s), y + (30 - k * 21) * s, 17 * s, 20 * s, side * 90, -3, 9);
        tooth(c, x + side * 40 * s, y + 50 * s, 22 * s, 30 * s, side * 12, -3, 9);
    }
    for (int k = -3; k <= 3; ++k)
        tooth(c, x + k * 17 * s, y - (46 + (k % 2 ? 0 : 8)) * s, 16 * s, 28 * s, 180, -3, 9);
    piece(c, kHex, x, y, 0, 130 * s / 30, 96 * s / 30, Line, -3, 12);
    piece(c, kHex, x, y, 0, 125 * s / 30, 91 * s / 30, Rock, -3, 13);
    piece(c, kHex, x, y - 2 * s, 0, 104 * s / 30, 70 * s / 30, Deep2, -3, 14);
    piece(c, kHex, x, y - 4 * s, 0, 98 * s / 30, 64 * s / 30, Deep3, -3, 15);
    for (int side = -1; side <= 1; side += 2) {
        double const ex = x + side * 24 * s;
        solidTriangle(c, ex, y - 4 * s, 34 * s, 40 * s, Line, -3, 16, side * 30);
        solidTriangle(c, ex, y - 4 * s, 29 * s, 34 * s, Fill, -3, 17, side * 30);
        soft(c, ex, y - 8 * s, 11 * s, Glow, -3, 18);
        dot(c, ex, y - 8 * s, 4 * s, Line, -3, 19);
        dot(c, x + side * 46 * s, y + 30 * s, 16 * s, Line, -3, 16);
        dot(c, x + side * 46 * s, y + 30 * s, 13 * s, Fill, -3, 17);
        dot(c, x + side * 46 * s, y + 30 * s, 5 * s, Accent, -3, 18);
    }
    rect(c, x, y + 30 * s, 16 * s, 44 * s, Fill, -3, 18);
    line(c, x - 8 * s, y + 8 * s, x - 8 * s, y + 52 * s, 1.2, Accent, -3, 19);
    line(c, x + 8 * s, y + 8 * s, x + 8 * s, y + 52 * s, 1.2, Accent, -3, 19);
}

// A steel girder with posts and a truss.
void girder(Canvas const& c, double x, double y, double length, int zLayer, int zOrder) {
    double const l = x - length / 2;
    rect(c, x, y, length, 7, Deep3, zLayer, zOrder);
    line(c, l, y + 4, l + length, y + 4, 1, Line, zLayer, zOrder + 1);
    rect(c, x, y - 14, length, 3, Deep3, zLayer, zOrder);
    int const bays = std::max(2, int(length / 22));
    for (int k = 0; k < bays; ++k) {
        double const from = l + k * length / bays, to = l + (k + 1) * length / bays;
        line(c, from, y - 14, to, y, 2, Deep3, zLayer, zOrder);
        dot(c, from, y, 5, Accent, zLayer, zOrder + 2);
    }
}

} // namespace

void drawMonoBlock(Canvas const& c, LayoutObject const& o, std::function<bool(int, int)> const& solid) {
    double const w = o.w, h = o.h, x = o.x, y = o.y;
    double const l = x - w / 2, r = x + w / 2, b = y - h / 2, t = y + h / 2;
    rect(c, x, y, w, h, Fill, 5, 8);
    if (w < 22 || h < 22) {
        line(c, l, t - 1.4, r, t - 1.4, 2.6, Line, 5, 15);
        for (double at = l + 7; at < r - 3; at += 12) dot(c, at, y - 1, 3.5, Accent, 5, 12);
        return;
    }
    bool const top = openSpace(solid, l, r, t + 7.5, true);
    bool const bottom = b > 1 && openSpace(solid, l, r, b - 7.5, true);
    bool const left = openSpace(solid, b, t, l - 7.5, false);
    bool const right = openSpace(solid, b, t, r + 7.5, false);

    // brushed steel plate inside, lit from above
    rect(c, x, y, w - 7, h - 7, Rock, 5, 9);
    piece(c, 503, x, y + h * 0.18, 180, (w - 7) / 30, h * 0.6 / 20, Panel, 5, 10);
    if (top) { line(c, l, t - 1.4, r, t - 1.4, 2.6, Line, 5, 15); line(c, l, t - 5.5, r, t - 5.5, 1, Accent, 5, 14); }
    if (bottom) line(c, l, b + 1.2, r, b + 1.2, 2.2, Line, 5, 15);
    if (left) line(c, l + 1.2, b, l + 1.2, t, 2.2, Line, 5, 15);
    if (right) line(c, r - 1.2, b, r - 1.2, t, 2.2, Line, 5, 15);

    int const col = int(std::floor(x / 30)), row = int(std::floor(y / 30));
    double const s = std::min({ w, h, 30.0 }) / 30;
    switch (((((col >> 1) + row) % 4) + 4) % 4) {
        case 0: // vents
            for (int i = -1; i <= 1; ++i) {
                rect(c, x, y + i * 6 * s, 18 * s, 2.6 * s, Fill, 5, 12);
                line(c, x - 9 * s, y + i * 6 * s - 2 * s, x + 9 * s, y + i * 6 * s - 2 * s, 0.8, Accent, 5, 13);
            }
            break;
        case 1: // a rivetted plate
            circle(c, x, y, 7 * s, Accent, 5, 12);
            dot(c, x, y, 6 * s, Fill, 5, 13);
            for (int sx = -1; sx <= 1; sx += 2)
                for (int sy = -1; sy <= 1; sy += 2) dot(c, x + sx * 9 * s, y + sy * 9 * s, 2.6 * s, Accent, 5, 12);
            break;
        case 2: // a channel of light
            rect(c, x, y, w - 7, 6 * s, Fill, 5, 11);
            for (int i = -1; i <= 1; ++i) rect(c, x + i * 8 * s, y, 5 * s, 2 * s, Line, 5, 12);
            break;
        default: // chamfered inlay
            line(c, x - 9 * s, y - 9 * s, x - 9 * s, y + 3 * s, 1, Deep1, 5, 12);
            line(c, x - 9 * s, y + 3 * s, x - 3 * s, y + 9 * s, 1, Deep1, 5, 12);
            line(c, x - 3 * s, y + 9 * s, x + 9 * s, y + 9 * s, 1, Deep1, 5, 12);
            line(c, x + 9 * s, y - 3 * s, x + 3 * s, y - 9 * s, 1, Deep1, 5, 12);
            break;
    }
}

void drawMonoSpike(Canvas const& c, LayoutObject const& spike) {
    double const angle = spike.rotation * kPi / 180;
    double const flip = spike.flipY ? -1 : 1;
    double const sx = spike.drawScaleX, sy = spike.drawScaleY;
    auto part = [&](int id, double u, double v, double kx, double ky, Role role, int zLayer, int zOrder) {
        double const du = u * sx * (spike.flipX ? -1 : 1), dv = v * sy * flip;
        c.add({ id, spike.drawX + du * std::cos(angle) + dv * std::sin(angle),
                spike.drawY - du * std::sin(angle) + dv * std::cos(angle), spike.rotation, kx * sx, ky * sy,
                spike.flipX, spike.flipY, role, zLayer, zOrder });
    };
    if (spike.spike == 6) {
        eyeBlade(c, spike.drawX, spike.drawY, 38 * sx, Fill, Line, 7, 16);
        return;
    }
    if (spike.spike == 5) {
        for (int i = -1; i <= 1; ++i) {
            double const tall = i ? 0.8 : 1.0;
            part(kTri, i * 9.5, -15 * (1 - tall), 0.44, tall, Line, 7, 20);
            part(kTri, i * 9.5, -15 * (1 - tall) - tall * 2, 0.26, tall * 0.74, Fill, 7, 21);
        }
        return;
    }
    static double const heights[4] = { 30, 13.5, 19, 12 };
    static double const widths[4] = { 30, 30, 20, 12.5 };
    int const kind = std::clamp(spike.spike, 1, 4) - 1;
    double const kx = widths[kind] / 30, ky = heights[kind] / 30;
    part(kTri, 0, 0.9, kx * 1.14, ky * 1.14, Fill, 7, 19); // dark rim against the white sky
    part(kTri, 0, 0, kx, ky, Line, 7, 20);
    part(kTri, 0, -heights[kind] * 0.07, kx * 0.76, ky * 0.76, Fill, 7, 21);
    part(kTri, 0, -heights[kind] * 0.17, kx * 0.4, ky * 0.42, Panel, 7, 22);
}

void drawMonoWorld(Canvas const& c, Area const& a, double spread) {
    double const ground = std::max(a.base - 30, 0.0);
    double const height = std::clamp(a.top - ground, 300.0, 520.0);
    double const roof = ground + height + 60;
    double const end = a.maxX + 120;

    // ---- tall pale columns and blazing light ------------------------------------
    int i = 0;
    for (double x = a.minX - 40; x < end && !c.full(); x += 95 * spread, ++i) {
        double const wide = 20 + 55 * c.noise(x, 0, 1000);
        rect(c, x, (ground + roof) / 2, wide, roof - ground, i % 3 ? Extra : Accent, -3, 0);
        line(c, x - wide / 2, ground, x - wide / 2, roof, 1, Line, -3, 1);
        if (i % 4 == 0) soft(c, x, ground + height * 0.3, 190, Glow, -3, 1);
    }

    // ---- lenses and the machines hanging in them --------------------------------
    i = 0;
    for (double x = a.minX + 300; x < end && !c.full(); x += 640 * spread, ++i) {
        double const y = ground + height * 0.52;
        lens(c, x, y, height * 0.38);
        if (i % 2 == 0) machine(c, x, y + 14, 1.15, roof);
        else eyeBlade(c, x, y, 110, Deep2, Accent, -3, 12);
        girder(c, x - 300 * spread, ground + 52 + 30 * (i % 3), 130, -3, 16);
        for (int side = -1; side <= 1; side += 2)
            rect(c, x - 300 * spread + side * 50, ground + (36 + 30 * (i % 3)) / 2, 4, 36 + 30 * (i % 3), Deep3, -3, 15);
    }

    // ---- blades and cogs in the upper air ---------------------------------------
    i = 0;
    for (double x = a.minX + 60; x < end && !c.full(); x += 270 * spread, ++i) {
        double const y = ground + height * (0.82 + 0.14 * c.noise(x, 0, 1010));
        if (!clearAround(c, x, y)) continue;
        double const size = 52 + 50 * c.noise(x, 0, 1011);
        if (i % 2) eyeBlade(c, x, y, size * 0.85, Deep1, Accent, -3, 17);
        else {
            piece(c, kCog, x, y, 0, size / 45, size / 45, Deep2, -3, 17);
            dot(c, x, y, size * 0.4, Line, -3, 18);
            dot(c, x, y, size * 0.3, Deep3, -3, 19);
        }
    }

    // ---- hanging steel along the top ---------------------------------------------
    i = 0;
    for (double x = a.minX - 20; x < end && !c.full(); x += 150 * spread, ++i) {
        double const drop = 24 + 60 * c.noise(x, 0, 1020);
        rect(c, x, roof - drop / 2 + 20, 110, drop, Deep3, -1, 3);
        line(c, x - 55, roof - drop + 20, x + 55, roof - drop + 20, 1.6, Line, -1, 5);
        rect(c, x, roof - drop + 30, 80, 4, Deep2, -1, 4);
        for (int k = -1; k <= 1; ++k) tooth(c, x + k * 34, roof - drop + 10, 20, 22, 180, -1, 6);
    }

    // ---- streaks of light over the floor ------------------------------------------
    i = 0;
    for (double x = a.minX; x < end && !c.full(); x += (90 - 40 * a.density) * spread, ++i) {
        double const y = ground + 4 + 66 * c.noise(x, 0, 1030);
        double const len = 70 + 150 * c.noise(x, 0, 1031);
        line(c, x, y, x + len, y, 0.8 + 2.4 * c.noise(x, 0, 1032), i % 3 ? Line : Deep1, -1, 2);
        if (i % 3 == 0) soft(c, x, ground + 20, 70, Glow, -1, 1);
    }
    for (double x = a.minX; x < end && !c.full(); x += (36 - 18 * a.density) * spread) {
        double const y = ground + 14 + height * 0.8 * c.noise(x, 0, 1040);
        if (!clearAround(c, x, y)) continue;
        dot(c, x, y, 1.4 + 2.6 * c.noise(x, 0, 1041), c.noise(x, 0, 1042) < 0.5 ? Line : Deep1, -1, 2);
    }
}

} // namespace deco
