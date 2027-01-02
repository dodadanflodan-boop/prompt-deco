#include "../src/engine/Engine.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <set>

using namespace deco;

static LayoutObject obj(double x, double y, Kind k = Kind::Solid, double w = 30, double h = 30) {
    LayoutObject o;
    o.x = x; o.y = y; o.w = w; o.h = h; o.kind = k;
    return o;
}

std::vector<LayoutObject> demo() {
    std::vector<LayoutObject> v;
    for (int i = 0; i < 6; ++i) v.push_back(obj(135 + i * 30, 15));
    for (int i = 0; i < 5; ++i) v.push_back(obj(405 + i * 30, 105));
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) v.push_back(obj(645 + i * 30, 15 + j * 30));
    v.push_back(obj(345, 10, Kind::Hazard, 6, 12));
    v.push_back(obj(375, 10, Kind::Hazard, 6, 12));
    for (auto& o : v) if (o.kind == Kind::Hazard) { o.spike = 1; o.drawX = o.x; o.drawY = 15; }
    v.push_back(obj(615, 15, Kind::Slope));
    auto down = obj(750, 75, Kind::Slope); down.flipX = true; v.push_back(down);
    for (int i = 0; i < 4; ++i) v.push_back(obj(795 + i * 30, 165, Kind::Solid, 30, 14));
    v.push_back(obj(510, 165, Kind::Interactive, 36, 36));
    return v;
}

