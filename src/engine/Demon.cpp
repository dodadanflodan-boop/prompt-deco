// The extreme demon style. Built around rules rather than scattered at random: blocks
// react to their neighbours, the background repeats one piece of architecture, and each
// part of the level has its own motif, set piece and colours.
#include "Art.hpp"
#include "Shapes.hpp"

namespace deco {
using namespace shapes;

namespace {

// A curve through three control points, drawn as straight pieces.
void curve(Canvas const& c, double x0, double y0, double cx, double cy, double x1, double y1, int parts,
           double thickness, Role role, int zLayer, int zOrder) {
    double px = x0, py = y0;
    for (int i = 1; i <= parts; ++i) {
        double const t = double(i) / parts, u = 1 - t;
        double const x = u * u * x0 + 2 * u * t * cx + t * t * x1;
        double const y = u * u * y0 + 2 * u * t * cy + t * t * y1;
        line(c, px, py, x, y, thickness, role, zLayer, zOrder);
        px = x;
        py = y;
    }
}

void diamond(Canvas const& c, double x, double y, double scale, Role role, int zLayer, int zOrder) {
    piece(c, 1755, x, y, 45, scale, scale, role, zLayer, zOrder);
}

bool anyEmpty(std::function<bool(int, int)> const& solid, double from, double to, double fixed, bool alongX) {
    for (double at = from + 7.5; at < to; at += 15) {
        double const x = alongX ? at : fixed, y = alongX ? fixed : at;
        if (!solid(int(std::floor(x / 15)), int(std::floor(y / 15)))) return true;
    }
    return false;
}

int partOf(double x, double levelStart) {
    return std::max(0, int(std::floor((x - levelStart + 120) / kSectionLength)));
}

// ---- set pieces -------------------------------------------------------------
// Drawn in the dim far colours so they never compete with what the player has to read.

void eye(Canvas const& c, double x, double y) {
    blob(c, x, y, 130, Glow, -3, 6);
    for (int i = 0; i < 14; ++i) { // thorns around the eye
        double const at = i * 2 * kPi / 14;
        double const r = i % 2 ? 96 : 108;
        triangle(c, x + std::sin(at) * r, y + std::cos(at) * r * 0.72, 16, i % 2 ? 30 : 46, Far, -3, 7,
                 at * 180 / kPi);
    }
    for (int side = -1; side <= 1; side += 2) {
        curve(c, x - 100, y, x, y + side * 108, x + 100, y, 10, 6, FarLight, -3, 12);
        curve(c, x - 86, y, x, y + side * 80, x + 86, y, 10, 2, FarLight, -3, 12);
    }
    disc(c, x, y, 78, Accent, -3, 8);
    disc(c, x, y, 62, Fill, -3, 9);
    circle(c, x, y, 26, FarLight, -3, 10);
    triangle(c, x, y + 17, 18, 34, FarLight, -3, 11);
    triangle(c, x, y - 17, 18, 34, FarLight, -3, 11, 180);
    disc(c, x - 16, y + 14, 8, Extra, -3, 12);
}

void skull(Canvas const& c, double x, double y) {
    blob(c, x, y, 140, Glow, -3, 6);
    for (int side = -1; side <= 1; side += 2) { // horns: thinning curve outwards and up
        double px = x + side * 48, py = y + 40;
        for (int i = 1; i <= 8; ++i) {
            double const t = i / 8.0, u = 1 - t;
            double const nx = u * u * (x + side * 48) + 2 * u * t * (x + side * 140) + t * t * (x + side * 108);
            double const ny = u * u * (y + 40) + 2 * u * t * (y + 56) + t * t * (y + 150);
            line(c, px, py, nx, ny, 20 * u + 3, Far, -3, 7);
            line(c, px, py, nx, ny, 1.6, FarLight, -3, 8);
            px = nx;
            py = ny;
        }
    }
    disc(c, x, y + 20, 128, Far, -3, 9);
    rect(c, x, y - 36, 72, 46, Far, -3, 9);
    for (int side = -1; side <= 1; side += 2) {
        disc(c, x + side * 26, y + 6, 40, Fill, -3, 10);
        blob(c, x + side * 26, y + 4, 24, Glow, -3, 11);
        disc(c, x + side * 26, y + 4, 9, FarLight, -3, 12);
        line(c, x + side * 4, y + 24, x + side * 52, y + 40, 6, Fill, -3, 11); // brow
        curve(c, x + side * 36, y - 56, x + side * 72, y - 10, x + side * 62, y + 44, 6, 2, FarLight, -3, 12);
    }
    triangle(c, x, y - 20, 18, 22, Fill, -3, 10);
    for (int i = -2; i <= 2; ++i) {
        line(c, x + i * 12, y - 58, x + i * 12, y - 34, 2, Fill, -3, 11);
        triangle(c, x + i * 13, y - 64, 10, i % 2 ? 22 : 14, FarLight, -3, 12, 180);
    }
    line(c, x, y + 84, x - 8, y + 56, 2, Fill, -3, 11); // crack
    line(c, x - 8, y + 56, x + 4, y + 40, 2, Fill, -3, 11);
}

void sigil(Canvas const& c, double x, double y) {
    blob(c, x, y, 130, Glow, -3, 6);
    disc(c, x, y, 196, Fill, -3, 7);
    circle(c, x, y, 98, FarLight, -3, 9);
    circle(c, x, y, 86, FarLight, -3, 9);
    circle(c, x, y, 44, FarLight, -3, 9);
    for (int i = 0; i < 7; ++i) { // a seven pointed star
        double const a = kPi / 2 + i * 2 * kPi / 7, b = kPi / 2 + (i + 3) * 2 * kPi / 7;
        line(c, x + 86 * std::cos(a), y + 86 * std::sin(a), x + 86 * std::cos(b), y + 86 * std::sin(b), 2.4,
             FarLight, -3, 10);
        diamond(c, x + 98 * std::cos(a), y + 98 * std::sin(a), 0.5, FarLight, -3, 11);
        diamond(c, x + 98 * std::cos(a), y + 98 * std::sin(a), 0.24, Extra, -3, 12);
    }
    for (int i = 0; i < 28; ++i) { // runes between the two outer rings
        double const a = i * 2 * kPi / 28;
        double const rx = x + 92 * std::cos(a), ry = y + 92 * std::sin(a);
        line(c, rx - 3, ry - 3 + (i % 3) * 2, rx + 3, ry + 3 - (i % 2) * 5, 1.4, FarLight, -3, 10);
    }
    disc(c, x, y, 40, Glow, -3, 11);
    triangle(c, x, y + 8, 12, 24, Fill, -3, 12);
    triangle(c, x, y - 8, 12, 24, Fill, -3, 12, 180);
}

void sword(Canvas const& c, double x, double y) {
    blob(c, x, y, 110, Glow, -3, 6);
    rect(c, x, y - 18, 30, 170, Far, -3, 8);
    triangle(c, x, y - 128, 30, 52, Far, -3, 8, 180);
    for (int side = -1; side <= 1; side += 2) {
        line(c, x + side * 15, y - 103, x + side * 15, y + 66, 2.4, FarLight, -3, 10);
        line(c, x + side * 15, y - 103, x, y - 154, 2.4, FarLight, -3, 10);
        curve(c, x, y + 72, x + side * 46, y + 60, x + side * 74, y + 96, 6, 9, Far, -3, 9);
        curve(c, x, y + 76, x + side * 46, y + 66, x + side * 74, y + 96, 6, 2, FarLight, -3, 10);
        triangle(c, x + side * 80, y + 106, 14, 26, FarLight, -3, 11, side * 38);
    }
    line(c, x, y - 120, x, y + 56, 3, FarLight, -3, 11);
    for (int i = 0; i < 6; ++i) diamond(c, x, y - 90 + i * 28, 0.2, Extra, -3, 12);
    rect(c, x, y + 106, 14, 52, Fill, -3, 9);
    for (int i = 0; i < 4; ++i) line(c, x - 7, y + 88 + i * 12, x + 7, y + 96 + i * 12, 1.6, FarLight, -3, 10);
    diamond(c, x, y + 142, 0.8, FarLight, -3, 11);
    diamond(c, x, y + 142, 0.4, Glow, -3, 12);
}

} // namespace

void drawDemonBlock(Canvas const& c, LayoutObject const& o, std::function<bool(int, int)> const& solid,
                    double levelStart) {
    double const w = o.w, h = o.h, x = o.x, y = o.y;
    double const l = x - w / 2, r = x + w / 2, b = y - h / 2, t = y + h / 2;
    if (w < 22 || h < 22) { // planks and slabs: a lit top edge only
        line(c, l + 2, t - 3, r - 2, t - 3, 1.4, Accent, 5, 12);
        return;
    }
    bool const top = anyEmpty(solid, l, r, t + 7.5, true);
    bool const bottom = b > 1 && anyEmpty(solid, l, r, b - 7.5, true);
    bool const left = anyEmpty(solid, b, t, l - 7.5, false);
    bool const right = anyEmpty(solid, b, t, r + 7.5, false);
    double const depth = 17;

    // light falling in from every open side, with a second line just inside the outline
    if (top) {
        piece(c, 503, x, t - depth / 2, 180, w / 30, depth / 30, Glow, 5, 9);
        line(c, l + (left ? 5 : 0), t - 5, r - (right ? 5 : 0), t - 5, 1.3, Accent, 5, 12);
    }
    if (bottom) {
        piece(c, 503, x, b + depth / 2, 0, w / 30, depth / 30, Glow, 5, 9);
        line(c, l + (left ? 5 : 0), b + 5, r - (right ? 5 : 0), b + 5, 1.3, Accent, 5, 12);
    }
    if (left) {
        piece(c, 503, l + depth / 2, y, 90, h / 30, depth / 30, Glow, 5, 9);
        line(c, l + 5, b + (bottom ? 5 : 0), l + 5, t - (top ? 5 : 0), 1.3, Accent, 5, 12);
    }
    if (right) {
        piece(c, 503, r - depth / 2, y, 270, h / 30, depth / 30, Glow, 5, 9);
        line(c, r - 5, b + (bottom ? 5 : 0), r - 5, t - (top ? 5 : 0), 1.3, Accent, 5, 12);
    }
    // a stud on every outer corner
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sy = -1; sy <= 1; sy += 2)
            if ((sx < 0 ? left : right) && (sy < 0 ? bottom : top)) {
                diamond(c, x + sx * (w / 2 - 5), y + sy * (h / 2 - 5), 0.24, Line, 5, 13);
                diamond(c, x + sx * (w / 2 - 5), y + sy * (h / 2 - 5), 0.12, Fill, 5, 14);
            }

