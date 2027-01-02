#include "Engine.hpp"
#include "Art.hpp"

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
        if (theme.blocks == Blocks::Wild || theme.blocks == Blocks::Frost || theme.blocks == Blocks::Mono) break; // own edges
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
            if (options.blockDesign && theme.blocks == Blocks::Panels && w >= 4 && h >= 4 && noise(options.seed, ex, ey, 5) < density)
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
    if (options.blockDesign && theme.blocks == Blocks::Panels && !theme.panels.empty()) {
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

    bool const demon = theme.blocks == Blocks::Demon;
    bool const wild = theme.blocks == Blocks::Wild;
    bool const radiant = theme.blocks == Blocks::Radiant;
    bool const frost = theme.blocks == Blocks::Frost;
    bool const mono = theme.blocks == Blocks::Mono;
    bool const showpiece = demon || wild || radiant || frost || mono; // styles that draw everything themselves
    // The demon drawings carry their own lights, which the Glow switch turns off.
    auto draw = [&](Piece p) {
        if (showpiece && !options.glow && p.role == Glow) return;
        add(p);
    };
    Canvas canvas { draw, full, blocked, [&](double x, double y, int salt) {
        return noise(options.seed, x, y, salt);
    } };
    if (showpiece && options.blockDesign) {
        std::set<std::tuple<long long, long long, long long, long long>> seen;
        for (auto const& o : layout) {
            if (!o.target || o.kind != Kind::Solid || !(o.w > 0 && o.w <= 3000) || !(o.h > 0 && o.h <= 3000)) continue;
            if (!std::isfinite(o.x) || !std::isfinite(o.y) || std::abs(o.x) > 3e6 || std::abs(o.y) > 3e5) continue;
            if (!seen.insert({ std::llround(o.x), std::llround(o.y), std::llround(o.w), std::llround(o.h) }).second) continue;
            if (demon) drawDemonBlock(canvas, o, occupied, minX);
            else if (wild) drawWildBlock(canvas, o, occupied);
            else if (radiant) drawRadiantBlock(canvas, o, occupied);
            else if (frost) drawFrostBlock(canvas, o, occupied);
            else drawMonoBlock(canvas, o, occupied);
        }
    }
    if (options.blockDesign && theme.blocks != Blocks::Panels && !showpiece) {
        for (auto const& o : layout) {
            if (!o.target || o.kind != Kind::Solid) continue;
            if (std::abs(o.w - 30) > 1.5 || std::abs(o.h - 30) > 1.5) continue;
            if (!done.insert({ std::llround(o.x), std::llround(o.y) }).second) continue;
            drawBlock(canvas, theme.blocks, o.x, o.y);
        }
    }
    if (theme.spikeRings > 0) {
        std::set<std::tuple<long long, long long, int>> drawn;
        for (auto const& o : layout) {
            if (!o.target || o.spike < 1 || o.spike > (showpiece ? 6 : 4)) continue;
            if (!std::isfinite(o.drawX) || !std::isfinite(o.drawY) || !std::isfinite(o.rotation)) continue;
            if (!(o.drawScaleX > 0 && o.drawScaleX < 100 && o.drawScaleY > 0 && o.drawScaleY < 100)) continue;
            if (std::abs(o.drawX) > 3e6 || std::abs(o.drawY) > 3e5) continue;
            if (!drawn.insert({ std::llround(o.drawX * 4), std::llround(o.drawY * 4), o.spike }).second) continue;
            if (demon) drawDemonSpike(canvas, o);
            else if (wild) drawWildSpike(canvas, o);
            else if (radiant) drawRadiantSpike(canvas, o);
            else if (frost) drawFrostSpike(canvas, o);
            else if (mono) drawMonoSpike(canvas, o);
            else drawSpike(canvas, o, theme.spikeRings);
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
        if (wild) drawWildSlope(canvas, o.x + ax, o.y + ay, o.x + bx, o.y + by);
        else add({ theme.thickLines ? 1202 : 468, o.x, o.y, angle, length / 30.0, 1, false, false, Line, 5, 15 });
    }

    // ---- glow under hazards ----
    if (options.glow) {
        for (auto const& o : layout) {
            if (!o.target || o.kind != Kind::Hazard || (theme.spikeRings > 1 && o.spike)) continue;
            if (wild || frost || mono) continue;
            add({ 503, o.x, o.y, o.flipY ? o.rotation + 180 : o.rotation, 1.2, 1.3, false, false, Glow, 1, 3 });
        }
    }

    // ---- leaves and light around orbs and pads ----
    if (wild && options.blockDesign) {
        for (auto const& o : layout) {
            if (!o.target || o.kind != Kind::Interactive || !(o.w > 0 && o.w <= 45) || !(o.h > 0 && o.h <= 45)) continue;
            if (!std::isfinite(o.x) || !std::isfinite(o.y)) continue;
            drawWildOrb(canvas, o);
        }
    }

    // ---- outer corner lights ----
    if (options.glow && !wild && !frost && !mono) {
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
                if (density >= 0.5 && theme.blocks == Blocks::Panels)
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

    // ---- extra detail on the platforms: inner rim, rivets, block centres ----
    if (options.blockDesign && theme.blocks == Blocks::Panels && density >= 0.3) {
        for (auto const& r : runs) {
            double const length = (r.to - r.from + 1) * kCell;
            if (length < 30) continue;
            double const mid = r.from * kCell + length / 2;
            double const depth = 5.5;
            double x = mid, y = mid;
            if (r.dir == 0) y = (r.line + 1) * kCell - depth;
            if (r.dir == 2) y = r.line * kCell + depth;
            if (r.dir == 1) x = (r.line + 1) * kCell - depth;
            if (r.dir == 3) x = r.line * kCell + depth;
            // Object 1753 is a hairline, 30 long.
            add({ 1753, x, y, r.dir * 90.0, (length - 8) / 30.0, 1, false, false, Accent, 5, 13 });
            if (density < 0.6 || r.dir % 2) continue;
            for (double at = r.from * kCell + 15; at < r.from * kCell + length; at += 30)
                add({ 1764, at, y, 0, 0.3, 0.3, false, false, Line, 5, 16 });
        }
        std::set<std::pair<long long, long long>> centred;
        for (auto const& o : layout) {
            if (!o.target || o.kind != Kind::Solid) continue;
            if (std::abs(o.w - 30) > 1.5 || std::abs(o.h - 30) > 1.5) continue;
            if (!centred.insert({ std::llround(o.x), std::llround(o.y) }).second) continue;
            double const r = noise(options.seed, o.x, o.y, 50);
            if (r > density) continue;
            // 1755 is a thin square outline; inside it a hexagon, cross or ring.
            add({ 1755, o.x, o.y, 0, 0.66, 0.66, false, false, Accent, 5, 11 });
            double const kind = noise(options.seed, o.x, o.y, 51);
            if (kind < 0.3) add({ 396, o.x, o.y, 0, 0.55, 0.55, false, false, Line, 5, 12 });
            else if (kind < 0.5) add({ 1755, o.x, o.y, 45, 0.36, 0.36, false, false, Line, 5, 12 });
            else if (kind < 0.65) add({ 1764, o.x, o.y, 0, 0.55, 0.55, false, false, Accent, 5, 12 });
        }
    }

    // ---- floating details and background scenery ----
    double const top = std::max(maxY, 150.0) + 120;
    double const base = std::max(minY, 0.0);
    if (!theme.particles.empty() && density > 0) {
        double const step = theme.stars ? 60 : 90;
        for (double x = std::floor(minX / step) * step; x < maxX && !full(); x += step) {
            for (double y = std::max(30.0, std::floor((minY - 90) / step) * step + 30); y < top; y += step) {
                if (noise(options.seed, x, y, 30) > density * (theme.stars ? 0.6 : 0.22)) continue;
                double const px = x + step * noise(options.seed, x, y, 31);
                double const py = y + step * noise(options.seed, x, y, 32);
                int const cx = int(std::floor(px / kCell)), cy = int(std::floor(py / kCell));
                if (px < minX || px > maxX) continue;
                if (blocked(cx, cy) || blocked(cx + 1, cy) || blocked(cx - 1, cy)) continue;
                int const id = pick(theme.particles, noise(options.seed, x, y, 33));
                double const s = (theme.stars ? 0.2 : 0.5) + 0.6 * noise(options.seed, x, y, 34);
                add({ id, px, py, 0, s, s, false, false, theme.stars ? FarLight : Accent, -1, 1 });
            }
        }
    }
    // Colour changes along the level, for styles with more than one set of colours.
    std::vector<Section> sections;
    if (theme.palettes.size() > 1) {
        std::size_t n = 1;
        for (double x = minX + kSectionLength; x < maxX && n < 400; x += kSectionLength, ++n)
            sections.push_back({ x - 120, n % theme.palettes.size() });
    }
    result.sections = sections;
    if (!options.scenery) return result;

    Area const area { minX, maxX, base, top, density };
    if (showpiece) {
        if (demon) drawDemonWorld(canvas, area, options.spread);
        else if (wild) drawWildWorld(canvas, area, options.spread);
        else if (radiant) drawRadiantWorld(canvas, area, options.spread);
        else if (frost) drawFrostWorld(canvas, area, options.spread);
        else drawMonoWorld(canvas, area, options.spread);
        // Rather than leave the end of a long level bare, start over with wider gaps.
        if (result.truncated && options.spread < 4) {
            Options wider = options;
            wider.spread = options.spread * 2;
            return decorate(layout, theme, wider);
        }
        return result;
    }
    if (theme.fog > 0) drawFog(canvas, area);
    if (theme.lineArt) {
        drawLineArt(canvas, area);
        // Long grey bars running above and below long platforms.
        for (auto const& r : runs) {
            if ((r.dir != 0 && r.dir != 2) || r.to - r.from < 7) continue;
            double const length = (r.to - r.from + 1) * kCell;
            double const mid = r.from * kCell + length / 2;
            double const y = r.dir == 0 ? (r.line + 1) * kCell + 40 : r.line * kCell - 40;
            int const row = int(std::floor(y / kCell));
            bool free = y > 10;
            for (int col = r.from; col <= r.to && free; ++col) free = !blocked(col, row);
            if (!free) continue;
            add({ 495, mid, y, 0, length * 0.8 / 40.0, 0.12, false, false, Far, -1, 2 });
            add({ 1753, mid + length * 0.1, y + (r.dir == 0 ? 6 : -6), 0, length * 0.7 / 30.0, 1.5,
                  false, false, FarLight, -1, 3 });
        }
    }

    // Some themes build a landscape from the ground up in place of the floating shapes.
    bool landscape = true;
    switch (theme.structures.empty() ? Structure::Frames : theme.structures.front()) {
        case Structure::Castle: drawCastle(canvas, area); break;
        case Structure::Reef: drawReef(canvas, area); break;
        case Structure::Forest: drawForest(canvas, area); break;
        case Structure::Crystals: drawCrystals(canvas, area); break;
        case Structure::Skyline: drawSkyline(canvas, area); break;
        default: landscape = false; break;
    }
    if (density > 0) drawAmbient(canvas, area, theme.blocks != Blocks::Wood);

    // Big compound constructions far behind the gameplay.
    if (!theme.structures.empty()) {
        double const step = theme.lineArt ? 640 - 200 * density : 420 - 150 * density;
        int column = 0;
        for (double x = minX + 90; !landscape && x < maxX + 90 && !full(); x += step, ++column) {
            auto const kind = theme.structures[std::size_t(column + int(options.seed)) % theme.structures.size()];
            double const px = std::clamp(x + (noise(options.seed, x, 0, 60) - 0.5) * 80, minX, maxX);
            double const py = base + (column % 2 ? 0.72 : 0.55) * (top - base) + (noise(options.seed, x, 0, 61) - 0.5) * 50;
            double const s = 0.8 + 0.6 * noise(options.seed, x, 0, 62);
            double const tilt = (noise(options.seed, x, 0, 63) - 0.5) * 50;

            // Places a part relative to the centre; offsets scale with the structure.
            auto part = [&](int id, double dx, double dy, double rotation, double sx, double sy, Role role, int order) {
                add({ id, px + dx * s, py + dy * s, rotation, sx * s, sy * s, false, false, role, -3, order });
            };
            auto ring = [&](double radius, Role role, int order, double turn) {
                // 1831 is a quarter arc of radius 30 around its own position.
                for (int q = 0; q < 4; ++q) part(1831, 0, 0, turn + q * 90, radius / 30, radius / 30, role, order);
            };

            switch (kind) {
                case Structure::Castle:
                case Structure::Reef:
                case Structure::Forest:
                case Structure::Crystals:
                case Structure::Skyline: break; // built separately, from the ground up
                case Structure::BlackHole: {
                    part(1019, 0, 0, tilt, 0.9, 0.9, Far, 0);                  // light rays
                    part(497, 0, 0, 0, 2.3, 2.3, Far, 1);                      // halo
                    part(236, 0, 0, tilt, 3.4, 0.8, FarLight, 2);              // accretion disc
                    part(236, 0, 0, tilt, 2.7, 0.55, Far, 3);
                    for (int a = 0; a < 3; ++a) part(1058, 0, 0, tilt + a * 120, 2.4, 2.4, FarLight, 4);
                    part(236, 0, 0, 0, 1.35, 1.35, FarLight, 5);               // event horizon
                    part(497, 0, 0, 0, 1.2, 1.2, Fill, 6);                     // the hole
                    part(1753, 0, 0, tilt, 6.5, 1.5, FarLight, 7);
                    ring(84, Far, 2, tilt + 45);
                    break;
                }
                case Structure::Planet: {
                    part(497, 0, 0, 0, 1.9, 1.9, Far, 2);
                    part(497, 14, -12, 0, 1.45, 1.45, Fill, 3);                // shadow side
                    part(497, -20, 18, 0, 0.3, 0.3, FarLight, 4);              // craters
                    part(236, -6, -14, 0, 0.35, 0.35, FarLight, 4);
                    part(236, 0, 0, tilt - 12, 2.9, 0.65, FarLight, 5);        // rings
                    part(236, 0, 0, tilt - 12, 3.5, 0.9, Far, 1);
                    part(497, 72, 44, 0, 0.34, 0.34, FarLight, 5);             // moon
                    ring(70, Far, 0, tilt);
                    break;
                }
                case Structure::Machine: {
                    part(138, 0, 0, tilt, 1.9, 1.9, Far, 1);
                    part(86, 0, 0, 0, 1.3, 1.3, Far, 3);
                    part(236, 0, 0, 0, 0.6, 0.6, FarLight, 4);
                    part(396, 0, 0, 0, 0.9, 0.9, FarLight, 5);
                    ring(64, FarLight, 2, tilt);
                    for (int a = 0; a < 4; ++a) {
                        double const angle = (tilt + a * 90) * kPi / 180;
                        double const ux = std::cos(angle), uy = -std::sin(angle);
                        part(1753, ux * 85, uy * 85, tilt + a * 90, 1.9, 4, Far, 0);      // spoke
                        part(395, ux * 122, uy * 122, tilt, 0.6, 0.6, Far, 2);            // node
                        part(1764, ux * 122, uy * 122, 0, 1, 1, FarLight, 3);
                        part(87, ux * 46 - uy * 46, uy * 46 + ux * 46, 0, 0.55, 0.55, Far, 4); // small gear
                    }
                    break;
                }
                case Structure::Frames: {
                    for (int a = 0; a < 4; ++a)
                        part(1755, 0, 0, 45 + a * 14, 4.2 - a * 0.9, 4.2 - a * 0.9, a % 2 ? FarLight : Far, a);
                    part(394, 0, 0, 0, 0.55, 0.55, Far, 5);
                    for (int a = 0; a < 4; ++a) {
                        double const dx = a == 0 ? 90 : a == 2 ? -90 : 0, dy = a == 1 ? 90 : a == 3 ? -90 : 0;
                        part(1755, dx, dy, 45, 0.6, 0.6, FarLight, 2);
                        part(1764, dx, dy, 0, 0.8, 0.8, FarLight, 3);
                    }
                    break;
                }
            }
        }

        // Support towers from the ground up to floating platforms.
        int lastColumn = -1000000;
        for (auto const& r : runs) {
            if (r.dir != 2 || (r.to - r.from) < 3 || landscape) continue;
            double const under = r.line * kCell;
            double const cx = (r.from + r.to + 1) * kCell / 2;
            int const col = int(cx / 120);
            if (under < 60 || under > 900 || col == lastColumn) continue;
            lastColumn = col;
            for (double y = 0; y + 30 <= under && !full(); y += 30) {
                add({ 1753, cx - 15, y + 15, 90, 1, 3, false, false, Far, -1, 0 });
                add({ 1753, cx + 15, y + 15, 90, 1, 3, false, false, Far, -1, 0 });
                add({ 1753, cx, y + 15, 45, 1.414, 1.5, false, false, Far, -1, 0 });
                add({ 1753, cx, y + 15, -45, 1.414, 1.5, false, false, Far, -1, 0 });
                add({ 1764, cx, y + 15, 0, 0.5, 0.5, false, false, FarLight, -1, 1 });
            }
        }
    }

    // Smaller shapes between the big constructions.
    if (!theme.scenery.empty()) {
        double const step = 260 - 110 * density;
        int column = 0;
        for (double x = minX + 60; x < maxX + 60 && !full(); x += step, ++column) {
            int const id = pick(theme.scenery, noise(options.seed, x, 0, 40));
            double const s = 0.7 + 0.9 * noise(options.seed, x, 0, 41);
            double const px = std::clamp(x + (noise(options.seed, x, 0, 42) - 0.5) * step * 0.4, minX, maxX);
            double const py = base + (column % 2 ? 0.3 : 0.85) * (top - base) + (noise(options.seed, x, 0, 43) - 0.5) * 60;
            add({ id, px, py, 0, s, s, false, false, Far, -3, 8 });
        }
    }

    return result;
}

} // namespace deco
