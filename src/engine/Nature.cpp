// The layered nature art style: faceted rock terrain with grass and hanging plants, and a
// deep background built in layers, from pale distant trunks to dark foliage up close.
// Colour carries the depth: every layer has its own shade, and every stretch of the level
// its own set of shades.
#include "Art.hpp"
#include "Shapes.hpp"

namespace deco {
using namespace shapes;

namespace {

// Game artwork used here (native sizes in level units).
constexpr int kHang = 2987;    // 30 x 30 hanging leaves (also 2988, 2989)
constexpr int kBloom = 3899;   // 16 x 16 round petalled flower
constexpr int kLeaf = 3946;    // 16 x 16 single leaf, stem bottom-left
constexpr int kBlade = 3876;   // 16 x 16 slanted oval
constexpr int kTuftA = 3918;   // 16 x 16 grass burst (also 3919, 3920)
constexpr int kSoft = 3958;    // 32 x 32 soft round light
constexpr int kRing = 3961;    // 32 x 32 soft ring
constexpr int kSwirl = 3979;   // 32 x 32 spiral
constexpr int kPuff = 3984;    // 32 x 32 soft-edged cloud, used for leaf masses and mist
constexpr int kRock = 1769;    // 30 x 30 faceted rock face (also 1770, 1771, 1772)
constexpr int kDrip = 1471;    // 30 x 13 ragged edge, used for moss hanging over a ledge
constexpr int kCliff = 1621;   // 10 x 30 rocky side edge (also 1623, 1625)
constexpr int kShelf = 1629;   // 30 x 12 rock ledge (also 1630, 1631)
constexpr int kBoulder = 1473; // 32 x 15 rock mound
constexpr int kStone = 1496;   // 21 x 16 rock mound
constexpr int kCrystal = 3086; // 28 x 25 (also 3088)
constexpr int kVine = 1699;    // 19 x 30 soft wavy stroke

bool openSpace(std::function<bool(int, int)> const& solid, double from, double to, double fixed, bool alongX) {
    for (double at = from + 7.5; at < to; at += 15) {
        double const x = alongX ? at : fixed, y = alongX ? fixed : at;
        if (!solid(int(std::floor(x / 15)), int(std::floor(y / 15)))) return true;
    }
    return false;
}

bool taken(Canvas const& c, double x, double y) {
    return c.blocked(int(std::floor(x / 15)), int(std::floor(y / 15)));
}

int pick(Canvas const& c, double x, double y, int salt, int count) {
    return std::min(count - 1, int(c.noise(x, y, salt) * count));
}

void soft(Canvas const& c, double x, double y, double radius, Role role, int zLayer, int zOrder) {
    piece(c, kSoft, x, y, 0, radius / 13, radius / 13, role, zLayer, zOrder);
}

// A leaf whose tip points `heading` degrees clockwise from up.
void leaf(Canvas const& c, double x, double y, double heading, double scale, Role role, int zLayer, int zOrder) {
    piece(c, kLeaf, x, y, heading - 45, scale, scale, role, zLayer, zOrder);
}

// A clump of foliage: soft masses inside, a ragged rim of separate leaves outside, and a
// few leaves catching the light on the upper side.
void foliage(Canvas const& c, double x, double y, double rx, double ry, Role mass, Role lit, int zLayer,
             int zOrder, int leaves) {
    for (int i = 0; i < 3; ++i) {
        double const dx = (i - 1) * rx * 0.55, dy = (c.noise(x, y + i, 700) - 0.5) * ry * 0.5;
        double const s = (i == 1 ? 1.15 : 0.85);
        piece(c, kPuff, x + dx, y + dy, 90 * pick(c, x, y + i, 701, 4), rx * s / 17, ry * s / 14, mass, zLayer, zOrder);
    }
    for (int i = 0; i < leaves; ++i) {
        double const a = 2 * kPi * (i + 0.6 * c.noise(x + i, y, 702)) / leaves;
        double const reach = 0.82 + 0.3 * c.noise(x + i, y, 703);
        double const px = x + std::sin(a) * rx * reach, py = y + std::cos(a) * ry * reach;
        double const s = 0.8 + 0.8 * c.noise(x + i, y, 704) + rx / 140;
        bool const bright = std::cos(a) > 0.35 && i % 2 == 0;
        leaf(c, px, py, a * 180 / kPi + 30 * (c.noise(x + i, y, 705) - 0.5), s, bright ? lit : mass, zLayer,
             zOrder + 1);
    }
}

// A vine hanging down from (x, y) with leaves along it.
void vine(Canvas const& c, double x, double y, double length, Role stem, Role leafRole, int zLayer, int zOrder,
          double scale) {
    int const parts = std::max(1, int(length / (25 * scale)));
    for (int i = 0; i < parts; ++i)
        piece(c, kVine, x, y - (i + 0.5) * 25 * scale, i % 2 ? 180 : 0, 0.34 * scale, scale, stem, zLayer, zOrder);
    for (int i = 0; i <= parts; ++i) {
        double const side = i % 2 ? 1 : -1;
        leaf(c, x + side * 5 * scale, y - i * 25 * scale + 6, side * (112 + 30 * c.noise(x, i, 706)),
             (i == parts ? 0.9 : 0.62) * scale, leafRole, zLayer, zOrder + 1);
    }
}

// A bending, tapering branch: a quadratic curve drawn as overlapping pieces.
void limb(Canvas const& c, double x0, double y0, double mx, double my, double x1, double y1, double from,
          double to, Role role, int zLayer, int zOrder) {
    int const parts = 6;
    double px = x0, py = y0;
    for (int i = 1; i <= parts; ++i) {
        double const t = double(i) / parts, u = 1 - t;
        double const nx = u * u * x0 + 2 * u * t * mx + t * t * x1, ny = u * u * y0 + 2 * u * t * my + t * t * y1;
        double const wide = from + (to - from) * (t - 0.5 / parts);
        line(c, px, py, nx, ny, wide, role, zLayer, zOrder);
        if (i < parts) disc(c, nx, ny, wide * 0.96, role, zLayer, zOrder);
        px = nx;
        py = ny;
    }
}

// A trunk that curves as it rises, spreads into roots and puts out two boughs.
void trunk(Canvas const& c, double x, double ground, double height, double width, Role wood, Role edge,
           Role leaves, Role lit, int zLayer, int zOrder, int leafCount) {
    double const lean = (c.noise(x, 1, 710) - 0.5) * 80;
    double const bend = (c.noise(x, 2, 710) - 0.5) * 90;
    double const topX = x + lean, topY = ground + height;
    limb(c, x, ground, x + bend, ground + height * 0.55, topX, topY, width, width * 0.55, wood, zLayer, zOrder);
    for (int side = -1; side <= 1; side += 2) {
        limb(c, x + side * width * 0.2, ground + height * 0.16, x + side * width * 0.5, ground + 8,
             x + side * width * 1.15, ground - 2, width * 0.34, width * 0.1, wood, zLayer, zOrder);
        double const at = 0.48 + 0.2 * c.noise(x, side, 711);
        double const u = 1 - at;
        double const bx = u * u * x + 2 * u * at * (x + bend) + at * at * topX, by = ground + height * at;
        double const reach = 55 + 70 * c.noise(x, side, 712);
        limb(c, bx, by, bx + side * reach * 0.5, by + reach * 0.15, bx + side * reach, by + reach * 0.7,
             width * 0.34, width * 0.1, wood, zLayer, zOrder);
        if (leafCount > 0)
            foliage(c, bx + side * reach, by + reach * 0.75, 30 + reach * 0.3, 22 + reach * 0.16, leaves, lit,
                    zLayer, zOrder + 2, leafCount);
    }
    // bark catching the light
    limb(c, x - width * 0.26, ground + 14, x + bend - width * 0.22, ground + height * 0.55,
         topX - width * 0.12, topY - 10, width * 0.11, width * 0.05, edge, zLayer, zOrder + 1);
    if (leafCount > 0) foliage(c, topX, topY, 80 + width, 46, leaves, lit, zLayer, zOrder + 2, leafCount + 4);
}

// A standing stack of rock with a grassy head.
void pillar(Canvas const& c, double x, double ground, double height, double width, Role rock, Role grass,
            Role lit, int zLayer, int zOrder) {
    double const step = width * 0.72;
    int const count = std::clamp(int(height / step), 2, 8);
    for (int i = 0; i < count; ++i) {
        double const w = width * (1.12 - 0.3 * i / count + 0.2 * (c.noise(x, i, 720) - 0.5));
        double const px = x + 14 * (c.noise(x, i, 721) - 0.5), py = ground + (i + 0.5) * step;
        piece(c, kRock + pick(c, x, i, 722, 4), px, py, 0, w / 30, step * 1.08 / 30, rock, zLayer, zOrder);
        for (int side = -1; side <= 1; side += 2)
            piece(c, kCliff + 2 * pick(c, x + side, i, 723, 3), px + side * (w / 2 + 2), py, side < 0 ? 0 : 180,
                  1.2, step / 30, rock, zLayer, zOrder + 1);
        if (c.noise(x, i, 724) < 0.35) {
            piece(c, kShelf + pick(c, x, i, 725, 3), px + w * 0.45, py + step * 0.3, 0, 1.4, 1.2, rock, zLayer, zOrder + 2);
            piece(c, kDrip, px + w * 0.55, py + step * 0.38, 0, 1.2, 0.8, grass, zLayer, zOrder + 3);
        }
    }
    double const top = ground + count * step;
    piece(c, kBoulder, x, top + 9, 0, width / 30, 1.4, rock, zLayer, zOrder + 2);
    piece(c, kDrip, x, top + 4, 0, width * 1.1 / 30, 1.4, grass, zLayer, zOrder + 3);
    for (int i = 0; i < 4; ++i)
        piece(c, kTuftA + pick(c, x, i, 726, 3), x + (i - 1.5) * width * 0.22, top + 20, 0, 1.3, 1.1,
              i % 2 ? grass : lit, zLayer, zOrder + 4);
    vine(c, x - width * 0.45, top, 40 + 60 * c.noise(x, 0, 727), grass, lit, zLayer, zOrder + 4, 1);
}

// A twisted creeper: two strands winding round each other, with leaves where they cross.
void twist(Canvas const& c, double x, double top, double length, Role strand, Role leafRole, int zLayer, int zOrder) {
    int const parts = std::clamp(int(length / 11), 4, 40);
    for (int side = -1; side <= 1; side += 2) {
        double px = x, py = top;
        for (int i = 1; i <= parts; ++i) {
            double const nx = x + side * 7 * std::sin(i * kPi / 3), ny = top - length * i / parts;
            line(c, px, py, nx, ny, 3.2, strand, zLayer, zOrder);
            px = nx;
            py = ny;
        }
    }
    for (int i = 3; i <= parts; i += 3)
        leaf(c, x + (i % 2 ? 8 : -8), top - length * i / parts, i % 2 ? 115 : 245, 0.9, leafRole, zLayer, zOrder + 1);
}

// A hazy slab of rock far off, bearded with moss. No bright lip: it must not look like ground.
void island(Canvas const& c, double x, double y, double width, Role rock, Role moss, Role lit, int zLayer,
            int zOrder) {
    int const parts = std::max(3, int(width / 34));
    double const step = width / parts;
    for (int i = 0; i < parts; ++i) {
        double const px = x - width / 2 + (i + 0.5) * step;
        double const deep = 20 + 26 * (1 - std::abs(2.0 * i / (parts - 1) - 1)) + 10 * c.noise(x, i, 730);
        piece(c, kRock + pick(c, x, i, 731, 4), px, y - deep / 2, 0, step * 1.12 / 30, deep / 30, rock, zLayer, zOrder);
        piece(c, kDrip, px, y - deep - 3, 0, step * 1.1 / 30, 0.9, rock, zLayer, zOrder);
        piece(c, kDrip, px, y - 6, 0, step * 1.15 / 30, 1.0 + 0.5 * c.noise(x, i, 732), moss, zLayer, zOrder + 2);
        piece(c, kTuftA + pick(c, x, i, 733, 3), px, y + 7, 0, 1.2, 0.9, i % 2 ? moss : lit, zLayer, zOrder + 2);
    }
    vine(c, x - width * 0.3, y - 30, 30 + 40 * c.noise(x, 0, 734), moss, lit, zLayer, zOrder + 1, 0.9);
    vine(c, x + width * 0.26, y - 30, 24 + 40 * c.noise(x, 0, 735), moss, moss, zLayer, zOrder + 1, 0.8);
}

// A still pool with lily pads and water flowers.
void pool(Canvas const& c, double x, double ground, double width) {
    rect(c, x, ground + 5, width, 12, FarLight, -1, 9);
    soft(c, x, ground + 12, width * 0.4, Glow, -1, 9);
    for (int i = 0; i < 6; ++i) {
        double const px = x - width / 2 + (i + 0.5) * width / 6 + 10 * (c.noise(x, i, 740) - 0.5);
        double const py = ground + 2 + 8 * c.noise(x, i, 741);
        piece(c, 3621, px, py, 0, 0.55, 0.15, Leaf, -1, 10);
        if (i % 3 == 1)
            for (int k = -1; k <= 1; ++k) leaf(c, px + k * 3, py + 6, k * 45, 0.55, Accent, -1, 11);
    }
}

} // namespace

void drawWildBlock(Canvas const& c, LayoutObject const& o, std::function<bool(int, int)> const& solid) {
    double const w = o.w, h = o.h, x = o.x, y = o.y;
    double const l = x - w / 2, r = x + w / 2, b = y - h / 2, t = y + h / 2;
    if (w < 22 || h < 22) { // thin platforms become mossy ledges
        piece(c, kShelf + pick(c, x, y, 730, 3), x, y, 0, w / 30, h / 12, RockLight, 5, 12);
        line(c, l, t - 1.4, r, t - 1.4, 2.8, LeafLight, 5, 15);
        piece(c, kDrip, x, t - 7, 0, w / 30, 0.7, Leaf, 5, 14);
        return;
    }
    bool const top = openSpace(solid, l, r, t + 7.5, true);
    bool const bottom = b > 1 && openSpace(solid, l, r, b - 7.5, true);
    bool const left = openSpace(solid, b, t, l - 7.5, false);
    bool const right = openSpace(solid, b, t, r + 7.5, false);
    bool const surface = top || bottom || left || right;

    // solid backing, then a faceted rock face exactly the size of the hitbox
    rect(c, x, y, w, h, Fill, 5, 8);
    // turned and mirrored from block to block so no two neighbours repeat
    double const turn = surface || std::abs(w - h) > 0.5 ? 0 : 90.0 * pick(c, x, y, 749, 4);
    c.add({ kRock + pick(c, x, y, 731, 4), x, y, turn, w / 30, h / 30, c.noise(x, y, 745) < 0.5, false, RockLight, 5, 9 });
    if (!surface && c.noise(x, y, 746) < 0.3) // a patch of shade or a buried stone, deep inside the mass
        piece(c, kStone, x, y - 3, 0, 0.9, 0.9, Rock, 5, 10);
    else if (c.noise(x, y, 747) < 0.12) // creeping moss
        for (int i = 0; i < 3; ++i)
            leaf(c, x - 8 + i * 8, y + 6 * (c.noise(x, i, 748) - 0.5), 100 + 70 * i, 0.55, Leaf, 5, 11);
    if (left) piece(c, kCliff + 2 * pick(c, x, y, 732, 3), l + 4, y, 0, 0.8, h / 30, RockLight, 5, 11);
    if (right) piece(c, kCliff + 2 * pick(c, x, y, 733, 3), r - 4, y, 180, 0.8, h / 30, Rock, 5, 11);

    int const col = int(std::floor(x / 30));
    if (top) {
        // moss spilling over the edge and a clear bright lip to run on
        piece(c, kDrip, x, t - 6, 0, w / 30, 1.0, Leaf, 5, 13);
        line(c, l, t - 1.5, r, t - 1.5, 3, LeafLight, 5, 16);
        if (c.noise(x, y, 734) < 0.4)
            piece(c, kHang + ((col % 3) + 3) % 3, x + 8 * (c.noise(x, y, 735) - 0.5), t - 13, 0, w / 42, 0.62,
                  Leaf, 5, 12);
        // growth on top, only where nothing stands there
        for (int i = -1; i <= 1; i += 2) {
            double const gx = x + i * w * 0.24;
            if (taken(c, gx, t + 7) || c.noise(gx, y, 736) > 0.72) continue;
            double const s = 0.5 + 0.35 * c.noise(gx, y, 737);
            piece(c, kTuftA + pick(c, gx, y, 738, 3), gx, t + 6.5 * s, 0, s * 1.2, s,
                  c.noise(gx, y, 739) < 0.5 ? LeafLight : Leaf, 5, 17);
        }
        if (c.noise(x, y, 740) < 0.09 && !taken(c, x, t + 10)) {
            line(c, x, t, x + 2, t + 9, 1.2, Leaf, 5, 17);
            piece(c, kBloom, x + 2, t + 11, 0, 0.55, 0.55, Accent, 5, 18);
            piece(c, 1764, x + 2, t + 11, 0, 0.3, 0.3, Line, 5, 19);
        }
    }
    if (bottom) {
        piece(c, kDrip, x, b - 3, 0, w / 30, 0.9 + 0.6 * c.noise(x, y, 741), Deep3, 1, 6);
        double const r2 = c.noise(x, y, 742);
        if (r2 < 0.24 && openSpace(solid, l, r, b - 37, true) && !taken(c, x, b - 30))
            vine(c, x + 6, b - 5, 30 + 70 * c.noise(x, y, 743), Deep3, Leaf, 1, 7, 0.8);
        else if (r2 < 0.5 && !taken(c, x, b - 15))
            piece(c, kHang + ((col % 3) + 3) % 3, x, b - 9, 0, w / 34, 0.6, Deep3, 1, 5);
        else if (r2 > 0.9 && !taken(c, x, b - 15)) {
            soft(c, x, b - 9, 20, Glow, 1, 4);
            piece(c, 3088, x, b - 9, 180, 0.6, 0.7, Extra, 1, 8);
        }
    }
    if ((left || right) && c.noise(x, y, 744) < 0.3) {
        double const side = left ? -1 : 1, at = x + side * (w / 2 - 2);
        for (int i = 0; i < 3; ++i)
            leaf(c, at + (i % 2 ? 2 : -1), y + 9 - i * 9, side * (105 + 25 * i), 0.6, i % 2 ? LeafLight : Leaf, 5, 14);
    }
}

void drawWildSlope(Canvas const& c, double ax, double ay, double bx, double by) {
    line(c, ax, ay, bx, by, 4, LeafLight, 5, 16);
    line(c, ax, ay - 4, bx, by - 4, 6, Leaf, 5, 13);
    double const length = std::hypot(bx - ax, by - ay);
    int const count = std::clamp(int(length / 13), 1, 16);
    for (int i = 0; i < count; ++i) {
        double const k = (i + 0.5) / count;
        leaf(c, ax + (bx - ax) * k, ay + (by - ay) * k - 7, 150 + 60 * (i % 2), 0.7, i % 2 ? Leaf : Deep3, 5, 14);
    }
}

// Hazards become bright crystals. Their colour is the same kind in every part of the level
// and used for nothing else up close, so they always stand out from the plants.
void drawWildSpike(Canvas const& c, LayoutObject const& spike) {
    double const angle = spike.rotation * kPi / 180;
    double const flip = spike.flipY ? -1 : 1;
    double const sx = spike.drawScaleX, sy = spike.drawScaleY;
    auto part = [&](int id, double u, double v, double kx, double ky, Role role, int zLayer, int zOrder,
                    double turn = 0) {
        double const du = u * sx * (spike.flipX ? -1 : 1), dv = v * sy * flip;
        c.add({ id, spike.drawX + du * std::cos(angle) + dv * std::sin(angle),
                spike.drawY - du * std::sin(angle) + dv * std::cos(angle), spike.rotation + turn, kx * sx, ky * sy,
                spike.flipX, spike.flipY, role, zLayer, zOrder });
    };
    if (spike.spike == 6) { // saws sit in a wreath of thorns; the blade stays on top
        double const d = 30 * sx;
        blob(c, spike.drawX, spike.drawY, d * 0.85, Glow, 3, 1);
        circle(c, spike.drawX, spike.drawY, d * 0.56, LeafLight, 3, 4);
        for (int i = 0; i < 10; ++i) {
            double const a = i * kPi / 5;
            triangle(c, spike.drawX + std::sin(a) * d * 0.62, spike.drawY + std::cos(a) * d * 0.62, d * 0.12,
                     d * 0.24, Extra, 3, 3, i * 36 + 20);
        }
        return;
    }
    if (spike.spike == 5) {
        for (int i = -1; i <= 1; ++i) {
            double const tall = i ? 0.8 : 1.0;
            part(1889, i * 9.5, -15 * (1 - tall), 0.46, tall * 1.04, Fill, 7, 19);
            part(1889, i * 9.5, -15 * (1 - tall) - tall, 0.36, tall * 0.92, Extra, 7, 20);
            part(1889, i * 9.5, -15 * (1 - tall) - tall * 4, 0.16, tall * 0.62, Line, 7, 21);
        }
        return;
    }
    static int const ids[4] = { 1889, 1890, 1891, 1892 };
    static double const heights[4] = { 30, 13.5, 19, 12 };
    static double const widths[4] = { 30, 30, 20, 12.5 };
    int const kind = std::clamp(spike.spike, 1, 4) - 1;
    double const h = heights[kind], w = widths[kind];
    part(503, 0, 0, w * 1.6 / 30, h * 1.6 / 30, Glow, 3, 2);
    part(ids[kind], 0, 0.8, 1.14, 1.14, Fill, 7, 19);             // dark rim against any background
    part(ids[kind], 0, 0, 1, 1, Line, 7, 20);
    part(ids[kind], 0, -h / 6 * 0.22, 0.78, 0.78, Extra, 7, 21);
    part(ids[kind], w * 0.1, -h / 6 * 0.5, 0.3, 0.62, Line, 7, 22); // the shine on one facet
    for (int side = -1; side <= 1; side += 2)                       // small shards at the root
        part(1889, side * w * 0.43, -h * 0.36, w * 0.2 / 30, h * 0.34 / 30, Extra, 7, 23, side * 24);
}

void drawWildOrb(Canvas const& c, LayoutObject const& o) {
    soft(c, o.x, o.y, 34, Glow, 3, 1);
    for (int side = -1; side <= 1; side += 2) // a pair of leaves cupping the orb
        for (int i = 0; i < 3; ++i) {
            double const heading = side * (58 + 36 * i), a = heading * kPi / 180;
            double const s = 1.7 - 0.3 * std::abs(i - 1);
            leaf(c, o.x + std::sin(a) * 23, o.y + std::cos(a) * 23, heading, s, i == 1 ? LeafLight : Leaf, 3, 3);
        }
    piece(c, kRing, o.x, o.y, 0, 1.6, 1.6, Line, 3, 4);
}

void drawWildWorld(Canvas const& c, Area const& a, double spread) {
    double const ground = std::max(a.base - 30, 0.0);
    double const height = std::clamp(a.top - ground, 300.0, 540.0);
    double const sky = ground + height + 40;
    double const end = a.maxX + 120;
    int const leaves = a.density > 0.6 ? 13 : (a.density > 0.25 ? 10 : 7);
    int i = 0;

    // ---- light behind everything ---------------------------------------------
    for (double x = a.minX + 320; x < end && !c.full(); x += 900 * spread) {
        soft(c, x, ground + height * 0.6, 260, Fog, -3, 0);
        soft(c, x, ground + height * 0.62, 150, Glow, -3, 0);
    }

    // ---- far layer: hazy crowns and thin trunks --------------------------------
    i = 0;
    for (double x = a.minX - 40; x < end && !c.full(); x += 150 * spread, ++i) {
        piece(c, kPuff, x, ground + 6, 0, 7 + 3 * c.noise(x, 0, 750), 4 + 2 * c.noise(x, 0, 751), Deep1, -3, 2);
        trunk(c, x + 80 * c.noise(x, 0, 752), ground, height * (0.82 + 0.2 * c.noise(x, 0, 753)),
              11 + 14 * c.noise(x, 0, 754), Deep1, Far, Deep1, Far, -3, 1, 0);
        foliage(c, x + 40, sky - 20 - 34 * c.noise(x, 0, 755), 100, 46, Deep1, Deep1, -3, 1, leaves / 2);
    }
    for (double x = a.minX; x < end && !c.full(); x += 210 * spread)
        piece(c, kPuff, x, ground + 80 + 30 * c.noise(x, 0, 756), 0, 8, 3.4, Fog, -3, 3);

    // ---- middle layer: great trees and rock stacks -----------------------------
    i = 0;
    for (double x = a.minX + 90; x < end && !c.full(); x += 370 * spread, ++i) {
        double const tall = height * (0.86 + 0.18 * c.noise(x, 0, 760));
        if (i % 3 == 2) {
            pillar(c, x, ground, height * (0.4 + 0.25 * c.noise(x, 0, 761)), 70 + 30 * c.noise(x, 0, 762),
                   Deep2, Deep3, Leaf, -3, 6);
        } else {
            trunk(c, x, ground, tall, 34 + 26 * c.noise(x, 0, 763), Deep2, Deep1, Deep2, Deep1, -3, 4, leaves);
            for (int k = 0; k < 2; ++k) // moss on the trunk
                foliage(c, x + 14 * (c.noise(x, k, 764) - 0.5), ground + tall * (0.24 + 0.4 * k), 20, 13, Deep3,
                        Leaf, -3, 7, leaves / 2 + 1);
        }
        for (int k = 0; k < 4; ++k) {
            double const vx = x + (k - 1.5) * 52 + 16 * c.noise(x, k, 765);
            vine(c, vx, sky - 24 - 30 * c.noise(x, k, 766), 60 + 140 * c.noise(x, k, 767), Deep2, Deep2, -3, 5,
                 1.0 + 0.3 * (k % 2));
        }
        // a sagging liana to the next tree
        if (i % 2 == 0) {
            double const from = ground + tall * 0.7;
            limb(c, x, from, x + 185 * spread, from - 110, x + 370 * spread, from + 20, 5, 4, Deep2, -3, 4);
            for (int k = 1; k < 8; ++k) {
                double const t = k / 8.0, u = 1 - t;
                double const py = u * u * from + 2 * u * t * (from - 110) + t * t * (from + 20);
                leaf(c, x + 370 * spread * t, py - 7, 180 + 60 * (c.noise(x, k, 768) - 0.5), 1.1, Deep2, -3, 5);
            }
        }
    }
    for (double x = a.minX + 90; x < end && !c.full(); x += 260 * spread) {
        piece(c, kPuff, x, ground + 24, 0, 6, 2.2, Fog, -3, 8);
        piece(c, 3992, x + 110, ground + 60 + 90 * c.noise(x, 0, 769), 0, 4, 2.4, Fog, -3, 8);
    }

    // ---- mossy islands and twisted creepers --------------------------------------
    i = 0;
    for (double x = a.minX + 240; x < end && !c.full(); x += 430 * spread, ++i) {
        double const y = ground + height * (0.36 + 0.3 * c.noise(x, 0, 765));
        island(c, x, y, 90 + 70 * c.noise(x, 0, 766), Deep1, Deep1, Deep1, -3, 3);
        twist(c, x + 130, sky - 10, height * (0.45 + 0.4 * c.noise(x, 0, 767)), Deep3, Leaf, -3, 9);
    }

    // ---- near layer: boulders, bushes, crystals --------------------------------
    i = 0;
    for (double x = a.minX + 20; x < end && !c.full(); x += 190 * spread, ++i) {
        double const s = 2.0 + 1.8 * c.noise(x, 0, 770);
        piece(c, kBoulder, x, ground + 7.5 * s - 3, 0, s, s, Deep3, -3, 9);
        piece(c, kStone, x + 17 * s, ground + 8 * s * 0.6 - 2, 0, s * 0.6, s * 0.6, Rock, -3, 10);
        piece(c, kDrip, x - 3 * s, ground + 12.5 * s - 3, -6, s * 0.55, s * 0.4, Leaf, -3, 11);
        foliage(c, x - 17 * s, ground + 16, 26 + 5 * s, 16 + 3 * s, Deep3, Leaf, -3, 11, leaves);
        for (int k = 0; k < 3; ++k)
            piece(c, kTuftA + pick(c, x, k, 771, 3), x - 6 * s + k * 7 * s, ground + 13 * s, 0, 1.2, 1.3,
                  k == 1 ? LeafLight : Leaf, -3, 12);
        if (i % 3 == 1) {
            soft(c, x + 8, ground + 15 * s, 36, Glow, -3, 12);
            piece(c, kCrystal, x + 8, ground + 14 * s, -12, 0.85, 1.15, Accent, -3, 13);
            piece(c, 3087, x + 24, ground + 12 * s, 18, 0.5, 0.7, Extra, -3, 13);
        }
    }

    // ---- frame above: thick leaves, hanging vines and great boughs -------------
    i = 0;
    for (double x = a.minX - 20; x < end && !c.full(); x += 125 * spread, ++i) {
        foliage(c, x, sky + 34, 92, 44, Deep3, i % 2 ? Leaf : Deep3, -1, 4, leaves);
        foliage(c, x + 60, sky + 58, 70, 40, Fill, Deep3, -1, 6, leaves / 2);
        for (int k = 0; k < 3; ++k) {
            double const hx = x + (k - 1) * 40 + 14 * c.noise(x, k, 780);
            piece(c, kHang + (i + k) % 3, hx, sky - 6 - 18 * c.noise(x, k, 781), 0, 1.1,
                  0.9 + 0.9 * c.noise(x, k, 782), k == 1 ? Fill : Deep3, -1, 5);
        }
        if (i % 3 == 0 && !taken(c, x, sky - 70))
            vine(c, x + 20, sky - 14, 50 + 90 * c.noise(x, 0, 783), Fill, Leaf, -1, 3, 1.0);
    }
    for (double x = a.minX + 500; x < end && !c.full(); x += 760 * spread) {
        double const y = sky - 40;
        limb(c, x - 190, y + 60, x - 40, y - 46, x + 170, y - 4, 26, 7, Fill, -1, 2);
        limb(c, x - 60, y - 6, x - 20, y - 46, x + 30, y - 62, 9, 3, Fill, -1, 2);
        for (int k = 0; k < 6; ++k) {
            double const px = x - 140 + k * 58;
            foliage(c, px, y + 4 + 16 * c.noise(px, 0, 784) - (k > 1 && k < 4 ? 20 : 0), 30, 17, Deep3, Leaf, -1, 3,
                    leaves / 2 + 2);
        }
        for (int k = 0; k < 3; ++k)
            vine(c, x - 80 + k * 80, y - 18, 30 + 40 * c.noise(x, k, 785), Fill, Leaf, -1, 1, 0.9);
    }

    // ---- ground cover ----------------------------------------------------------
    i = 0;
    for (double x = a.minX; x < end && !c.full(); x += (30 - 12 * a.density) * spread, ++i) {
        double const r = c.noise(x, 0, 790);
        if (taken(c, x, ground + 8)) continue;
        double const s = 1.0 + 1.0 * c.noise(x, 0, 791);
        piece(c, kTuftA + i % 3, x, ground + 6 * s, 0, s, s, r < 0.5 ? Deep3 : Fill, -1, 7);
        if (r < 0.14) { // a flower on a bent stem
            double const fx = x + 12, fy = ground + 22 + 26 * c.noise(x, 0, 792);
            limb(c, x + 6, ground, x + 4, fy - 6, fx, fy, 2, 1.2, Leaf, -1, 8);
            leaf(c, x + 9, ground + 12, 70, 0.8, Leaf, -1, 8);
            piece(c, kBloom, fx, fy, 0, 0.95, 0.95, Accent, -1, 9);
            piece(c, 1764, fx, fy, 0, 0.55, 0.55, Line, -1, 10);
        } else if (r < 0.2) { // glowing mushrooms
            for (int k = 0; k < 2; ++k) {
                double const mx = x + k * 14, tall = 14 - k * 5;
                rect(c, mx, ground + tall / 2, 4 - k, tall, FarLight, -1, 8);
                piece(c, 3085, mx, ground + tall + 3, 0, 1.0 - k * 0.3, 1.0 - k * 0.3, Accent, -1, 9);
            }
            soft(c, x + 5, ground + 16, 26, Glow, -1, 6);
        } else if (r > 0.9) {
            foliage(c, x, ground + 10, 24, 15, Deep3, Leaf, -1, 8, leaves);
        }
    }

    for (double x = a.minX + 620; x < end && !c.full(); x += 900 * spread) pool(c, x, ground, 190);

    // ---- shafts of light -------------------------------------------------------
    for (double x = a.minX + 180; x < end && !c.full(); x += 420 * spread) {
        double const wide = 1.3 + 1.6 * c.noise(x, 0, 800);
        piece(c, 503, x, ground + height * 0.55, 198, wide, height / 22, Glow, -3, 14);
        piece(c, 503, x + 60, ground + height * 0.6, 198, wide * 0.4, height / 26, Glow, -3, 14);
    }

    // ---- fireflies and drifting leaves -----------------------------------------
    for (double x = a.minX; x < end && !c.full(); x += (48 - 24 * a.density) * spread) {
        double const fy = ground + 30 + height * 0.85 * c.noise(x, 0, 810);
        if (!clearAround(c, x, fy)) continue;
        double const r = c.noise(x, 0, 811);
        if (r < 0.45) {
            soft(c, x, fy, 6 + 10 * r, Glow, -1, 2);
            piece(c, 1764, x, fy, 0, 0.3, 0.3, Line, -1, 3);
        } else if (r < 0.75) {
            leaf(c, x, fy, 360 * c.noise(x, 0, 812), 0.5, r < 0.6 ? LeafLight : Accent, -1, 3);
        } else {
            piece(c, 1764, x, fy, 45, 0.3, 0.3, FarLight, -1, 3);
        }
    }

    // ---- a glowing gateway in a ring of rock now and then ----------------------
    for (double x = a.minX + 820; x < end && !c.full(); x += 2100 * spread) {
        double const y = ground + 112;
        soft(c, x, y, 130, Glow, -3, 14);
        for (int k = 0; k < 17; ++k) {
            double const ang = -0.6 + k * (kPi + 1.2) / 16; // from lower right over the top to lower left
            double const s = 1.5 + 0.9 * c.noise(x, k, 820);
            piece(c, k % 3 ? kBoulder : kStone, x + 70 * std::cos(ang), y + 90 * std::sin(ang),
                  90 - ang * 180 / kPi, s, s * 1.2, k % 2 ? Deep3 : Rock, -3, 16);
            if (k % 4 == 1)
                foliage(c, x + 86 * std::cos(ang), y + 106 * std::sin(ang), 18, 12, Deep3, Leaf, -3, 17, leaves / 2);
        }
        piece(c, kRing, x, y, 0, 3.6, 5.0, Accent, -3, 18);
        piece(c, kRing, x, y, 0, 2.8, 3.9, Line, -3, 18);
        piece(c, kSwirl, x, y, 0, 2.6, 3.6, Accent, -3, 17);
        soft(c, x, y, 58, Glow, -3, 19);
    }
}

} // namespace deco