    long long const col = std::llround(std::floor(x / 30)), row = std::llround(std::floor(y / 30));
    int const motif = partOf(x, levelStart) % 4;
    double const s = std::min({ w, h, 30.0 }) / 30;
    if (!top && !bottom && !left && !right) { // deep inside: a quiet pattern that joins up
        if (((col + row) & 1) == 0) {
            diamond(c, x, y, 0.72 * s, Panel, 5, 10);
            if (((col & 3) == 0) && ((row & 1) == 0)) diamond(c, x, y, 0.26 * s, Accent, 5, 11);
        } else {
            line(c, x - 6 * s, y, x + 6 * s, y, 1.4, Panel, 5, 10);
            line(c, x, y - 6 * s, x, y + 6 * s, 1.4, Panel, 5, 10);
        }
    } else if (motif == 0) { // cracked stone: veins that wander differently in every block
        if (c.noise(x, y, 310) < 0.42) {
            bool const upright = c.noise(x, y, 311) < 0.5;
            double pu = -13, pv = 16 * (c.noise(x, y, 312) - 0.5);
            for (int i = 1; i <= 4; ++i) {
                double const u = -13 + 6.5 * i, v = 18 * (c.noise(x, y, 312 + i) - 0.5);
                line(c, x + s * (upright ? pv : pu), y + s * (upright ? pu : pv), x + s * (upright ? v : u),
                     y + s * (upright ? u : v), i == 1 || i == 4 ? 0.9 : 1.6, Accent, 5, 11);
                if (i == 2)
                    line(c, x + s * (upright ? v : u), y + s * (upright ? u : v), x + s * (upright ? v - 7 : u + 3),
                         y + s * (upright ? u + 3 : v - 7), 0.9, Accent, 5, 11);
                pu = u;
                pv = v;
            }
        } else {
            diamond(c, x, y, 0.5 * s, Panel, 5, 10);
        }
    } else if (motif == 1) { // nested gems
        diamond(c, x, y, 0.6 * s, Panel, 5, 10);
        diamond(c, x, y, 0.36 * s, Accent, 5, 11);
        if ((col & 1) == 0) diamond(c, x, y, 0.14 * s, Line, 5, 12);
    } else if (motif == 2) { // fangs biting across the block
        for (int i = -1; i <= 1; ++i) {
            triangle(c, x + i * 8 * s, y + 5 * s, 7 * s, (i ? 9 : 13) * s, Panel, 5, 10, 180);
            triangle(c, x + i * 8 * s, y - 5 * s, 7 * s, (i ? 9 : 13) * s, Panel, 5, 10);
        }
        line(c, x - 11 * s, y, x + 11 * s, y, 1.4, Accent, 5, 11);
    } else { // an eye on every fourth block, bars between
        if (((col % 4) + 4) % 4 == 0) {
            curve(c, x - 10 * s, y, x, y + 11 * s, x + 10 * s, y, 4, 1.6, Line, 5, 11);
            curve(c, x - 10 * s, y, x, y - 11 * s, x + 10 * s, y, 4, 1.6, Line, 5, 11);
            disc(c, x, y, 6 * s, Accent, 5, 12);
        } else {
            for (int i = -1; i <= 1; ++i) line(c, x + i * 6 * s, y - 7 * s, x + i * 6 * s, y + 7 * s, 2, Panel, 5, 10);
        }
    }

