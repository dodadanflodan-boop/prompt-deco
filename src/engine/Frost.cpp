// The blue ice art style: deep navy dark, shapes cut from blue light with white edges,
// towering arrow-shaped crystals with curling frost, glowing beads and violet webs.
#include "Art.hpp"
#include "Shapes.hpp"

namespace deco {
using namespace shapes;

namespace {

constexpr int kTri = 3628;   // 30 x 30 solid triangle
constexpr int kSoft = 3958;  // 32 x 32 soft round light
constexpr int kSpark = 3973; // 32 x 32 many-rayed spark
constexpr int kWeb = 3991;   // 32 x 32 spider web
constexpr int kCurl = 1058;  // 40 x 40 curling wisp
constexpr int kDrip = 1471;  // 30 x 13 ragged edge

void soft(Canvas const& c, double x, double y, double radius, Role role, int zLayer, int zOrder) {
    piece(c, kSoft, x, y, 0, radius / 13, radius / 13, role, zLayer, zOrder);
}

void solidTriangle(Canvas const& c, double x, double y, double w, double h, Role role, int zLayer, int zOrder,
                   double rotation = 0) {
    piece(c, kTri, x, y, rotation, w / 30, h / 30, role, zLayer, zOrder);
}

// A bright edge with a halo of light around it.
void edge(Canvas const& c, double x0, double y0, double x1, double y1, double thickness, int zLayer, int zOrder) {
    line(c, x0, y0, x1, y1, thickness * 4, Glow, zLayer, zOrder);
    line(c, x0, y0, x1, y1, thickness, Line, zLayer, zOrder + 2);
}

void bead(Canvas const& c, double x, double y, double size, int zLayer, int zOrder) {
    soft(c, x, y, size * 3.2, Glow, zLayer, zOrder);
    piece(c, 3621, x, y, 0, size / 30, size / 30, Extra, zLayer, zOrder + 1);
}

bool openSpace(std::function<bool(int, int)> const& solid, double from, double to, double fixed, bool alongX) {
    for (double at = from + 7.5; at < to; at += 15) {
        double const x = alongX ? at : fixed, y = alongX ? fixed : at;
        if (!solid(int(std::floor(x / 15)), int(std::floor(y / 15)))) return true;
    }
    return false;
}

// One pointed crystal: layered blue faces, white edges, a ladder of chevrons up the
// middle, beads, frost curling off the sides and icicles at the foot.
void spire(Canvas const& c, double x, double ground, double width, double height, int salt) {
    double const shoulder = ground + height * 0.42, top = ground + height;
    double const l = x - width / 2, r = x + width / 2;

    soft(c, x, ground + height * 0.55, width * 0.9, Fog, -3, 2);
    // head and legs as solid faces, each one darker or lighter than the next
    solidTriangle(c, x, (shoulder + top) / 2, width, top - shoulder, Rock, -3, 4);
    solidTriangle(c, x, shoulder + (top - shoulder) * 0.34, width * 0.62, (top - shoulder) * 0.66, RockLight, -3, 5);
    solidTriangle(c, x, shoulder + (top - shoulder) * 0.2, width * 0.34, (top - shoulder) * 0.38, Panel, -3, 6);
    for (int side = -1; side <= 1; side += 2) {
        double const foot = x + side * width * 0.3;
        solidTriangle(c, foot, (ground + shoulder) / 2 + 6, width * 0.36, shoulder - ground + 24, Panel, -3, 4,
                      side * 6);
        solidTriangle(c, foot, ground + (shoulder - ground) * 0.36, width * 0.16, (shoulder - ground) * 0.72, Rock,
                      -3, 5, side * 6);
    }

    // white edges
    double const e = std::clamp(width / 80, 1.2, 2.6);
    edge(c, x, top, l, shoulder, e, -3, 8);
    edge(c, x, top, r, shoulder, e, -3, 8);
    edge(c, x, top - height * 0.22, x - width * 0.3, shoulder, e * 0.7, -3, 8);
    edge(c, x, top - height * 0.22, x + width * 0.3, shoulder, e * 0.7, -3, 8);
    edge(c, l, shoulder, x - width * 0.16, shoulder - 6, e * 0.7, -3, 8);
    edge(c, r, shoulder, x + width * 0.16, shoulder - 6, e * 0.7, -3, 8);
    for (int side = -1; side <= 1; side += 2) {
        edge(c, x + side * width * 0.16, shoulder - 6, x + side * width * 0.5, ground, e, -3, 8);
        edge(c, x + side * width * 0.07, shoulder - 30, x + side * width * 0.16, ground, e * 0.7, -3, 8);
    }

    // chevrons climbing the middle
    for (int i = 0; i < 6; ++i) {
        double const at = shoulder - 20 + i * (top - shoulder) * 0.115;
        double const half = std::max(5.0, width * 0.13 * (1 - i / 7.0));
        line(c, x - half, at - half * 0.7, x, at, 1.3, i % 2 ? Accent : LeafLight, -3, 11);
        line(c, x, at, x + half, at - half * 0.7, 1.3, i % 2 ? Accent : LeafLight, -3, 11);
    }
    // strings of beads inside the faces
    for (int side = -1; side <= 1; side += 2)
        for (int i = 1; i <= (width > 100 ? 6 : 0); ++i) {
            double const k = i / 7.0;
            bead(c, x + side * width * 0.36 * (1 - k), shoulder + (top - shoulder) * k * 0.78, 3 + (i % 3), -3, 12);
        }
    // curling frost clinging to the edges
    for (int i = 0; i < (width > 100 ? 7 : 0); ++i) {
        double const side = i % 2 ? 1 : -1;
        double const k = 0.1 + 0.75 * c.noise(x, i, salt);
        double px, py;
        if (i < 4) {
            px = x + side * width * 0.5 * (1 - k);
            py = shoulder + (top - shoulder) * k;
        } else {
            px = x + side * width * (0.5 - 0.34 * k);
            py = ground + (shoulder - ground) * k;
        }
        double const s = 0.55 + 0.6 * c.noise(x, i, salt + 1);
        piece(c, kCurl, px, py, side * 40 + 80 * c.noise(x, i, salt + 2), s, s, LeafLight, -3, 13);
        piece(c, kCurl, px + side * 7, py - 9, side * 150, s * 0.6, s * 0.6, Accent, -3, 13);
        piece(c, 2033, px - side * 4, py + 4, side * (55 + 40 * c.noise(x, i, salt + 3)), s * 0.4, s * 0.45,
              Extra, -3, 12);
    }
    // violet webs on the outside
    for (int i = 0; i < (width > 100 ? 5 : 0); ++i) {
        double const side = i % 2 ? 1 : -1, k = i / 5.5;
        double const px = x + side * (width * 0.5 * (1 - k) + 16), py = shoulder + (top - shoulder) * k;
        soft(c, px, py, 22, Leaf, -3, 3);
        piece(c, kWeb, px, py, 60 * i, 1.5, 1.5, Leaf, -3, 7);
        bead(c, px - side * 5, py - 3, 3, -3, 7);
    }
    piece(c, kSpark, x, top, 0, 2.6, 2.6, Line, -3, 14);
    piece(c, kSpark, l, shoulder, 0, 1.6, 1.6, Line, -3, 14);
    piece(c, kSpark, r, shoulder, 0, 1.6, 1.6, Line, -3, 14);
    soft(c, x, top, 40, Glow, -3, 10);
}

} // namespace

void drawFrostBlock(Canvas const& c, LayoutObject const& o, std::function<bool(int, int)> const& solid) {
    double const w = o.w, h = o.h, x = o.x, y = o.y;
    double const l = x - w / 2, r = x + w / 2, b = y - h / 2, t = y + h / 2;
    rect(c, x, y, w, h, Fill, 5, 8);
    if (w < 22 || h < 22) {
        line(c, l, t - 1.6, r, t - 1.6, 3, Line, 5, 15);
        line(c, l, y - 1, r, y - 1, 2, Accent, 5, 14);
        return;
    }
    bool const top = openSpace(solid, l, r, t + 7.5, true);
    bool const bottom = b > 1 && openSpace(solid, l, r, b - 7.5, true);
    bool const left = openSpace(solid, b, t, l - 7.5, false);
    bool const right = openSpace(solid, b, t, r + 7.5, false);
    // light pooling in from every open side
    auto glowEdge = [&](double gx, double gy, double rotation, double len) {
        piece(c, 503, gx, gy, rotation, len / 30, std::min(w, h) / 30, Panel, 5, 9);
    };
    if (top) glowEdge(x, t - std::min(w, h) / 3, 180, w);
    if (bottom) glowEdge(x, b + std::min(w, h) / 3, 0, w);
    if (left) glowEdge(l + std::min(w, h) / 3, y, 90, h);
    if (right) glowEdge(r - std::min(w, h) / 3, y, 270, h);
    if (top) { edge(c, l, t - 1.6, r, t - 1.6, 2.4, 5, 14); line(c, l, t - 6, r, t - 6, 1, Accent, 5, 15); }
    if (bottom) {
        edge(c, l, b + 1.6, r, b + 1.6, 2.4, 5, 14);
        piece(c, kDrip, x, b - 4, 0, w / 30, 0.8 + 0.7 * c.noise(x, y, 900), LeafLight, 1, 6);
    }
    if (left) edge(c, l + 1.6, b, l + 1.6, t, 2.4, 5, 14);
    if (right) edge(c, r - 1.6, b, r - 1.6, t, 2.4, 5, 14);
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sy = -1; sy <= 1; sy += 2)
            if ((sx < 0 ? left : right) && (sy < 0 ? bottom : top))
                piece(c, kSpark, x + sx * (w / 2 - 2), y + sy * (h / 2 - 2), 0, 0.9, 0.9, Line, 5, 18);

