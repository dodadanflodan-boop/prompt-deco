#include "Art.hpp"

#include <algorithm>
#include <cmath>

namespace deco {
namespace {

constexpr double kPi = 3.14159265358979323846;

void piece(Canvas const& c, int id, double x, double y, double rotation, double sx, double sy, Role role,
           int zLayer, int zOrder, bool flipY = false) {
    c.add({ id, x, y, rotation, sx, sy, false, flipY, role, zLayer, zOrder });
}

// A rectangle of the given size (object 495 is a plain 40x40 square).
void rect(Canvas const& c, double x, double y, double w, double h, Role role, int zLayer, int zOrder,
          double rotation = 0) {
    piece(c, 495, x, y, rotation, w / 40.0, h / 40.0, role, zLayer, zOrder);
}

// A straight line between two points (object 1753 is a 30x1 hairline).
void line(Canvas const& c, double x1, double y1, double x2, double y2, double thickness, Role role,
          int zLayer, int zOrder) {
    double const length = std::hypot(x2 - x1, y2 - y1);
    if (length < 1) return;
    double const rotation = -std::atan2(y2 - y1, x2 - x1) * 180.0 / kPi;
    piece(c, 1753, (x1 + x2) / 2, (y1 + y2) / 2, rotation, length / 30.0, thickness, role, zLayer, zOrder);
}

// A soft round light made of four quarter gradients (object 504 is 20x20).
void blob(Canvas const& c, double x, double y, double radius, Role role, int zLayer, int zOrder) {
    struct Quarter { int dx, dy; double rotation; };
    for (auto const& q : { Quarter{ -1, 1, 0 }, Quarter{ 1, 1, 90 }, Quarter{ 1, -1, 180 }, Quarter{ -1, -1, 270 } })
        piece(c, 504, x + q.dx * radius / 2, y + q.dy * radius / 2, q.rotation, radius / 20, radius / 20,
              role, zLayer, zOrder);
}

void disc(Canvas const& c, double x, double y, double diameter, Role role, int zLayer, int zOrder) {
    piece(c, 497, x, y, 0, diameter / 50.0, diameter / 50.0, role, zLayer, zOrder); // 497 is 50x50
}

// A triangle standing on its base, pointing `rotation` degrees clockwise from up.
void triangle(Canvas const& c, double x, double y, double w, double h, Role role, int zLayer, int zOrder,
              double rotation = 0) {
    piece(c, 1889, x, y, rotation, w / 30.0, h / 30.0, role, zLayer, zOrder);
}

void circle(Canvas const& c, double x, double y, double radius, Role role, int zLayer, int zOrder) {
    for (int q = 0; q < 4; ++q) // 1831 is a quarter arc of radius 30
        piece(c, 1831, x, y, q * 90, radius / 30, radius / 30, role, zLayer, zOrder);
}

void polygon(Canvas const& c, double x, double y, double radius, int sides, double turn, double thickness,
             Role role, int zLayer, int zOrder) {
    for (int i = 0; i < sides; ++i) {
        double const from = turn + 2 * kPi * i / sides, to = turn + 2 * kPi * (i + 1) / sides;
        line(c, x + radius * std::cos(from), y + radius * std::sin(from), x + radius * std::cos(to),
             y + radius * std::sin(to), thickness, role, zLayer, zOrder);
    }
}

double groundOf(Area const& a) { return std::max(a.base - 30, 0.0); }
double heightOf(Area const& a) { return std::clamp(a.top - groundOf(a), 180.0, 420.0); }

// True when no gameplay object is close to the point.
bool clearAround(Canvas const& c, double x, double y) {
    int const cx = int(std::floor(x / 15)), cy = int(std::floor(y / 15));
    for (int i = -2; i <= 2; ++i)
        for (int j = -1; j <= 1; ++j)
            if (c.blocked(cx + i, cy + j)) return false;
    return true;
}

} // namespace

void drawBlock(Canvas const& c, Blocks style, double x, double y) {
    double const r = c.noise(x, y, 70);
    if (style == Blocks::Tiles) {
        piece(c, 1755, x, y, 0, 1, 1, Panel, 5, 11);
        // Neighbouring tiles differ: most carry a light, the rest one of four emblems.
        double const kind = c.noise(x, y, 72);
        if (kind < 0.09) {
            piece(c, 1755, x, y, 45, 0.45, 0.45, Accent, 5, 12);
            piece(c, 1764, x, y, 0, 0.55, 0.55, Extra, 5, 13);
            return;
        }
        if (kind < 0.17) {
            piece(c, 1755, x, y, 0, 0.62, 0.62, Accent, 5, 12);
            piece(c, 1755, x, y, 0, 0.3, 0.3, Panel, 5, 12);
            return;
        }
        if (kind < 0.24) {
            for (int i = -1; i <= 1; ++i) piece(c, 1753, x, y + i * 6, 0, 0.55 - 0.12 * std::abs(i), 1.6, Accent, 5, 12);
            return;
        }
        if (kind < 0.3) {
            circle(c, x, y, 8, Accent, 5, 12);
            piece(c, 1764, x, y, 0, 0.4, 0.4, Extra, 5, 13);
            return;
        }
        // a soft light rising from the bottom of most tiles
        if (r < 0.75) piece(c, 503, x, y - 3, 0, 0.55, 0.6, r < 0.35 ? Accent : Panel, 5, 10);
        piece(c, 1753, x, y + 9, 0, 0.45, 1.6, Accent, 5, 12);
        piece(c, 1753, x, y - 9.5, 0, 0.45, 1.2, Panel, 5, 12);
        double const side = c.noise(x, y, 71);
        if (side < 0.6) piece(c, 1753, side < 0.3 ? x - 10 : x + 10, y, 90, 0.4, 1.4, Accent, 5, 12);
    } else if (style == Blocks::Wood) {
        for (int i = -1; i <= 1; ++i) rect(c, x, y + i * 9.5, 27, 8, Panel, 5, 10);
        double const nail = r < 0.5 ? -9 : 9;
        piece(c, 1764, x + nail, y + 9.5, 0, 0.3, 0.3, Fill, 5, 11);
        piece(c, 1764, x - nail, y - 9.5, 0, 0.3, 0.3, Fill, 5, 11);
        double const extra = c.noise(x, y, 73);
        if (r > 0.8) line(c, x - 12, y - 12, x + 12, y + 12, 3, Fill, 5, 12);
        else if (extra < 0.12) { // porthole
            disc(c, x, y, 17, Fill, 5, 12);
            circle(c, x, y, 8.5, Extra, 5, 13);
        } else if (extra < 0.22) { // iron band
            rect(c, x, y, 5, 29, Fill, 5, 12);
            piece(c, 1764, x, y + 8, 0, 0.3, 0.3, Line, 5, 13);
            piece(c, 1764, x, y - 8, 0, 0.3, 0.3, Line, 5, 13);
        }
    } else if (style == Blocks::Bricks) {
        rect(c, x - 7.5, y + 7.5, 13, 12.5, Panel, 5, 10);
        rect(c, x + 7.5, y + 7.5, 13, 12.5, Panel, 5, 10);
        rect(c, x, y - 7.5, 28, 12.5, r < 0.3 ? Fill : Panel, 5, 10);
        piece(c, 1753, x, y + 13.5, 0, 0.85, 1.4, Line, 5, 11);
        double const extra = c.noise(x, y, 74);
        if (extra < 0.08) { // arrow slit
            rect(c, x, y, 6, 18, Fill, 5, 12);
            disc(c, x, y + 9, 6, Fill, 5, 12);
        } else if (extra < 0.18) { // moss
            for (int i = 0; i < 3; ++i) disc(c, x - 10 + i * 6, y + 12 - i % 2 * 4, 7, Far, 5, 12);
        }
    }
}

void drawSpike(Canvas const& c, LayoutObject const& spike, int rings) {
    // Fake spikes share the look of the real ones: ids and drawing heights by kind.
    static int const ids[4] = { 1889, 1890, 1891, 1892 };
    static double const heights[4] = { 30, 13.5, 19, 12 };
    int const kind = std::clamp(spike.spike, 1, 4) - 1;
    double const angle = spike.rotation * kPi / 180;
    double const flip = spike.flipY ? -1 : 1;
    // Each smaller triangle shrinks towards the centre of the full one, so the
    // outline keeps an even width.
    static double const sizes[4] = { 1.0, 0.72, 0.46, 0.24 };
    int const layers = rings >= 2 ? 4 : 2;
    for (int i = 0; i < layers; ++i) {
        double const s = sizes[i];
        double const down = -heights[kind] / 6 * (1 - s) * spike.drawScaleY * flip;
        c.add({ ids[kind], spike.drawX + down * std::sin(angle), spike.drawY + down * std::cos(angle),
                spike.rotation, s * spike.drawScaleX, s * spike.drawScaleY, spike.flipX, spike.flipY,
                i % 2 ? Fill : Line, 7, 20 + i });
    }
}

void drawFog(Canvas const& c, Area const& a) {
    double const step = 190 - 80 * a.density;
    for (double x = a.minX; x < a.maxX + step && !c.full(); x += step) {
        double const y = a.base + (a.top - a.base) * c.noise(x, 0, 80);
        for (int i = 0; i < 3; ++i) {
            double const px = x + (c.noise(x, i, 81) - 0.5) * step;
            double const py = y + (c.noise(x, i, 82) - 0.5) * 110;
            blob(c, px, py, 45 + 75 * c.noise(x, i, 83), Fog, -3, 12);
        }
    }
}

void drawLineArt(Canvas const& c, Area const& a) {
    double const height = std::max(a.top - a.base, 200.0);

    // Long zigzags and large outlined shapes.
    double const step = 300 - 120 * a.density;
    int column = 0;
    for (double x = a.minX; x < a.maxX && !c.full(); x += step, ++column) {
        double const r = c.noise(x, 0, 90);
        double const thick = 2 + 2.5 * c.noise(x, 0, 91);
        Role const role = r < 0.3 ? FarLight : Far;
        if (column % 2 == 0) {
            double px = x, py = a.base + height * c.noise(x, 0, 92) * 0.4;
            for (int i = 0; i < 4; ++i) {
                double const nx = px + 45 + 40 * c.noise(x, i, 93);
                double const ny = a.base + height * ((i % 2 ? 0.1 : 0.75) + 0.25 * c.noise(x, i, 94));
                line(c, px, py, nx, ny, thick, role, -3, 10);
                if (r < 0.5) line(c, px + 14, py, nx + 14, ny, 1, Far, -3, 9);
                px = nx;
                py = ny;
            }
        } else {
            double const radius = 55 + 45 * c.noise(x, 0, 95);
            double const cy = a.base + height * (0.3 + 0.4 * c.noise(x, 0, 96));
            switch (int(c.noise(x, 0, 120) * 4)) {
                case 0: // nested hexagons
                    polygon(c, x, cy, radius, 6, 0, thick, role, -3, 10);
                    polygon(c, x, cy, radius * 0.78, 6, 0, 1, Far, -3, 10);
                    break;
                case 1: // a pinwheel of turning squares
                    for (int i = 0; i < 4; ++i)
                        polygon(c, x, cy, radius * (1 - i * 0.2), 4, i * 0.27, i ? 1 : thick, i % 2 ? Far : role, -3, 10);
                    break;
                case 2: // a ring with teeth
                    circle(c, x, cy, radius * 0.7, role, -3, 10);
                    circle(c, x, cy, radius * 0.55, Far, -3, 10);
                    for (int i = 0; i < 8; ++i) {
                        double const at = i * 45 * kPi / 180;
                        triangle(c, x + std::sin(at) * radius * 0.82, cy + std::cos(at) * radius * 0.82,
                                 radius * 0.26, radius * 0.26, Far, -3, 9, i * 45);
                    }
                    break;
                default: // a pair of triangles forming a star
                    polygon(c, x, cy, radius, 3, kPi / 2, thick, role, -3, 10);
                    polygon(c, x, cy, radius, 3, -kPi / 2, 1.2, Far, -3, 10);
                    disc(c, x, cy, radius * 0.22, Far, -3, 10);
                    break;
            }
        }
    }

    // Glowing chevrons and rows of small darts, only in open space.
    for (double x = a.minX + 120; x < a.maxX && !c.full(); x += 340 - 100 * a.density) {
        double const y = a.base + height * (0.2 + 0.6 * c.noise(x, 0, 97));
        if (clearAround(c, x, y)) {
            blob(c, x, y, 34, Fog, -1, 1);
            piece(c, 460, x - 6, y, 0, 0.45, 0.45, FarLight, -1, 3);
            piece(c, 460, x + 8, y, 0, 0.45, 0.45, Accent, -1, 3);
        }
        double const ax = x + 150, ay = a.base + height * (0.15 + 0.7 * c.noise(x, 0, 98));
        if (ax < a.maxX && clearAround(c, ax, ay))
            for (int i = 0; i < 3; ++i)
                piece(c, 494, ax + i * 13, ay, c.noise(x, 0, 99) < 0.5 ? 180 : 0, 0.18, 0.18, FarLight, -1, 2);
    }
}

void drawCastle(Canvas const& c, Area const& a) {
    double const ground = std::max(a.base - 30, 0.0);
    double const height = std::clamp(a.top - ground, 180.0, 420.0);
    double const step = 250 - 80 * a.density;
    int column = 0;
    for (double x = a.minX + 40; x < a.maxX + 40 && !c.full(); x += step, ++column) {
        double const w = 48 + 12 * std::floor(3 * c.noise(x, 0, 100));
        double const h = height * (0.45 + 0.45 * c.noise(x, 0, 101));
        double const roof = ground + h;

        // curtain wall up to the next tower
        if (x + step < a.maxX + 40) {
            double const wallH = height * 0.3;
            rect(c, x + step / 2, ground + wallH / 2, step, wallH, Far, -3, 0);
            for (double at = x + 24; at < x + step - 12; at += 24)
                rect(c, at, ground + wallH + 6, 13, 12, Far, -3, 0);
            for (int i = 0; i < 5; ++i) {
                double const bx = x + step * c.noise(x, i, 102), by = ground + wallH * c.noise(x, i, 103);
                line(c, bx - 9, by, bx + 9, by, 2, FarLight, -3, 1);
            }
        }

        rect(c, x, ground + h / 2, w, h, Far, -3, 3);
        rect(c, x - w / 2 + 3, ground + h / 2, 6, h, FarLight, -3, 4); // lit edge
        for (double at = ground + 30; at < roof - 20; at += 30) {
            double const shift = c.noise(x, at, 104) * (w - 20) - (w - 20) / 2;
            line(c, x + shift - 8, at, x + shift + 8, at, 2, FarLight, -3, 4);
        }
        for (double at = ground + h * 0.35; at < roof - 25; at += 55) {
            rect(c, x, at, 8, 18, Fill, -3, 5);
            piece(c, 497, x, at + 9, 0, 0.16, 0.16, Fill, -3, 5);
        }

        if (column % 2 == 0) { // pointed roof with a flag
            piece(c, 1889, x, roof + w * 0.45, 0, (w + 14) / 30, w * 0.9 / 30, Accent, -3, 6);
            line(c, x, roof + w * 0.85, x, roof + w * 0.9 + 26, 2, FarLight, -3, 6);
            piece(c, 494, x + 9, roof + w * 0.9 + 20, 0, 0.7, 0.28, Accent, -3, 7);
        } else { // battlements and a hanging banner
            rect(c, x, roof + 4, w + 10, 8, Far, -3, 4);
            for (int i = -1; i <= 1; ++i) rect(c, x + i * (w / 2 - 2), roof + 15, 12, 14, Far, -3, 4);
            Role const cloth = column % 4 == 1 ? Accent : Extra;
            rect(c, x, roof - 26, 22, 34, cloth, -3, 6);
            rect(c, x, roof - 26, 5, 34, Fill, -3, 7);
            piece(c, 1889, x, roof - 49, 0, 22.0 / 30, 0.4, cloth, -3, 6, true);
            piece(c, 1764, x, roof - 26, 0, 0.9, 0.9, Line, -3, 7);
        }
        // a gate, shields and torches along the wall
        double const mid = x + step / 2;
        if (column % 3 == 1) {
            rect(c, mid, ground + 24, 44, 48, Fill, -3, 2);
            disc(c, mid, ground + 48, 44, Fill, -3, 2);
            for (int i = -1; i <= 1; ++i) line(c, mid + i * 12, ground, mid + i * 12, ground + 60, 2, Panel, -3, 3);
            for (int i = 1; i <= 3; ++i) line(c, mid - 20, ground + i * 15, mid + 20, ground + i * 15, 2, Panel, -3, 3);
        } else {
            Role const paint = column % 2 ? Accent : Extra;
            rect(c, mid, ground + height * 0.2, 22, 18, paint, -3, 2);
            piece(c, 1889, mid, ground + height * 0.2 - 16, 0, 22.0 / 30, 14.0 / 30, paint, -3, 2, true);
            line(c, mid, ground + height * 0.2 - 16, mid, ground + height * 0.2 + 8, 3, Line, -3, 3);
        }
        for (double tx : { x + w / 2 + 14, x + step - w / 2 - 14 }) {
            double const ty = ground + height * 0.24;
            rect(c, tx, ty - 9, 4, 16, Panel, -3, 8);
            blob(c, tx, ty + 7, 26, Fog, -3, 9);
            triangle(c, tx, ty + 6, 10, 16, Extra, -3, 10);
            triangle(c, tx, ty + 3, 6, 9, Accent, -3, 11);
        }
        // clouds drifting behind
        double const cy = ground + height * (0.8 + 0.3 * c.noise(x, 0, 140));
        for (int i = 0; i < 4; ++i) disc(c, x + 60 + i * 17, cy + (i % 2 ? 6 : 0), 22 + 6 * (i % 3), Fill, -3, -2);
    }

    // one moon high over the start of the castle
    double const mx = a.minX + 190, my = ground + height * 0.98;
    blob(c, mx, my, 90, Fog, -3, -3);
    disc(c, mx, my, 62, Line, -3, -2);
    disc(c, mx - 12, my + 8, 14, FarLight, -3, -1);
    disc(c, mx + 10, my - 12, 9, FarLight, -3, -1);
}

void drawReef(Canvas const& c, Area const& a) {
    double const ground = std::max(a.base - 30, 0.0);
    double const height = std::clamp(a.top - ground, 180.0, 420.0);

    // A thick arm with round ends; angle is measured clockwise from straight up.
    auto arm = [&](double x, double y, double angle, double length, double width, Role role, int order,
                   double& tipX, double& tipY) {
        double const rad = angle * kPi / 180;
        tipX = x + std::sin(rad) * length;
        tipY = y + std::cos(rad) * length;
        rect(c, (x + tipX) / 2, (y + tipY) / 2, width, length, role, -3, order, angle);
        piece(c, 497, tipX, tipY, 0, width / 50, width / 50, role, -3, order);
    };

    double const step = 150 - 55 * a.density;
    int column = 0;
    for (double x = a.minX; x < a.maxX + 40 && !c.full(); x += step, ++column) {
        double const size = height * (0.16 + 0.16 * c.noise(x, 0, 110));
        if (column % 3 != 2) { // branching coral
            static Role const colours[3] = { Accent, FarLight, Far };
            Role const role = colours[std::size_t(c.noise(x, 0, 111) * 3) % 3];
            double tx, ty;
            arm(x, ground, 0, size, 14, role, 4, tx, ty);
            for (int side = -1; side <= 1; side += 2) {
                double bx, by, cx, cy;
                double const angle = side * (30 + 20 * c.noise(x, side, 112));
                arm(x, ground + size * (side < 0 ? 0.55 : 0.8), angle, size * 0.7, 10, role, 4, bx, by);
                arm(bx, by, angle * 0.2, size * 0.45, 7, role, 4, cx, cy);
            }
            double ux, uy;
            arm(tx, ty, (c.noise(x, 0, 113) - 0.5) * 50, size * 0.55, 8, role, 4, ux, uy);
        }
        // swaying seaweed behind the coral
        double px = x + step * 0.5, py = ground;
        int const parts = 5 + int(6 * c.noise(x, 0, 114));
        for (int i = 0; i < parts && !c.full(); ++i) {
            double const angle = 24 * std::sin(i * 1.3 + column);
            double tx, ty;
            arm(px, py, angle, height * 0.075, 7, Far, 1, tx, ty);
            px = tx;
            py = ty;
        }
    }

    // fan corals, rocks on the sea bed, and every so often a wrecked ship
    int spot = 0;
    for (double x = a.minX + 90; x < a.maxX && !c.full(); x += 210 - 60 * a.density, ++spot) {
        double const r = c.noise(x, 0, 130);
        double const fan = height * (0.2 + 0.14 * r);
        for (int i = -4; i <= 4; ++i) {
            double const at = i * 17 * kPi / 180;
            double const tx = x + std::sin(at) * fan, ty = ground + std::cos(at) * fan;
            line(c, x, ground, tx, ty, 3.5, FarLight, -3, 2);
            disc(c, tx, ty, 6, FarLight, -3, 2);
        }
        for (int i = 0; i < 4; ++i) {
            double const d = 12 + 18 * c.noise(x, i, 131);
            disc(c, x + 40 + i * 17, ground, d, Fill, -3, 6);
            disc(c, x + 40 + i * 17 - d * 0.18, ground + d * 0.2, d * 0.25, Panel, -3, 7);
        }
        if (spot % 4 == 1) {
            double const wx = x + 120, lean = -9;
            rect(c, wx, ground + 28, 150, 46, Panel, -3, 7, lean);
            triangle(c, wx + 95, ground + 14, 48, 56, Panel, -3, 7, 90 + lean);
            for (int i = 0; i < 4; ++i)
                line(c, wx - 70, ground + 12 + i * 13, wx + 70, ground + 34 + i * 13, 2.5, Fill, -3, 8);
            for (int i = -1; i <= 1; ++i) {
                disc(c, wx + i * 36, ground + 34 + i * 6, 13, Fill, -3, 9);
                circle(c, wx + i * 36, ground + 34 + i * 6, 7, Extra, -3, 9);
            }
            line(c, wx - 20, ground + 45, wx - 48, ground + 190, 8, Panel, -3, 6);
            line(c, wx - 75, ground + 150, wx - 8, ground + 162, 5, Panel, -3, 6);
            triangle(c, wx - 20, ground + 120, 48, 58, FarLight, -3, 5, 14);
        }
    }

    // schools of fish and drifting jellyfish
    int school = 0;
    for (double x = a.minX + 140; x < a.maxX && !c.full(); x += 260 - 100 * a.density, ++school) {
        double const y = ground + height * (0.35 + 0.5 * c.noise(x, 0, 132));
        double const way = c.noise(x, 0, 133) < 0.5 ? -1 : 1;
        if (school % 3 == 2) {
            if (!clearAround(c, x, y)) continue;
            disc(c, x, y, 26, FarLight, -1, 2);
            rect(c, x, y - 7, 26, 9, FarLight, -1, 2);
            for (int i = -2; i <= 2; ++i) {
                line(c, x + i * 5, y - 10, x + i * 6 + 4, y - 24, 1.6, Line, -1, 3);
                line(c, x + i * 6 + 4, y - 24, x + i * 5, y - 38, 1.2, Line, -1, 3);
            }
            continue;
        }
        Role const role = school % 2 ? Extra : Accent;
        for (int i = 0; i < 5; ++i) {
            double const fx = x + i * 19 * way + 8 * c.noise(x, i, 134);
            double const fy = y + 26 * (c.noise(x, i, 135) - 0.5);
            if (!clearAround(c, fx, fy)) continue;
            rect(c, fx, fy, 9, 6, role, -1, 2);
            disc(c, fx + 4.5 * way, fy, 6, role, -1, 2);
            triangle(c, fx - 7 * way, fy, 9, 7, role, -1, 2, 90 * way);
            piece(c, 1764, fx + 4 * way, fy + 1, 0, 0.18, 0.18, Fill, -1, 3);
        }
    }

    // shafts of light from the surface
    for (double x = a.minX + 80; x < a.maxX && !c.full(); x += 320)
        piece(c, 503, x, ground + height * 0.6, 200, 1.6 + c.noise(x, 0, 115), height / 30, Fog, -3, 11);

    // columns of rising bubbles
    for (double x = a.minX + 30; x < a.maxX && !c.full(); x += 190 - 90 * a.density) {
        double y = ground + 20 + height * 0.4 * c.noise(x, 0, 116);
        for (int i = 0; i < 6; ++i) {
            double const radius = 3 + 6 * c.noise(x, i, 117);
            double const bx = x + 12 * std::sin(i * 1.7);
            if (clearAround(c, bx, y))
                for (int q = 0; q < 4; ++q) // 1831 is a quarter arc of radius 30
                    piece(c, 1831, bx, y, q * 90, radius / 30, radius / 30, Line, -1, 2);
            y += 24 + 14 * c.noise(x, i, 118);
        }
    }
}

} // namespace deco