    // jagged rock hanging from undersides, long and short in turn
    if (bottom && anyEmpty(solid, l, r, b - 22, true)) {
        static double const drop[4] = { 26, 13, 19, 9 };
        int const i = int(((col % 4) + 4) % 4);
        triangle(c, x - 6, b - drop[i] / 2, 17, drop[i], Far, 1, 2, 180);
        triangle(c, x + 8, b - drop[(i + 2) % 4] / 3, 12, drop[(i + 2) % 4] * 0.66, Panel, 1, 3, 180);
    }
}

void drawDemonSpike(Canvas const& c, LayoutObject const& spike) {
    double const angle = spike.rotation * kPi / 180;
    double const flip = spike.flipY ? -1 : 1;
    double const sx = spike.drawScaleX, sy = spike.drawScaleY;
    // A position given relative to the spike, turned and flipped with it.
    auto at = [&](double u, double v, double& x, double& y) {
        double const du = u * sx * (spike.flipX ? -1 : 1), dv = v * sy * flip;
        x = spike.drawX + du * std::cos(angle) + dv * std::sin(angle);
        y = spike.drawY - du * std::sin(angle) + dv * std::cos(angle);
    };
    auto part = [&](int id, double u, double v, double kx, double ky, Role role, int zLayer, int zOrder) {
        double x, y;
        at(u, v, x, y);
        c.add({ id, x, y, spike.rotation, kx * sx, ky * sy, spike.flipX, spike.flipY, role, zLayer, zOrder });
    };

    if (spike.spike == 6) { // saw: light and teeth behind it, the blade itself stays on top
        double const d = 30 * sx;
        blob(c, spike.drawX, spike.drawY, d * 0.85, Glow, 3, 1);
        circle(c, spike.drawX, spike.drawY, d * 0.57, Accent, 3, 4);
        for (int i = 0; i < 8; ++i) {
            double const a = i * kPi / 4;
            triangle(c, spike.drawX + std::sin(a) * d * 0.62, spike.drawY + std::cos(a) * d * 0.62, d * 0.14,
                     d * 0.22, Line, 3, 3, i * 45);
        }
        return;
    }
    if (spike.spike == 5) { // ground thorns: three fangs covering the same footprint
        double const h = 30; // sy already carries the real height
        for (int i = -1; i <= 1; ++i) {
            double const tall = i ? 0.8 : 1.0;
            part(1889, i * 9.5, -h * (1 - tall) / 2, 0.42, tall, Accent, 7, 20);
            part(1889, i * 9.5, -h * (1 - tall) / 2 - h * tall * 0.07, 0.26, tall * 0.74, Fill, 7, 21);
        }
        return;
    }

    static int const ids[4] = { 1889, 1890, 1891, 1892 };
    static double const heights[4] = { 30, 13.5, 19, 12 };
    static double const widths[4] = { 30, 30, 20, 12.5 };
    int const kind = std::clamp(spike.spike, 1, 4) - 1;
    double const h = heights[kind], w = widths[kind];

    part(503, 0, 0, w * 1.5 / 30, h * 1.5 / 30, Glow, 3, 2);              // glow rising to the tip
    part(ids[kind], 0, 0, 1, 1, Line, 7, 20);                              // bright edge
    part(ids[kind], 0, -h / 6 * 0.18, 0.82, 0.82, Fill, 7, 21);            // black body
    part(ids[kind], 0, -h / 6 * 0.5, 0.5, 0.5, Accent, 7, 22);             // coloured heart
    part(ids[kind], 0, -h / 6 * 0.72, 0.28, 0.28, Fill, 7, 23);
    for (int side = -1; side <= 1; side += 2) {                            // small fangs at the root
        part(1889, side * w * 0.42, -h * 0.34, w * 0.2 / 30, h * 0.32 / 30, Line, 7, 24);
        part(1889, side * w * 0.42, -h * 0.37, w * 0.11 / 30, h * 0.2 / 30, Fill, 7, 25);
    }
}

