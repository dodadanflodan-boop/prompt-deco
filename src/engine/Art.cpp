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
        if (r > 0.8) line(c, x - 12, y - 12, x + 12, y + 12, 3, Fill, 5, 12);
    } else if (style == Blocks::Bricks) {
        rect(c, x - 7.5, y + 7.5, 13, 12.5, Panel, 5, 10);
        rect(c, x + 7.5, y + 7.5, 13, 12.5, Panel, 5, 10);
        rect(c, x, y - 7.5, 28, 12.5, r < 0.3 ? Fill : Panel, 5, 10);
        piece(c, 1753, x, y + 13.5, 0, 0.85, 1.4, Line, 5, 11);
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
            int const sides = r < 0.5 ? 6 : 4;
            double const radius = 55 + 45 * c.noise(x, 0, 95);
            double const cy = a.base + height * (0.3 + 0.4 * c.noise(x, 0, 96));
            for (int ring = 0; ring < 2; ++ring) {
                double const size = radius * (ring ? 0.78 : 1);
                for (int i = 0; i < sides; ++i) {
                    double const from = 2 * kPi * i / sides, to = 2 * kPi * (i + 1) / sides;
                    line(c, x + size * std::cos(from), cy + size * std::sin(from), x + size * std::cos(to),
                         cy + size * std::sin(to), ring ? 1 : thick, ring ? Far : role, -3, 10);
                }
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
            rect(c, x, roof - 26, 22, 34, Accent, -3, 6);
            piece(c, 1889, x, roof - 49, 0, 22.0 / 30, 0.4, Accent, -3, 6, true);
            piece(c, 1764, x, roof - 26, 0, 0.9, 0.9, Line, -3, 7);
        }
    }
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