namespace deco {

void drawForest(Canvas const& c, Area const& a) {
    double const ground = groundOf(a), height = heightOf(a);
    double const step = 130 - 50 * a.density;
    int column = 0;
    for (double x = a.minX; x < a.maxX + 40 && !c.full(); x += step, ++column) {
        double const h = height * (0.35 + 0.45 * c.noise(x, 0, 200));
        bool const front = column % 2 == 0;
        Role const leaf = front ? Far : FarLight;
        int const order = front ? 4 : 1;
        if (column % 5 == 3) { // pine
            rect(c, x, ground + h * 0.2, 12, h * 0.4, Panel, -3, order);
            for (int i = 0; i < 4; ++i)
                triangle(c, x, ground + h * (0.4 + i * 0.18), 90 - i * 17, 56 - i * 7, leaf, -3, order + 1);
        } else { // broad crown made of overlapping discs
            rect(c, x, ground + h / 2, 14, h, Panel, -3, order);
            line(c, x, ground + h * 0.55, x - 28, ground + h * 0.75, 6, Panel, -3, order);
            line(c, x, ground + h * 0.65, x + 26, ground + h * 0.85, 5, Panel, -3, order);
            for (int i = 0; i < 9; ++i) {
                double const dx = 80 * (c.noise(x, i, 201) - 0.5), dy = 46 * (c.noise(x, i, 202) - 0.5);
                disc(c, x + dx, ground + h + dy, 30 + 30 * c.noise(x, i, 203), leaf, -3, order + 1);
            }
            for (int i = 0; i < 4; ++i) // fruit
                disc(c, x + 70 * (c.noise(x, i, 204) - 0.5), ground + h + 40 * (c.noise(x, i, 205) - 0.5), 7,
                     Extra, -3, order + 2);
        }
        // bushes, tall grass, flowers and mushrooms at the foot
        for (int i = 0; i < 5; ++i) {
            double const bx = x + step * c.noise(x, i, 206);
            double const d = 18 + 24 * c.noise(x, i, 207);
            disc(c, bx, ground + d * 0.12, d, Far, -3, 7);
            line(c, bx + 9, ground, bx + 9 + 8 * (c.noise(x, i, 208) - 0.5), ground + 26 * c.noise(x, i, 209) + 8, 2,
                 Accent, -3, 8);
        }
        double const fx = x + step * 0.3;
        if (column % 2) {
            line(c, fx, ground, fx, ground + 22, 2, Accent, -3, 9);
            for (int i = 0; i < 5; ++i)
                disc(c, fx + 6 * std::cos(i * 1.2566), ground + 22 + 6 * std::sin(i * 1.2566), 7, Extra, -3, 9);
            disc(c, fx, ground + 22, 5, Accent, -3, 10);
        } else {
            rect(c, fx, ground + 8, 6, 16, Line, -3, 9);
            triangle(c, fx, ground + 19, 26, 14, Extra, -3, 10);
        }
    }
}

void drawCrystals(Canvas const& c, Area const& a) {
    double const ground = groundOf(a), height = heightOf(a);
    double const step = 170 - 60 * a.density;
    int column = 0;
    for (double x = a.minX; x < a.maxX + 40 && !c.full(); x += step, ++column) {
        // a cluster growing from the ground, and now and then one from above
        int const count = 3 + int(3 * c.noise(x, 0, 210));
        bool const above = column % 3 == 1;
        double const at = above ? ground + height * 1.05 : ground;
        for (int i = 0; i < count; ++i) {
            double const lean = (i - (count - 1) / 2.0) * 17 + 8 * (c.noise(x, i, 211) - 0.5);
            double const h = height * (0.12 + 0.26 * c.noise(x, i, 212));
            double const w = 16 + 18 * c.noise(x, i, 213);
            double const way = above ? 180 - lean : lean;
            double const rad = way * kPi / 180;
            double const px = x + (i - count / 2.0) * 15 + std::sin(rad) * h / 2;
            double const py = at + std::cos(rad) * h / 2;
            triangle(c, px, py, w, h, i % 2 ? Far : FarLight, -3, 2 + i % 2, way);
            line(c, px - std::sin(rad) * h * 0.4, py - std::cos(rad) * h * 0.4, px + std::sin(rad) * h * 0.45,
                 py + std::cos(rad) * h * 0.45, 1.4, Line, -3, 5);
        }
        blob(c, x, at, 70, Fog, -3, 6);
        // snow drifts
        for (int i = 0; i < 4; ++i)
            disc(c, x + i * step / 4, ground - 4, 30 + 22 * c.noise(x, i, 214), Panel, -3, 7);
        // a snowflake hanging in the air
        double const sx = x + step / 2, sy = ground + height * (0.45 + 0.45 * c.noise(x, 0, 215));
        double const r = 8 + 14 * c.noise(x, 0, 216);
        if (clearAround(c, sx, sy))
            for (int i = 0; i < 3; ++i) {
                double const ang = i * kPi / 3;
                line(c, sx - r * std::cos(ang), sy - r * std::sin(ang), sx + r * std::cos(ang),
                     sy + r * std::sin(ang), 1.4, Extra, -1, 2);
            }
    }
}

void drawSkyline(Canvas const& c, Area const& a) {
    double const ground = groundOf(a), height = heightOf(a);
    // the sun, then two rows of buildings
    double const sunX = a.minX + 260, sunY = ground + height * 0.62;
    blob(c, sunX, sunY, 150, Fog, -3, -3);
    disc(c, sunX, sunY, 150, Accent, -3, -2);
    for (int i = 0; i < 5; ++i) rect(c, sunX, sunY - 8 - i * 14, 156, 2.5 + i, Fill, -3, -1);

    for (int depth = 0; depth < 2; ++depth) {
        double const step = (depth ? 118 : 86) - 24 * a.density;
        int column = 0;
        for (double x = a.minX + depth * 41; x < a.maxX + 40 && !c.full(); x += step, ++column) {
            double const w = step * (0.55 + 0.35 * c.noise(x, depth, 220));
            double const h = height * (depth ? 0.18 + 0.3 * c.noise(x, depth, 221) : 0.35 + 0.45 * c.noise(x, depth, 221));
            Role const wall = depth ? Panel : Far;
            int const order = depth * 4;
            rect(c, x, ground + h / 2, w, h, wall, -3, order);
            line(c, x - w / 2, ground + h, x + w / 2, ground + h, 2, Line, -3, order + 2);
            for (double wy = ground + 16; wy < ground + h - 10; wy += 18)
                for (double wx = x - w / 2 + 9; wx < x + w / 2 - 6; wx += 13)
                    if (c.noise(wx, wy, 222) < 0.3 * a.density + 0.08)
                        rect(c, wx, wy, 5, 8, c.noise(wx, wy, 223) < 0.6 ? Extra : FarLight, -3, order + 1);
            if (column % 3 == 0) { // aerial with a lamp
                line(c, x, ground + h, x, ground + h + 30, 2, FarLight, -3, order + 1);
                disc(c, x, ground + h + 32, 5, Accent, -3, order + 2);
            } else if (column % 3 == 1) {
                rect(c, x, ground + h + 6, w * 0.5, 12, wall, -3, order);
            }
        }
    }
}

void drawAmbient(Canvas const& c, Area const& a, bool hanging) {
    double const height = std::max(a.top - a.base, 200.0);
    double const step = 150 - 70 * a.density;
    int column = 0;
    for (double x = a.minX + 75; x < a.maxX && !c.full(); x += step, ++column) {
        double const r = c.noise(x, 0, 230);
        double const y = a.base + height * (0.15 + 0.75 * c.noise(x, 0, 231));
        switch (int(r * 5)) {
            case 0: // a chain hanging from above with a pendant
                if (hanging) {
                    double const from = a.base + height + 40;
                    double const to = from - 60 - 90 * c.noise(x, 0, 232);
                    bool free = true;
                    for (double at = to - 15; at < from && free; at += 15)
                        free = !c.blocked(int(std::floor(x / 15)), int(std::floor(at / 15)));
                    if (!free) break;
                    for (double at = to + 8; at < from; at += 13) circle(c, x, at, 5, FarLight, -1, 1);
                    polygon(c, x, to - 6, 12, 4, 0, 2, FarLight, -1, 2);
                    piece(c, 1764, x, to - 6, 0, 0.7, 0.7, Extra, -1, 3);
                }
                break;
            case 1: // a few small squares tumbling together
                for (int i = 0; i < 4; ++i) {
                    double const px = x + 60 * (c.noise(x, i, 233) - 0.5), py = y + 50 * (c.noise(x, i, 234) - 0.5);
                    if (clearAround(c, px, py))
                        piece(c, 1755, px, py, 90 * c.noise(x, i, 235), 0.14 + 0.24 * c.noise(x, i, 236),
                              0.14 + 0.24 * c.noise(x, i, 236), i % 2 ? Far : FarLight, -1, 1);
                }
                break;
            case 2: // an orb inside two rings
                if (clearAround(c, x, y)) {
                    blob(c, x, y, 28, Fog, -1, 0);
                    disc(c, x, y, 7, Extra, -1, 3);
                    circle(c, x, y, 9, FarLight, -1, 2);
                    circle(c, x, y, 16 + 8 * c.noise(x, 0, 237), Far, -1, 1);
                }
                break;
            case 3: // streaks of light
                for (int i = 0; i < 3; ++i) {
                    double const px = x + 40 * c.noise(x, i, 238), py = y + i * 9;
                    if (clearAround(c, px, py))
                        piece(c, 1754, px, py, 0, 1 + 2 * c.noise(x, i, 239), 1.6, Extra, -1, 1);
                }
                break;
            default: // a tall soft beam
                piece(c, 503, x, a.base + height * 0.35, 0, 0.6 + c.noise(x, 0, 240), height * 0.7 / 20, Fog, -3, 11);
                break;
        }
    }
}

} // namespace deco
