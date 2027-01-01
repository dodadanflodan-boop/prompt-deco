// The glowing white art style: black shapes drawn in light, with jagged bright edges,
// fine emblems, ringed triangles and tall carved monuments behind the gameplay.
#include "Art.hpp"
#include "Shapes.hpp"

namespace deco {
using namespace shapes;

namespace {

void diamond(Canvas const& c, double x, double y, double scale, Role role, int zLayer, int zOrder) {
    piece(c, 1755, x, y, 45, scale, scale, role, zLayer, zOrder);
}

// A flattened ring, like an orbit seen from the side. 1831 is a quarter arc of radius 30.
void orbit(Canvas const& c, double x, double y, double rx, double ry, Role role, int zLayer, int zOrder) {
    for (int q = 0; q < 4; ++q)
        piece(c, 1831, x, y, q * 90, (q % 2 ? ry : rx) / 30, (q % 2 ? rx : ry) / 30, role, zLayer, zOrder);
}

// A nervous line from one point to another, like a crackle of light.
void crackle(Canvas const& c, double x0, double y0, double x1, double y1, double sway, int parts,
             double thickness, Role role, int zLayer, int zOrder, int salt) {
    double const length = std::hypot(x1 - x0, y1 - y0);
    if (length < 1) return;
    double const nx = -(y1 - y0) / length, ny = (x1 - x0) / length;
    double px = x0, py = y0;
    for (int i = 1; i <= parts; ++i) {
        double const t = double(i) / parts;
        double const off = i == parts ? 0 : (c.noise(x0 + y0, i + x1, salt) - 0.5) * 2 * sway;
        double const x = x0 + (x1 - x0) * t + nx * off, y = y0 + (y1 - y0) * t + ny * off;
        line(c, px, py, x, y, thickness, role, zLayer, zOrder);
        px = x;
        py = y;
    }
}

// A round light (object 3958, 32x32) and a many-rayed spark (object 3973, 32x32).
void soft(Canvas const& c, double x, double y, double radius, Role role, int zLayer, int zOrder) {
    piece(c, 3958, x, y, 0, radius / 13, radius / 13, role, zLayer, zOrder);
}

void spark(Canvas const& c, double x, double y, double radius, Role role, int zLayer, int zOrder) {
    piece(c, 3973, x, y, 0, radius / 16, radius / 16, role, zLayer, zOrder);
}

bool openSpace(std::function<bool(int, int)> const& solid, double from, double to, double fixed, bool alongX) {
    for (double at = from + 7.5; at < to; at += 15) {
        double const x = alongX ? at : fixed, y = alongX ? fixed : at;
        if (!solid(int(std::floor(x / 15)), int(std::floor(y / 15)))) return true;
    }
    return false;
}

} // namespace

void drawRadiantBlock(Canvas const& c, LayoutObject const& o, std::function<bool(int, int)> const& solid) {
    double const w = o.w, h = o.h, x = o.x, y = o.y;
    double const l = x - w / 2, r = x + w / 2, b = y - h / 2, t = y + h / 2;
    if (w < 22 || h < 22) {
        line(c, l, t - 2, r, t - 2, 2.4, Line, 5, 14);
        return;
    }
    bool const top = openSpace(solid, l, r, t + 7.5, true);
    bool const bottom = b > 1 && openSpace(solid, l, r, b - 7.5, true);
    bool const left = openSpace(solid, b, t, l - 7.5, false);
    bool const right = openSpace(solid, b, t, r + 7.5, false);
    auto edge = [&](double x0, double y0, double x1, double y1, double rotation, double gx, double gy, double len,
                    int salt) {
        piece(c, 503, gx, gy, rotation, len / 30, 0.7, Glow, 5, 9);
        crackle(c, x0, y0, x1, y1, 2.6, 3, 1.1, Accent, 5, 15, salt);
    };
    if (top) edge(l, t - 2, r, t - 2, 180, x, t - 7, w, 600);
    if (bottom) edge(l, b + 2, r, b + 2, 0, x, b + 7, w, 601);
    if (left) edge(l + 2, b, l + 2, t, 90, l + 7, y, h, 602);
    if (right) edge(r - 2, b, r - 2, t, 270, r - 7, y, h, 603);
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sy = -1; sy <= 1; sy += 2)
            if ((sx < 0 ? left : right) && (sy < 0 ? bottom : top)) { // a four pointed spark
                double const px = x + sx * (w / 2 - 2), py = y + sy * (h / 2 - 2);
                line(c, px - 8, py, px + 8, py, 1, Line, 5, 16);
                line(c, px, py - 8, px, py + 8, 1, Line, 5, 16);
                diamond(c, px, py, 0.16, Line, 5, 17);
                if (c.noise(px, py, 604) < 0.35) spark(c, px, py, 13, Glow, 5, 18);
            }