    int const col = int(std::floor(x / 30)), row = int(std::floor(y / 30));
    double const s = std::min({ w, h, 30.0 }) / 30;
    switch ((((col + row) % 3) + 3) % 3) {
        case 0:
            for (int i = 0; i < 2; ++i) {
                double const at = y - 4 * s + i * 8 * s;
                line(c, x - 8 * s, at - 4 * s, x, at + 3 * s, 1.3, i ? LeafLight : Accent, 5, 12);
                line(c, x, at + 3 * s, x + 8 * s, at - 4 * s, 1.3, i ? LeafLight : Accent, 5, 12);
            }
            break;
        case 1:
            bead(c, x, y, 4 * s, 5, 11);
            piece(c, 1755, x, y, 45, 0.5 * s, 0.5 * s, Accent, 5, 12);
            break;
        default:
            piece(c, kCurl, x, y, 360 * c.noise(x, y, 901), 0.5 * s, 0.5 * s, RockLight, 5, 11);
            break;
    }
}

void drawFrostSpike(Canvas const& c, LayoutObject const& spike) {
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
        double const d = 30 * sx;
        soft(c, spike.drawX, spike.drawY, d, Glow, 3, 1);
        for (int i = 0; i < 3; ++i)
            piece(c, kCurl, spike.drawX, spike.drawY, i * 120, d * 1.5 / 40, d * 1.5 / 40, LeafLight, 3, 3);
        circle(c, spike.drawX, spike.drawY, d * 0.56, Line, 3, 4);
        return;
    }
    if (spike.spike == 5) {
        for (int i = -1; i <= 1; ++i) {
            double const tall = i ? 0.8 : 1.0;
            part(kTri, i * 9.5, -15 * (1 - tall), 0.42, tall, Line, 7, 20);
            part(kTri, i * 9.5, -15 * (1 - tall) - tall * 2, 0.22, tall * 0.7, RockLight, 7, 21);
        }
        return;
    }
    static double const heights[4] = { 30, 13.5, 19, 12 };
    static double const widths[4] = { 30, 30, 20, 12.5 };
    int const kind = std::clamp(spike.spike, 1, 4) - 1;
    double const kx = widths[kind] / 30, ky = heights[kind] / 30;
    part(503, 0, 0, kx * 1.6, ky * 1.6, Glow, 3, 2);
    part(kTri, 0, 0, kx, ky, Line, 7, 20);
    part(kTri, 0, -heights[kind] * 0.07, kx * 0.74, ky * 0.74, Rock, 7, 21);
    part(kTri, 0, -heights[kind] * 0.16, kx * 0.44, ky * 0.46, Accent, 7, 22);
    part(kTri, 0, -heights[kind] * 0.24, kx * 0.2, ky * 0.24, Line, 7, 23);
}

