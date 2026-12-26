#include "Engine.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <set>
#include <tuple>
#include <unordered_set>

namespace deco {
namespace {

constexpr double kCell = 15.0;      // half a block
constexpr double kPi = 3.14159265358979323846;
constexpr int kMaxCells = 2'000'000; // safety net against absurd coordinates

using Key = std::uint64_t;

Key key(int cx, int cy) {
    return (Key(std::uint32_t(cx)) << 32) | std::uint32_t(cy);
}
int keyX(Key k) { return int(std::int32_t(std::uint32_t(k >> 32))); }
int keyY(Key k) { return int(std::int32_t(std::uint32_t(k))); }

using Cells = std::unordered_set<Key>;

bool isThin(LayoutObject const& o) {
    return o.w < 22 || o.h < 22;
}

// Marks every cell whose centre lies inside the rectangle.
void rasterize(LayoutObject const& o, Cells& cells) {
    int const x0 = int(std::ceil((o.x - o.w / 2) / kCell - 0.5 - 1e-6));
    int const x1 = int(std::floor((o.x + o.w / 2) / kCell - 0.5 - 1e-6));
    int const y0 = int(std::ceil((o.y - o.h / 2) / kCell - 0.5 - 1e-6));
    int const y1 = int(std::floor((o.y + o.h / 2) / kCell - 0.5 - 1e-6));
    for (int x = x0; x <= x1; ++x)
        for (int y = y0; y <= y1; ++y) {
            if (cells.size() >= std::size_t(kMaxCells)) return;
            cells.insert(key(x, y));
        }
}

// Stable per-position randomness, so the same spot looks the same for the same seed.
double noise(std::uint32_t seed, double x, double y, int salt) {
    std::uint64_t h = 1469598103934665603ull;
    for (std::uint64_t v : { std::uint64_t(seed), std::uint64_t(std::llround(x * 4)),
                             std::uint64_t(std::llround(y * 4)), std::uint64_t(salt) }) {
        h ^= v;
        h *= 1099511628211ull;
        h ^= h >> 29;
    }
    h *= 0xbf58476d1ce4e5b9ull;
    h ^= h >> 31;
    return double(h >> 11) / double(1ull << 53);
}

int pick(std::vector<int> const& ids, double r) {
    return ids[std::min(ids.size() - 1, std::size_t(r * double(ids.size())))];
}

// Native size of each prop, in level units, so it can be seated exactly on a surface.
struct Size { double w, h; };
Size sizeOf(int id) {
    switch (id) {
        case 41: return { 19.5, 69.5 };
        case 106: return { 27, 65.5 };
        case 110: return { 19.5, 34 };
        case 406: return { 13.5, 14 };
        case 414: return { 13.5, 13.5 };
        case 450: return { 47.5, 60 };
        case 451: return { 36, 38.5 };
        case 452: return { 25.5, 21.5 };
        case 906: return { 25, 20.5 };
        case 907: return { 69.5, 22.5 };
        case 909: return { 20, 17 };
        case 939: return { 16.5, 17.5 };
        case 940: return { 24.5, 31 };
        case 941: return { 12, 16 };
        case 1596: return { 19.5, 16.5 };
        case 3086: return { 28, 25 };
        case 3088: return { 29, 20 };
        default: return { 30, 30 };
    }
}

struct Run { int line, from, to, dir; }; // dir: 0 top, 1 right, 2 bottom, 3 left

} // namespace

std::vector<double> beatPositions(std::vector<SpeedChange> changes, int startSpeed, double bpm,
                                  double songOffset, double minX, double maxX, int every) {
    std::vector<double> out;
    if (!(bpm >= 20 && bpm <= 400) || every < 1 || !(maxX >= minX)) return out;
    // Player speed in level units per second.
    auto unitsPerSecond = [](int speed) {
        switch (speed) {
            case 1: return 251.16;
            case 2: return 387.42;
            case 3: return 468.0;
            case 4: return 576.0;
            default: return 311.58;
        }
    };
    std::sort(changes.begin(), changes.end(), [](auto const& a, auto const& b) { return a.x < b.x; });

    double const interval = 60.0 / bpm * every;
    double const offset = std::isfinite(songOffset) && songOffset > 0 ? std::fmod(songOffset, interval) : 0.0;
    double next = offset > 0 ? interval - offset : 0.0; // time of the next beat
    double x = 0, time = 0;
    double speed = unitsPerSecond(startSpeed);
    std::size_t change = 0;

    while (out.size() < 2000) {
        double const beatX = x + (next - time) * speed;
        if (change < changes.size() && changes[change].x < beatX) {
            double const cx = std::max(changes[change].x, x);
            time += (cx - x) / speed;
            x = cx;
            speed = unitsPerSecond(changes[change].speed);
            ++change;
            continue;
        }
        if (beatX > maxX) break;
        if (beatX >= minX) out.push_back(beatX);
        x = beatX;
        time = next;
        next += interval;
    }
    return out;
}

Result decorate(std::vector<LayoutObject> const& layout, Theme const& theme, Options const& options) {
    Result result;
    double const density = std::clamp(options.density, 0.0, 1.0);

    Cells solid, targetSolid, slopeCells, keepClear;
    double minX = 1e18, maxX = -1e18, minY = 1e18, maxY = -1e18;
    bool anyTarget = false;

    for (auto const& o : layout) {
        if (!std::isfinite(o.x) || !std::isfinite(o.y) || !(o.w > 0) || !(o.h > 0)) continue;
        if (std::abs(o.x) > 3e6 || std::abs(o.y) > 3e5 || o.w > 3000 || o.h > 3000) continue;
        if (o.target) {
            anyTarget = true;
            minX = std::min(minX, o.x - o.w / 2);
            maxX = std::max(maxX, o.x + o.w / 2);
            minY = std::min(minY, o.y - o.h / 2);
            maxY = std::max(maxY, o.y + o.h / 2);
        }
        switch (o.kind) {
            case Kind::Solid:
                // Slabs and planks do not fit the half-block grid; they are drawn on their own below.
                if (isThin(o)) rasterize(o, keepClear);
                else {
                    rasterize(o, solid);
                    if (o.target) rasterize(o, targetSolid);
                }
                break;
            case Kind::Slope: rasterize(o, slopeCells); break;
            case Kind::Hazard:
            case Kind::Interactive: {
                // Hitboxes of spikes are tiny, so reserve a whole block around them.
                LayoutObject area = o;
                area.w = std::max(o.w, 30.0);
                area.h = std::max(o.h, 30.0);
                rasterize(area, keepClear);
                break;
            }
        }
    }
    if (!anyTarget) return result;

    auto full = [&] { return result.pieces.size() >= options.maxPieces; };
    auto add = [&](Piece p) {
        if (full()) {
            result.truncated = true;
            return;
        }
        result.pieces.push_back(p);
    };
    auto occupied = [&](int x, int y) { return solid.count(key(x, y)) || slopeCells.count(key(x, y)); };
    auto blocked = [&](int x, int y) { return occupied(x, y) || keepClear.count(key(x, y)); };

    // ---- find the exposed edges of the platforms and merge them into runs ----
    std::set<std::tuple<int, int, int>> edges; // dir, line, position along the line
    for (Key k : targetSolid) {
        int const x = keyX(k), y = keyY(k);
        if (!occupied(x, y + 1)) edges.insert({ 0, y, x });
        if (!occupied(x + 1, y)) edges.insert({ 1, x, y });
        if (!occupied(x, y - 1) && y > 0) edges.insert({ 2, y, x }); // not on the ground
        if (!occupied(x - 1, y)) edges.insert({ 3, x, y });
    }
    std::vector<Run> runs;
    for (auto const& [dir, line, pos] : edges) {
        // Long runs are split so a single glow never stretches too far.
        if (!runs.empty() && runs.back().dir == dir && runs.back().line == line &&
            runs.back().to + 1 == pos && pos - runs.back().from < 16)
            runs.back().to = pos;
        else runs.push_back({ line, pos, pos, dir });
    }

    // ---- outlines and edge glow ----
    for (auto const& r : runs) {
        double const length = (r.to - r.from + 1) * kCell;
        double const mid = (r.from * kCell) + length / 2;
        double const inset = theme.thickLines ? 1.5 : 0.75;
        double x = mid, y = mid;
        if (r.dir == 0) y = (r.line + 1) * kCell - inset;
        if (r.dir == 2) y = r.line * kCell + inset;
        if (r.dir == 1) x = (r.line + 1) * kCell - inset;
        if (r.dir == 3) x = r.line * kCell + inset;
        double const rotation = r.dir * 90.0;

        add({ theme.thickLines ? 1202 : 468, x, y, rotation, length / 30.0, 1, false, false, Line, 5, 14 });

        if (options.glow) {
            // Object 503 is a 30x20 gradient, bright along its bottom edge.
            double gx = mid, gy = mid;
            if (r.dir == 0) gy = (r.line + 1) * kCell + 10;
            if (r.dir == 2) gy = r.line * kCell - 10;
            if (r.dir == 1) gx = (r.line + 1) * kCell + 10;
            if (r.dir == 3) gx = r.line * kCell - 10;
            if (!(r.dir == 2 && r.line * kCell < 20))
                add({ 503, gx, gy, rotation, length / 30.0, 1, false, false, Glow, 1, 2 });
        }
    }

    // ---- solid backing: merge cells into as few rectangles as possible ----
    {
        std::vector<std::pair<int, int>> sorted;
        sorted.reserve(targetSolid.size());
        for (Key k : targetSolid) sorted.push_back({ keyY(k), keyX(k) });
        std::sort(sorted.begin(), sorted.end());
        Cells used;
        for (auto const& [cy, cx] : sorted) {
            if (used.count(key(cx, cy))) continue;
            auto freeCell = [&](int x, int y) {
                return targetSolid.count(key(x, y)) && !used.count(key(x, y));
            };
            int w = 1;
            while (w < 16 && freeCell(cx + w, cy)) ++w;
            int h = 1;
            for (bool grow = true; grow && h < 16;) {
                for (int i = 0; i < w; ++i)
                    if (!freeCell(cx + i, cy + h)) grow = false;
                if (grow) ++h;
            }
            for (int i = 0; i < w; ++i)
                for (int j = 0; j < h; ++j) used.insert(key(cx + i, cy + j));
            // Object 495 is a plain 40x40 square.
            add({ 495, (cx + w / 2.0) * kCell, (cy + h / 2.0) * kCell, 0, w * kCell / 40.0,
                  h * kCell / 40.0, false, false, Fill, 5, 8 });
            // Big solid areas get one emblem so they do not read as a flat grid.
            double const ex = (cx + w / 2.0) * kCell, ey = (cy + h / 2.0) * kCell;
            if (options.blockDesign && w >= 4 && h >= 4 && noise(options.seed, ex, ey, 5) < density)
                add({ 395, ex, ey, 0, 0.9, 0.9, false, false, Line, 5, 13 });
        }
    }

    // ---- slabs, planks and other thin solids: backing and rim at their exact size ----
    for (auto const& o : layout) {
        if (!o.target || o.kind != Kind::Solid || !isThin(o)) continue;
        if (!(o.w >= 8) || !(o.h >= 8) || o.w > 3000 || o.h > 3000) continue;
        add({ 495, o.x, o.y, 0, o.w / 40.0, o.h / 40.0, false, false, Fill, 5, 8 });
        add({ 468, o.x, o.y + o.h / 2 - 0.75, 0, o.w / 30.0, 1, false, false, Line, 5, 14 });
        if (options.glow)
            add({ 503, o.x, o.y + o.h / 2 + 10, 0, o.w / 30.0, 1, false, false, Glow, 1, 2 });
    }

    // ---- block designs ----
    std::set<std::pair<long long, long long>> done;
    if (options.blockDesign && !theme.panels.empty()) {
        for (auto const& o : layout) {
            if (!o.target || o.kind != Kind::Solid) continue;
            if (std::abs(o.w - 30) > 1.5 || std::abs(o.h - 30) > 1.5) continue;
            if (!done.insert({ std::llround(o.x), std::llround(o.y) }).second) continue;
            // One design per platform style, with occasional variation.
            double const r = noise(options.seed, o.x, o.y, 1);
            int const id = r < 0.8 ? theme.panels.front() : pick(theme.panels, noise(options.seed, o.x, o.y, 2));
            add({ id, o.x, o.y, 0, 0.82, 0.82, false, false, Panel, 5, 10 });
            if (noise(options.seed, o.x, o.y, 3) < density * 0.18)
                add({ 1764, o.x, o.y, 0, 1, 1, false, false, Accent, 5, 12 });
        }
    }

    // ---- slopes: a bright line along the diagonal ----
    for (auto const& o : layout) {
        if (!o.target || o.kind != Kind::Slope || !(o.w > 0) || !(o.h > 0)) continue;
        int const turns = ((int(std::llround(o.rotation / 90.0)) % 4) + 4) % 4;
        double const lw = (turns % 2) ? o.h : o.w;
        double const lh = (turns % 2) ? o.w : o.h;
        // The unrotated slope rises from bottom-left to top-right.
        double ax = -lw / 2, ay = -lh / 2, bx = lw / 2, by = lh / 2;
        if (o.flipX) { ax = -ax; bx = -bx; }
        if (o.flipY) { ay = -ay; by = -by; }
        for (int i = 0; i < turns; ++i) { // quarter turn clockwise
            double t = ax; ax = ay; ay = -t;
            t = bx; bx = by; by = -t;
        }
        double const dx = bx - ax, dy = by - ay;
        double const length = std::hypot(dx, dy);
        double const angle = -std::atan2(dy, dx) * 180.0 / kPi; // GD rotates clockwise
        add({ theme.thickLines ? 1202 : 468, o.x, o.y, angle, length / 30.0, 1, false, false, Line, 5, 15 });
    }

    // ---- glow under hazards ----
    if (options.glow) {
        for (auto const& o : layout) {
            if (!o.target || o.kind != Kind::Hazard) continue;
            add({ 503, o.x, o.y, o.flipY ? o.rotation + 180 : o.rotation, 1.2, 1.3, false, false, Glow, 1, 3 });
        }
    }

    // ---- outer corner lights ----
    if (options.glow) {
        for (Key k : targetSolid) {
            int const x = keyX(k), y = keyY(k);
            struct Corner { int dx, dy; double rotation; };
            // Object 504 is a 20x20 quarter glow, bright at its bottom-right corner.
            for (auto const& c : { Corner{ -1, 1, 0 }, Corner{ 1, 1, 90 }, Corner{ 1, -1, 180 }, Corner{ -1, -1, 270 } }) {
                if (occupied(x + c.dx, y) || occupied(x, y + c.dy) || occupied(x + c.dx, y + c.dy)) continue;
                if (c.dy < 0 && y <= 0) continue;
                double const cornerX = (x + (c.dx > 0 ? 1 : 0)) * kCell;
                double const cornerY = (y + (c.dy > 0 ? 1 : 0)) * kCell;
                add({ 504, cornerX + c.dx * 10, cornerY + c.dy * 10, c.rotation, 1, 1, false, false, Glow, 1, 2 });
                if (density >= 0.5)
                    add({ 1764, cornerX - c.dx * 4, cornerY - c.dy * 4, 0, 0.6, 0.6, false, false, Accent, 5, 16 });
            }
        }
    }

    // ---- props standing on and hanging from platforms ----
    for (auto const& r : runs) {
        bool const top = r.dir == 0;
        if (!top && r.dir != 2) continue;
        auto const& pool = top ? theme.surface : theme.hanging;
        if (pool.empty()) continue;
        for (int cell = r.from; cell + 1 <= r.to; cell += 2) { // one slot per block
            double const cx = (cell + 1) * kCell;
            double const surfaceY = (top ? r.line + 1 : r.line) * kCell;
            int const salt = top ? 10 : 20;
            if (noise(options.seed, cx, surfaceY, salt) > density * (top ? 0.55 : 0.3)) continue;
            int const id = pick(pool, noise(options.seed, cx, surfaceY, salt + 1));
            Size const size = sizeOf(id);
            double const s = std::min(1.0, 40.0 / size.w) * (0.8 + 0.3 * noise(options.seed, cx, surfaceY, salt + 2));
            double const height = size.h * s;
            // The space the prop needs must be free of blocks, spikes, orbs and portals.
            int const needed = int(std::ceil(height / kCell));
            int const half = std::max(1, int(std::ceil(size.w * s / 2 / kCell)));
            bool fits = true;
            for (int i = 0; i < needed && fits; ++i) {
                int const row = top ? r.line + 1 + i : r.line - 1 - i;
                if (row < 0) fits = false;
                for (int col = cell + 1 - half; col < cell + 1 + half && fits; ++col)
                    if (blocked(col, row)) fits = false;
            }
            if (!fits) continue;
            double const y = top ? surfaceY + height / 2 : surfaceY - height / 2;
            add({ id, cx, y, 0, s, s, noise(options.seed, cx, surfaceY, salt + 3) < 0.5, !top,
                  Accent, 3, 4 });
        }
    }

    // ---- floating details and background scenery ----
    double const top = std::max(maxY, 150.0) + 120;
    if (!theme.particles.empty() && density > 0) {
        double const step = 90;
        for (double x = std::floor(minX / step) * step; x < maxX && !full(); x += step) {
            for (double y = std::max(30.0, std::floor((minY - 90) / step) * step + 30); y < top; y += step) {
                if (noise(options.seed, x, y, 30) > density * 0.22) continue;
                double const px = x + step * noise(options.seed, x, y, 31);
                double const py = y + step * noise(options.seed, x, y, 32);
                int const cx = int(std::floor(px / kCell)), cy = int(std::floor(py / kCell));
                if (px < minX || px > maxX) continue;
                if (blocked(cx, cy) || blocked(cx + 1, cy) || blocked(cx - 1, cy)) continue;
                int const id = pick(theme.particles, noise(options.seed, x, y, 33));
                double const s = 0.5 + 0.6 * noise(options.seed, x, y, 34);
                add({ id, px, py, 0, s, s, false, false, Accent, -1, 1 });
            }
        }
    }
    if (options.scenery && !theme.scenery.empty()) {
        double const step = 300 - 120 * density;
        int column = 0;
        for (double x = minX + 60; x < maxX + 60 && !full(); x += step, ++column) {
            int const id = pick(theme.scenery, noise(options.seed, x, 0, 40));
            double const s = 1.4 + 1.4 * noise(options.seed, x, 0, 41);
            double const px = std::clamp(x + (noise(options.seed, x, 0, 42) - 0.5) * step * 0.4, minX, maxX);
            double const base = std::max(minY, 0.0);
            double const py = base + (column % 2 ? 0.75 : 0.4) * (top - base) + (noise(options.seed, x, 0, 43) - 0.5) * 60;
            add({ id, px, py, 0, s, s, false, false, Far, -3, 1 });
            if (noise(options.seed, x, 0, 44) < density)
                add({ pick(theme.scenery, noise(options.seed, x, 0, 45)), std::min(px + step / 2, maxX), py + (column % 2 ? -90 : 90), 0,
                      s * 0.5, s * 0.5, false, false, Far, -3, 0 });
        }
    }

    return result;
}

} // namespace deco