void drawDemonWorld(Canvas const& c, Area const& a, double spread) {
    double const ground = std::max(a.base - 30, 0.0);
    double const height = std::clamp(a.top - ground, 240.0, 480.0);
    double const bay = 240 * spread;
    double const capital = ground + height * 0.62;

    // ---- the cathedral: pillars, pointed arches, windows and chains -------
    int column = 0;
    for (double x = a.minX - 30; x < a.maxX + bay && !c.full(); x += bay, ++column) {
        double const ph = capital - ground;
        rect(c, x, ground + ph / 2, 36, ph, Far, -3, 1);
        line(c, x - 18, ground, x - 18, capital, 2.4, FarLight, -3, 3);
        line(c, x + 18, ground, x + 18, capital, 1.2, FarLight, -3, 3);
        rect(c, x, capital + 6, 58, 12, Far, -3, 2);
        line(c, x - 29, capital + 12, x + 29, capital + 12, 2, Accent, -3, 4);
        rect(c, x, ground + 12, 52, 24, Far, -3, 2);
        triangle(c, x, capital + 40, 20, 56, Far, -3, 2);
        for (int side = -1; side <= 1; side += 2) triangle(c, x + side * 21, capital + 25, 11, 26, Far, -3, 2);
        // a lit slit window in each pillar
        double const wy = ground + ph * 0.6;
        blob(c, x, wy, 34, Glow, -3, 4);
        rect(c, x, wy - 4, 8, 34, Accent, -3, 5);
        triangle(c, x, wy + 19, 8, 13, Accent, -3, 5);
        line(c, x, wy - 21, x, wy + 24, 1.2, Line, -3, 6);
        for (double at = ground + 40; at < wy - 34; at += 34) diamond(c, x, at, 0.36, FarLight, -3, 4);

        double const next = x + bay, mid = x + bay / 2, apex = capital + height * 0.3;
        curve(c, x, capital + 8, x + bay * 0.08, apex, mid, apex + 12, 6, 11 * 1.0, Far, -3, 1);
        curve(c, next, capital + 8, next - bay * 0.08, apex, mid, apex + 12, 6, 11, Far, -3, 1);
        curve(c, x + 14, capital + 8, x + bay * 0.14, apex - 18, mid, apex - 8, 6, 1.6, FarLight, -3, 3);
        curve(c, next - 14, capital + 8, next - bay * 0.14, apex - 18, mid, apex - 8, 6, 1.6, FarLight, -3, 3);
        diamond(c, mid, apex + 12, 0.7, Far, -3, 2);
        diamond(c, mid, apex + 12, 0.32, Accent, -3, 4);
        if (column % 2 == 0) { // a slack chain with a lantern
            for (int i = 1; i < 18; ++i) {
                double const t = i / 18.0;
                double const cx = x + bay * t, cy = capital - 4 - 4 * 52 * t * (1 - t);
                diamond(c, cx, cy, i % 2 ? 0.26 : 0.18, FarLight, -3, 6);
            }
            double const ly = capital - 56;
            line(c, mid, ly, mid, ly - 18, 1.6, FarLight, -3, 6);
            blob(c, mid, ly - 30, 30, Glow, -3, 6);
            diamond(c, mid, ly - 30, 0.55, Far, -3, 7);
            diamond(c, mid, ly - 30, 0.24, Extra, -3, 8);
        }
    }

    // ---- rock teeth framing the floor and the sky ---------------------------
    static double const big[5] = { 0.26, 0.14, 0.2, 0.09, 0.16 };
    double const tooth = 62 * spread;
    double const sky = ground + height + 60;
    int i = 0;
    for (double x = a.minX - 20; x < a.maxX + tooth && !c.full(); x += tooth, ++i) {
        double const low = height * big[i % 5], high = height * big[(i + 2) % 5];
        double const mx = x + 31;
        triangle(c, x, ground + low / 2, 58, low, Fill, -1, 2);
        triangle(c, x + 27, ground + low * 0.2, 30, low * 0.45, Panel, -1, 4);
        triangle(c, mx, sky - high / 2, 58, high, Fill, -1, 2, 180);
        for (int side = -1; side <= 1; side += 2) { // a rim of light down both flanks
            line(c, x + side * 28, ground + 1, x, ground + low - 1, side < 0 ? 1.5 : 0.8, FarLight, -1, 3);
            line(c, mx + side * 28, sky - 1, mx, sky - high + 1, side < 0 ? 1.5 : 0.8, FarLight, -1, 3);
        }
        rect(c, x + 31, sky + 14, tooth + 4, 30, Fill, -1, 1);
    }

    // ---- one set piece in the middle of every stretch ------------------------
    int scene = 0;
    double const gap = 960 * spread;
    for (double x = a.minX + 360; x < a.maxX && !c.full(); x += gap, ++scene) {
        // centred between two pillars
        double const sx = a.minX - 30 + bay * (std::floor((x - a.minX + 30) / bay) + 0.5);
        double const sy = ground + height * 0.55;
        switch (scene % 4) {
            case 0: eye(c, sx, sy); break;
            case 1: skull(c, sx, sy - 10); break;
            case 2: sigil(c, sx, sy); break;
            default: sword(c, sx, sy); break;
        }
        // lightning striking down on both sides
        for (int side = -1; side <= 1; side += 2) {
            double px = sx + side * 150, py = sky;
            for (int k = 0; k < 6; ++k) {
                double const nx = px + 34 * (c.noise(sx, k + side * 10, 300) - 0.5);
                double const ny = py - height * (0.08 + 0.05 * c.noise(sx, k, 301));
                line(c, px, py, nx, ny, 2.2 - k * 0.3, Accent, -1, 5);
                if (k == 2) line(c, nx, ny, nx + side * 34, ny - 38, 1.4, Accent, -1, 5);
                px = nx;
                py = ny;
            }
            blob(c, px, py, 26, Glow, -1, 4);
        }
    }

    // ---- haze and rising embers ----------------------------------------------
    for (double x = a.minX; x < a.maxX + 150 && !c.full(); x += 210 * spread) {
        for (int k = 0; k < 2; ++k)
            blob(c, x + 90 * k, ground + 30 + 50 * c.noise(x, k, 302), 90 + 40 * c.noise(x, k, 303), Fog, -3, 13);
    }
    double const every = (110 - 40 * a.density) * spread;
    for (double x = a.minX; x < a.maxX && !c.full(); x += every) {
        for (int k = 0; k < 4; ++k) {
            double const ex = x + 26 * std::sin(k * 1.9 + x * 0.01);
            double const ey = ground + 40 + k * height * 0.2 + 30 * c.noise(x, k, 304);
            if (clearAround(c, ex, ey))
                piece(c, 1764, ex, ey, 0, 0.34 - k * 0.06, 0.34 - k * 0.06, k % 2 ? Extra : Line, -1, 6);
        }
    }
}

} // namespace deco