int main(int argc, char** argv) {
    // optional: dump a preview as text for the renderer
    if (argc > 1) {
        auto p = interpretPrompt(argc > 2 ? argv[2] : "", "auto");
        Options o; o.seed = 7;
        for (auto const& d : decorate(demo(), p.theme, o).pieces)
            std::printf("P %d %f %f %f %f %f %d %d %d %d %d\n", d.id, d.x, d.y, d.rotation, d.scaleX, d.scaleY,
                        d.flipX, d.flipY, d.role, d.zLayer, d.zOrder);
        for (int i = 0; i < RoleCount; ++i) std::printf("C %d %d %d %d\n", i, p.theme.role[i].r, p.theme.role[i].g, p.theme.role[i].b);
        std::printf("B %d %d %d\nG %d %d %d\n", p.theme.background.r, p.theme.background.g, p.theme.background.b,
                    p.theme.ground.r, p.theme.ground.g, p.theme.ground.b);
        return 0;
    }

    // every theme produces finite, bounded output, deterministically
    for (auto const& t : themes()) {
        Options o; o.density = 1;
        auto a = decorate(demo(), t, o), b = decorate(demo(), t, o);
        assert(!a.pieces.empty() && a.pieces.size() == b.pieces.size() && !a.truncated);
        for (std::size_t i = 0; i < a.pieces.size(); ++i) {
            auto const& p = a.pieces[i];
            assert(std::isfinite(p.x) && std::isfinite(p.y) && p.scaleX > 0 && p.scaleY > 0);
            assert(p.id == b.pieces[i].id && p.x == b.pieces[i].x);
            // props never cover a spike or orb
            bool halo = t.key == "radiant" && p.id == 1831 && p.role == FarLight; // thin rings drawn behind hazards
            if (p.zLayer == 3 && p.role != Glow && !halo) assert(!(std::abs(p.x - 360) < 25 && p.y < 30));
        }
    }
    // the two art styles: keywords, four moods, every hazard kind, long levels
    assert(interpretPrompt("enchanted forest", "auto").theme.key == "wild");
    assert(interpretPrompt("a jungle level", "auto").theme.key == "wild");
    assert(interpretPrompt("radiant monument", "auto").theme.key == "radiant");
    assert(interpretPrompt("glowy neon", "auto").theme.key == "neon");
    assert(interpretPrompt("frozen crystal level", "auto").theme.key == "frost");
    assert(interpretPrompt("mechanical", "auto").theme.key == "mono");
    for (auto key : { "wild", "radiant", "frost", "mono" }) {
        auto const& t = themeByKey(key);
        bool const sectioned = std::strcmp(key, "wild") == 0;
        assert(t.key == key && (!sectioned || t.palettes.size() == 4));
        for (int kind = 1; kind <= 6; ++kind) {
            auto h = obj(45, 15, Kind::Hazard, 12, 12);
            h.spike = kind; h.drawX = 45; h.drawY = 15; h.drawScaleX = h.drawScaleY = 1;
            Options o; o.seed = kind;
            auto r = decorate({ obj(15, 15), h }, t, o);
            assert(!r.pieces.empty() && !r.truncated);
            for (auto const& p : r.pieces)
                assert(std::isfinite(p.x) && std::isfinite(p.y) && std::abs(p.x) < 2000 && p.scaleX > 0 && p.scaleY > 0 && p.role >= 0 && p.role < RoleCount);
        }
        std::vector<LayoutObject> v;
        for (int i = 0; i < 600; ++i) { v.push_back(obj(15 + i * 30, 15)); v.push_back(obj(15 + i * 30, 135)); }
        Options o; o.maxPieces = 150000;
        auto full = decorate(v, t, o);
        assert(!full.truncated && (!sectioned || full.sections.size() >= 5));
        printf("long %s level: %zu objects\n", key, full.pieces.size());
        o.maxPieces = 20000;
        auto cut = decorate(v, t, o);
        assert(cut.pieces.size() <= 20000);
        // a cut-down result still reaches the end of the level
        double far_x = 0;
        for (auto const& p : cut.pieces) far_x = std::max<double>(far_x, p.x);
        assert(far_x > 17000);
    }
    // empty and non-target input
    assert(decorate({}, themes()[0], {}).pieces.empty());
    auto n = obj(15, 15); n.target = false;
    assert(decorate({ n }, themes()[0], {}).pieces.empty());

    // one block on the ground: three outlines (no bottom edge), one backing of 30x30
    {
        Options o; o.glow = false; o.scenery = false; o.density = 0;
        auto r = decorate({ obj(15, 15) }, themeByKey("neon"), o);
        int lines = 0, fills = 0;
        for (auto const& p : r.pieces) {
            if (p.id == 468) ++lines;
            if (p.id == 495) { ++fills; assert(p.x == 15 && p.y == 15 && p.scaleX == 0.75 && p.scaleY == 0.75); }
        }
        assert(lines == 3 && fills == 1);
    }
    // thin planks keep their exact height and still get decorated
    {
        Options o; o.scenery = false; o.density = 0;
        auto r = decorate({ obj(15, 165, Kind::Solid, 30, 14) }, themeByKey("neon"), o);
        bool line = false;
        for (auto const& p : r.pieces) line |= p.id == 468 && p.y == 165 + 7 - 0.75;
        assert(line);
    }
    // neighbours that are not targets still suppress the shared edge
    {
        Options o; o.glow = false; o.scenery = false; o.density = 0;
        auto other = obj(45, 15); other.target = false;
        auto r = decorate({ obj(15, 15), other }, themeByKey("neon"), o);
        int lines = 0;
        for (auto const& p : r.pieces) lines += p.id == 468;
        assert(lines == 2);
    }
    // slope diagonal for every rotation and flip is 45 degrees
    for (int rot = 0; rot < 360; rot += 90)
        for (int f = 0; f < 4; ++f) {
            auto s = obj(15, 15, Kind::Slope); s.rotation = rot; s.flipX = f & 1; s.flipY = f & 2;
            Options o; o.glow = false; o.scenery = false; o.density = 0;
            auto r = decorate({ s }, themeByKey("neon"), o);
            assert(r.pieces.size() == 1);
            double a = std::fmod(std::abs(r.pieces[0].rotation), 90.0);
            assert(std::abs(a - 45) < 1e-6);
            // '/' is -45 (mod 180), '\' is +45
            bool slash = std::abs(std::fmod(r.pieces[0].rotation + 360, 180.0) - 135) < 1e-6;
            bool expected = (((rot / 90) % 2) == 0) != (bool(f & 1) != bool(f & 2));
            assert(slash == expected);
        }
    // cap
    { Options o; o.maxPieces = 10; auto r = decorate(demo(), themes()[0], o); assert(r.pieces.size() == 10 && r.truncated); }
    // hostile input does not blow up
    {
        std::mt19937 rng(1);
        std::uniform_real_distribution<double> d(-2000, 2000), s(0.1, 200);
        for (int k = 0; k < 100; ++k) {
            std::vector<LayoutObject> v;
            for (int i = 0; i < 60; ++i) {
                auto o = obj(d(rng), d(rng), Kind(rng() % 4), s(rng), s(rng));
                o.rotation = d(rng); o.flipX = rng() & 1; o.target = rng() & 1;
                v.push_back(o);
            }
            v.push_back(obj(NAN, 0)); v.push_back(obj(1e300, 1e300)); v.push_back(obj(0, 0, Kind::Solid, 1e9, 1e9));
            Options o; o.seed = k;
            decorate(v, themes()[k % themes().size()], o);
        }
    }
    // a long level stays fast and within the cap
    {
        std::vector<LayoutObject> v;
        for (int i = 0; i < 20000; ++i) v.push_back(obj(15 + i * 30, 15 + 30 * ((i / 7) % 4)));
        auto r = decorate(v, themes()[0], {});
        assert(r.pieces.size() <= 15000);
        for (auto const& t : themes()) assert(decorate(v, t, {}).pieces.size() <= 15000);
    }
    // only themes that restyle spikes draw over them, centred on the real one
    {
        auto s = obj(15, 10, Kind::Hazard, 6, 12);
        s.spike = 1; s.drawX = 15; s.drawY = 15;
        Options o; o.glow = false; o.scenery = false; o.density = 0;
        auto ringed = decorate({ s }, themeByKey("cosmos"), o);
        assert(ringed.pieces.size() == 4);
        for (auto const& p : ringed.pieces) assert(p.id == 1889 && p.x == 15 && p.y <= 15 && p.zLayer == 7 && p.scaleX <= 1);
        assert(ringed.pieces[0].y == 15 && ringed.pieces[0].scaleX == 1);
        assert(decorate({ s }, themeByKey("nature"), o).pieces.empty());
        s.spike = 0;
        assert(decorate({ s }, themeByKey("cosmos"), o).pieces.empty());
        // upside down: the inner triangles move the other way; turned: sideways
        s.spike = 1; s.flipY = true;
        assert(decorate({ s }, themeByKey("cosmos"), o).pieces[1].y > 15);
        s.flipY = false; s.rotation = 90;
        auto turned = decorate({ s }, themeByKey("cosmos"), o).pieces[1];
        assert(turned.x < 15 && std::abs(turned.y - 15) < 1e-9);
    }
    assert(interpretPrompt("underwater shipwreck", "auto").theme.key == "ocean");
    assert(interpretPrompt("medieval castle", "auto").theme.key == "castle");
    assert(interpretPrompt("like kocmoc unleashed", "auto").theme.key == "cosmos");
    // every landscape theme really builds its landscape
    for (auto const& [name, structure] : { std::pair{ "castle", Structure::Castle }, std::pair{ "ocean", Structure::Reef },
             std::pair{ "nature", Structure::Forest }, std::pair{ "ice", Structure::Crystals },
             std::pair{ "city", Structure::Skyline } })
        assert(themeByKey(name).structures.front() == structure);
    // the extreme demon style
    {
        assert(interpretPrompt("super cool extreme demon", "auto").theme.key == "demon");
        assert(interpretPrompt("extreme demon underwater", "auto").theme.key == "ocean");
        auto const demon = themeByKey("demon");
        assert(demon.palettes.size() == 5);
        assert(interpretPrompt("red demon", "auto").theme.palettes.empty());
        // every hazard kind gets its own design, centred on the real object
        for (int kind = 1; kind <= 6; ++kind) {
            auto s = obj(15, 10, Kind::Hazard, 6, 12);
            s.spike = kind; s.drawX = 15; s.drawY = 15;
            Options o; o.glow = true; o.scenery = false; o.density = 0;
            auto r = decorate({ s }, demon, o);
            assert(r.pieces.size() >= 5);
            for (auto const& p : r.pieces)
                assert(std::isfinite(p.x) && std::isfinite(p.y) && std::abs(p.x - 15) < 25 && std::abs(p.y - 15) < 25);
            // saws are only decorated from behind, so the blade stays visible
            if (kind == 6) for (auto const& p : r.pieces) assert(p.zLayer == 3);
        }
        // long levels change colour, and keep scenery to the very end
        std::vector<LayoutObject> longLevel;
        for (int i = 0; i < 1200; ++i) longLevel.push_back(obj(15 + i * 30, 15));
        Options o; o.maxPieces = 30000;
        auto r = decorate(longLevel, demon, o);
        assert(!r.truncated);
        assert(r.sections.size() >= 10 && r.sections[0].palette == 1 && r.sections[0].x > 2000);
        for (auto const& sec : r.sections) assert(sec.palette < 5);
        double lastScenery = 0;
        for (auto const& p : r.pieces) if (p.zLayer == -3) lastScenery = std::max(lastScenery, p.x);
        assert(lastScenery > 1200 * 30 - 600);
        o.maxPieces = 12000;
        auto tight = decorate(longLevel, demon, o);
        assert(tight.pieces.size() <= 12000);
        std::printf("long demon level: %zu objects; with a 12000 limit: %zu%s\n", r.pieces.size(),
                    tight.pieces.size(), tight.truncated ? " (truncated)" : "");
    }
    // beats: 120 bpm at normal speed is one beat every 155.79 units
    {
        auto b = beatPositions({}, 0, 120, 0, 0, 1000, 1);
        assert(b.size() == 7 && std::abs(b[1] - 155.79) < 1e-6);
        auto c = beatPositions({ { 155.79, 4 } }, 0, 120, 0, 0, 1000, 1);
        assert(std::abs(c[2] - (155.79 + 288)) < 1e-6);
        auto d = beatPositions({}, 0, 120, 0.25, 0, 1000, 1);
        assert(std::abs(d[0] - 77.895) < 1e-6);
        assert(beatPositions({}, 0, 0, 0, 0, 1000, 1).empty());
        assert(beatPositions({}, 0, 120, 0, 0, 1e9, 1).size() == 2000);
    }
    // prompts
    assert(interpretPrompt("purple lava cave", "auto").theme.key == "hell");
    assert(interpretPrompt("bored", "auto").theme.role[Glow].r == themeByKey("neon").role[Glow].r);
    assert(interpretPrompt("icy blue, no glow", "auto").glow == 0);
    assert(interpretPrompt("icy", "hell").theme.key == "hell");
    assert(interpretPrompt("#00ff00 forest", "auto").theme.role[Glow].g == 255);
    Color c; assert(!parseHexColor("zzzzzz", c) && !parseHexColor("#123", c) && parseHexColor("#A0b1C2", c) && c.g == 0xb1);
    std::puts("ALL TESTS PASSED");
}