    double const s = std::min({ w, h, 30.0 }) / 30;
    int const col = int(std::floor(x / 30)), row = int(std::floor(y / 30));
    // Emblems come in a fixed rhythm, two blocks wide, so they read as carving.
    switch (((((col >> 1) + (row >> 1)) % 4) + 4) % 4) {
        case 0: // mandala
            circle(c, x, y, 9 * s, FarLight, 5, 11);
            diamond(c, x, y, 0.42 * s, Accent, 5, 12);
            piece(c, 1764, x, y, 0, 0.45 * s, 0.45 * s, Line, 5, 13);
            break;
        case 1: // rising chevrons
            for (int i = -1; i <= 1; ++i) {
                double const at = y + i * 7 * s;
                line(c, x - 8 * s, at - 3 * s, x, at + 3 * s, 1.2, i == 1 ? Accent : FarLight, 5, 11);
                line(c, x, at + 3 * s, x + 8 * s, at - 3 * s, 1.2, i == 1 ? Accent : FarLight, 5, 11);
            }
            break;
        case 2: // a string of beads
            line(c, x, y - 12 * s, x, y + 12 * s, 1, FarLight, 5, 11);
            for (int i = -1; i <= 1; ++i) diamond(c, x, y + i * 9 * s, (i ? 0.14 : 0.3) * s, Accent, 5, 12);
            break;
        default: // a turning cog
            piece(c, 87, x, y, 0, 0.3 * s, 0.3 * s, Panel, 5, 10);
            circle(c, x, y, 11 * s, FarLight, 5, 11);
            break;
    }
}

void drawRadiantSpike(Canvas const& c, LayoutObject const& spike) {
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
        blob(c, spike.drawX, spike.drawY, d * 0.9, Glow, 3, 1);
        circle(c, spike.drawX, spike.drawY, d * 0.58, Line, 3, 4);
        orbit(c, spike.drawX, spike.drawY, d * 0.82, d * 0.24, Accent, 3, 3);
        return;
    }
    if (spike.spike == 5) {
        for (int i = -1; i <= 1; ++i) {
            double const tall = i ? 0.8 : 1.0;
            part(1889, i * 9.5, -15 * (1 - tall), 0.42, tall, Line, 7, 20);
            part(1889, i * 9.5, -15 * (1 - tall) - tall * 2, 0.24, tall * 0.7, Fill, 7, 21);
        }
        return;
    }
    static int const ids[4] = { 1889, 1890, 1891, 1892 };
    static double const heights[4] = { 30, 13.5, 19, 12 };
    int const kind = std::clamp(spike.spike, 1, 4) - 1;
    double const h = heights[kind];
    part(503, 0, 0, 1.4 * (kind == 3 ? 0.45 : 1), h * 1.6 / 30, Glow, 3, 2);
    part(ids[kind], 0, 0, 1, 1, Line, 7, 20);
    part(ids[kind], 0, -h / 6 * 0.2, 0.8, 0.8, Fill, 7, 21);
    part(ids[kind], 0, -h / 6 * 0.62, 0.38, 0.38, Accent, 7, 22);
    part(ids[kind], 0, -h / 6 * 0.78, 0.22, 0.22, Fill, 7, 23);
    // the ring circling the triangle
    if (kind != 3 && std::abs(std::sin(angle)) < 0.1)
        orbit(c, spike.drawX, spike.drawY - flip * h * sy * 0.12, 19 * sx, 4.5 * sy, FarLight, 3, 5);
}

