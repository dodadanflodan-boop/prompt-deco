#pragma once
// Small drawing helpers shared by the art files.
#include <algorithm>
#include <cmath>

#include "Art.hpp"

namespace deco::shapes {


inline constexpr double kPi = 3.14159265358979323846;

inline void piece(Canvas const& c, int id, double x, double y, double rotation, double sx, double sy, Role role,
           int zLayer, int zOrder, bool flipY = false) {
    c.add({ id, x, y, rotation, sx, sy, false, flipY, role, zLayer, zOrder });
}

// A rectangle of the given size (object 495 is a plain 40x40 square).
inline void rect(Canvas const& c, double x, double y, double w, double h, Role role, int zLayer, int zOrder,
          double rotation = 0) {
    piece(c, 495, x, y, rotation, w / 40.0, h / 40.0, role, zLayer, zOrder);
}

// A straight line between two points (object 1753 is a 30x1 hairline).
inline void line(Canvas const& c, double x1, double y1, double x2, double y2, double thickness, Role role,
          int zLayer, int zOrder) {
    double const length = std::hypot(x2 - x1, y2 - y1);
    if (length < 1) return;
    double const rotation = -std::atan2(y2 - y1, x2 - x1) * 180.0 / kPi;
    piece(c, 1753, (x1 + x2) / 2, (y1 + y2) / 2, rotation, length / 30.0, thickness, role, zLayer, zOrder);
}

// A soft round light made of four quarter gradients (object 504 is 20x20).
inline void blob(Canvas const& c, double x, double y, double radius, Role role, int zLayer, int zOrder) {
    struct Quarter { int dx, dy; double rotation; };
    for (auto const& q : { Quarter{ -1, 1, 0 }, Quarter{ 1, 1, 90 }, Quarter{ 1, -1, 180 }, Quarter{ -1, -1, 270 } })
        piece(c, 504, x + q.dx * radius / 2, y + q.dy * radius / 2, q.rotation, radius / 20, radius / 20,
              role, zLayer, zOrder);
}

inline void disc(Canvas const& c, double x, double y, double diameter, Role role, int zLayer, int zOrder) {
    piece(c, 497, x, y, 0, diameter / 50.0, diameter / 50.0, role, zLayer, zOrder); // 497 is 50x50
}

// A triangle standing on its base, pointing `rotation` degrees clockwise from up.
inline void triangle(Canvas const& c, double x, double y, double w, double h, Role role, int zLayer, int zOrder,
              double rotation = 0) {
    piece(c, 1889, x, y, rotation, w / 30.0, h / 30.0, role, zLayer, zOrder);
}

inline void circle(Canvas const& c, double x, double y, double radius, Role role, int zLayer, int zOrder) {
    for (int q = 0; q < 4; ++q) // 1831 is a quarter arc of radius 30
        piece(c, 1831, x, y, q * 90, radius / 30, radius / 30, role, zLayer, zOrder);
}

inline void polygon(Canvas const& c, double x, double y, double radius, int sides, double turn, double thickness,
             Role role, int zLayer, int zOrder) {
    for (int i = 0; i < sides; ++i) {
        double const from = turn + 2 * kPi * i / sides, to = turn + 2 * kPi * (i + 1) / sides;
        line(c, x + radius * std::cos(from), y + radius * std::sin(from), x + radius * std::cos(to),
             y + radius * std::sin(to), thickness, role, zLayer, zOrder);
    }
}

inline double groundOf(Area const& a) { return std::max(a.base - 30, 0.0); }
inline double heightOf(Area const& a) { return std::clamp(a.top - groundOf(a), 180.0, 420.0); }

// True when no gameplay object is close to the point.
inline bool clearAround(Canvas const& c, double x, double y) {
    int const cx = int(std::floor(x / 15)), cy = int(std::floor(y / 15));
    for (int i = -2; i <= 2; ++i)
        for (int j = -1; j <= 1; ++j)
            if (c.blocked(cx + i, cy + j)) return false;
    return true;
}

} // namespace deco::shapes