void drawFrostWorld(Canvas const& c, Area const& a, double spread) {
    double const ground = std::max(a.base - 30, 0.0);
    double const height = std::clamp(a.top - ground, 300.0, 520.0);
    double const end = a.maxX + 120;

    // ---- a dark cavern far behind ----------------------------------------------
    int i = 0;
    for (double x = a.minX - 40; x < end && !c.full(); x += 120 * spread, ++i) {
        double const tall = 60 + 150 * c.noise(x, 0, 910);
        solidTriangle(c, x, ground + tall / 2, 150, tall, Deep1, -3, 0, 12 * (c.noise(x, 0, 911) - 0.5));
        double const drop = 40 + 120 * c.noise(x, 0, 912);
        solidTriangle(c, x + 60, ground + height + 60 - drop / 2, 110, drop, Deep1, -3, 0, 180);
        if (i % 3 == 0) soft(c, x, ground + height * c.noise(x, 0, 913), 150, Fog, -3, 1);
    }

    // ---- the great crystals and their small companions -------------------------
    i = 0;
    for (double x = a.minX + 260; x < end && !c.full(); x += 560 * spread, ++i) {
        spire(c, x, ground, 190 + 20 * (i % 3), height * (i % 2 ? 0.78 : 0.94), 920 + i % 4 * 5);
        spire(c, x - 190 * spread, ground, 60, height * 0.34, 940);
    }

    // ---- ground: a lit line of ice with small shards ----------------------------
    for (double x = a.minX; x < end && !c.full(); x += (48 - 20 * a.density) * spread) {
        if (c.blocked(int(std::floor(x / 15)), int(std::floor((ground + 8) / 15)))) continue;
        double const tall = 8 + 26 * c.noise(x, 0, 950);
        double const lean = 30 * (c.noise(x, 0, 951) - 0.5);
        solidTriangle(c, x, ground + tall / 2, 10 + tall * 0.25, tall, c.noise(x, 0, 952) < 0.5 ? Rock : RockLight,
                      -1, 6, lean);
        line(c, x - 2, ground + 2, x + std::sin(lean * kPi / 180) * tall / 2, ground + tall - 1, 1, LeafLight, -1, 7);
        if (c.noise(x, 0, 953) < 0.2) bead(c, x + 14, ground + tall + 8, 3, -1, 8);
    }

    // ---- drifting snow and stars -------------------------------------------------
    for (double x = a.minX; x < end && !c.full(); x += (30 - 16 * a.density) * spread) {
        double const y = ground + 20 + height * c.noise(x, 0, 960);
        if (!clearAround(c, x, y)) continue;
        double const r = c.noise(x, 0, 961);
        if (r < 0.06) piece(c, kSpark, x, y, 0, 0.8, 0.8, Line, -1, 2);
        else if (r < 0.3) soft(c, x, y, 4 + 20 * r, Glow, -1, 2);
        else piece(c, 3621, x, y, 0, 0.05 + 0.08 * r, 0.05 + 0.08 * r, r < 0.7 ? Accent : Extra, -1, 2);
    }
}

} // namespace deco