void drawRadiantWorld(Canvas const& c, Area const& a, double spread) {
    double const ground = std::max(a.base - 30, 0.0);
    double const height = std::clamp(a.top - ground, 300.0, 520.0);
    double const end = a.maxX + 120;

    int i = 0;
    for (double x = a.minX + 200; x < end && !c.full(); x += 520 * spread, ++i) {
        double const w = 170 + 30 * (i % 3), tall = height * (i % 2 ? 0.62 : 0.74);
        double const l = x - w / 2, r = x + w / 2, top = ground + tall;
        blob(c, x, ground + tall * 0.45, w * 0.9, Fog, -3, 1);
        rect(c, x, ground + tall / 2, w, tall, Deep1, -3, 2);

        // outline: a bright lintel and crackling sides, lit from along the frame itself
        piece(c, 503, x, top - 9, 180, w / 30, 0.9, Glow, -3, 3);
        piece(c, 503, l + 9, ground + tall / 2, 90, tall / 30, 0.9, Glow, -3, 3);
        piece(c, 503, r - 9, ground + tall / 2, 270, tall / 30, 0.9, Glow, -3, 3);
        piece(c, 503, l - 9, ground + tall / 2, 270, tall / 30, 0.7, Glow, -3, 3);
        piece(c, 503, r + 9, ground + tall / 2, 90, tall / 30, 0.7, Glow, -3, 3);
        line(c, l, top, r, top, 3.0, Accent, -3, 6);
        line(c, l + 7, top - 8, r - 7, top - 8, 1.2, Accent, -3, 6);
        crackle(c, l, ground, l, top, 6, 14, 2.2, Accent, -3, 6, 610);
        crackle(c, r, ground, r, top, 6, 14, 2.2, Accent, -3, 6, 611);
        crackle(c, l - 3, ground + 20, l - 2, top + 6, 10, 11, 1, FarLight, -3, 6, 614);
        crackle(c, r + 3, ground + 20, r + 2, top + 6, 10, 11, 1, FarLight, -3, 6, 615);
        crackle(c, l - 14, ground, l, top - 30, 9, 8, 1, FarLight, -3, 5, 612);
        crackle(c, r + 14, ground, r, top - 30, 9, 8, 1, FarLight, -3, 5, 613);
        for (int side = -1; side <= 1; side += 2) {
            double const corner = x + side * w / 2;
            spark(c, corner, top, 26, Glow, -3, 9);
            spark(c, corner, top, 12, Accent, -3, 10);
            piece(c, 3975, corner - side * 22, top - 24, 90 * side, 1.7, 1.7, FarLight, -3, 7); // cracks
        }

        // the door in the middle with its string of gems and a great emblem
        double const dw = 56, dh = tall * 0.76;
        soft(c, x, ground + dh * 0.6, 74, Glow, -3, 3);
        crackle(c, x - dw / 2 - 4, ground, x - dw / 2 - 4, ground + dh + 4, 3.5, 12, 1.4, Accent, -3, 9, 616);
        crackle(c, x + dw / 2 + 4, ground, x + dw / 2 + 4, ground + dh + 4, 3.5, 12, 1.4, Accent, -3, 9, 617);
        crackle(c, x - dw / 2 - 4, ground + dh + 4, x + dw / 2 + 4, ground + dh + 4, 3.5, 5, 1.4, Accent, -3, 9, 618);
        rect(c, x, ground + dh / 2, dw, dh, Fill, -3, 4);
        for (int k = 0; k < 2; ++k) {
            double const in = k * 6, hw = dw / 2 - in;
            line(c, x - hw, ground, x - hw, ground + dh - in, k ? 1 : 2.4, k ? FarLight : Accent, -3, 8);
            line(c, x + hw, ground, x + hw, ground + dh - in, k ? 1 : 2.4, k ? FarLight : Accent, -3, 8);
            line(c, x - hw, ground + dh - in, x + hw, ground + dh - in, k ? 1 : 2.4, k ? FarLight : Accent, -3, 8);
        }
        line(c, x, ground + 70, x, ground + dh - 16, 1, FarLight, -3, 9);
        for (double at = ground + 76; at < ground + dh - 18; at += 19)
            diamond(c, x, at, int(at) % 2 ? 0.18 : 0.3, Accent, -3, 10);
        double const ey = ground + 40;
        piece(c, 3964, x, ey, 0, 1.9, 1.9, Accent, -3, 7); // a halo of fine rays
        circle(c, x, ey, 23, Accent, -3, 9);
        circle(c, x, ey, 15, FarLight, -3, 9);
        piece(c, 87, x, ey, 0, 0.6, 0.6, FarLight, -3, 8);
        for (int k = 0; k < 8; ++k) {
            double const at = k * kPi / 4;
            diamond(c, x + 19 * std::cos(at), ey + 19 * std::sin(at), 0.14, Line, -3, 11);
        }
        diamond(c, x, ground + dh - 30, 0.9, FarLight, -3, 9);
        diamond(c, x, ground + dh - 30, 0.4, Accent, -3, 10);
        spark(c, x, ground + dh - 30, 18, Line, -3, 11);

        // side panels: chevrons on one, fine columns on the other
        for (int k = 0; k < 6; ++k) {
            double const cx = l + (w - dw) / 4, cy = ground + tall * 0.3 + k * tall * 0.1;
            line(c, cx - 18, cy - 10, cx, cy + 6, 1.4, k % 3 == 2 ? Accent : FarLight, -3, 7);
            line(c, cx, cy + 6, cx + 18, cy - 10, 1.4, k % 3 == 2 ? Accent : FarLight, -3, 7);
        }
        for (int k = 0; k < 5; ++k) {
            double const cx = r - (w - dw) / 2 + 9 + k * 9;
            double const from = ground + 12 + 30 * c.noise(x, k, 620);
            line(c, cx, from, cx, top - 16 - 60 * c.noise(x, k, 621), k % 2 ? 1 : 2, FarLight, -3, 7);
        }
        piece(c, 85, l + (w - dw) / 4, ground + 34, 0, 0.55, 0.55, Deep3, -3, 7);

        // three triangles hovering above, each with its ring
        for (int k = -1; k <= 1; ++k) {
            double const s = k == 1 ? 46 : (k ? 34 : 38);
            double const tx = x + k * w * 0.33, ty = top + 26 + s / 2;
            soft(c, tx, ty, s * 0.85, Glow, -3, 3);
            spark(c, tx, ty + s * 0.55, 9, Line, -3, 11);
            triangle(c, tx, ty, s, s, FarLight, -3, 7);
            triangle(c, tx, ty - s * 0.04, s * 0.76, s * 0.76, Fill, -3, 8);
            triangle(c, tx, ty - s * 0.11, s * 0.34, s * 0.34, Accent, -3, 9);
            orbit(c, tx, ty - s * 0.1, s * 0.75, s * 0.18, Accent, -3, 10);
        }

        // splintered light spreading from the foot
        for (int side = -1; side <= 1; side += 2) {
            double const foot = x + side * w / 2;
            for (int k = 0; k < 4; ++k) {
                double const out = foot + side * (20 + 30 * k);
                line(c, foot, ground + 70 - k * 14, out, ground, 1, FarLight, -3, 5);
                if (k) line(c, out - side * 30, ground, foot + side * 8, ground + 34 - k * 5, 0.8, Deep3, -3, 5);
            }
        }
    }

    // ---- stars and faint constellations ----------------------------------------
    double px = a.minX, py = ground + height * 0.7;
    int k = 0;
    for (double x = a.minX; x < end && !c.full(); x += (52 - 24 * a.density) * spread, ++k) {
        double const y = ground + 40 + height * c.noise(x, 0, 630);
        if (clearAround(c, x, y)) {
            double const s = 0.16 + 0.24 * c.noise(x, 0, 631);
            piece(c, 1764, x, y, 45, s, s, k % 9 == 0 ? Line : FarLight, -3, 1);
            if (k % 9 == 0) spark(c, x, y, 11, Glow, -3, 1);
        }
        if (k % 4 == 0) {
            double const ny = ground + height * (0.55 + 0.45 * c.noise(x, 0, 632));
            line(c, px, py, x, ny, 0.6, Deep3, -3, 0);
            diamond(c, x, ny, 0.14, FarLight, -3, 1);
            px = x;
            py = ny;
        }
    }
}

} // namespace deco
