#include "Engine.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace deco {
namespace {

Color hex(unsigned v) {
    return { std::uint8_t(v >> 16), std::uint8_t(v >> 8), std::uint8_t(v) };
}

Theme make(
    char const* key, char const* name, unsigned fill, unsigned panel, unsigned line, unsigned glow,
    unsigned accent, unsigned farColor, unsigned bg, unsigned ground, std::vector<int> panels,
    std::vector<int> surface, std::vector<int> hanging, std::vector<int> scenery,
    std::vector<int> particles, bool thick = false
) {
    Theme t;
    t.key = key;
    t.name = name;
    t.role[Fill] = hex(fill);
    t.role[Panel] = hex(panel);
    t.role[Line] = hex(line);
    t.role[Glow] = hex(glow);
    t.role[Accent] = hex(accent);
    t.role[Far] = hex(farColor);
    t.background = hex(bg);
    t.ground = hex(ground);
    t.panels = std::move(panels);
    t.surface = std::move(surface);
    t.hanging = std::move(hanging);
    t.scenery = std::move(scenery);
    t.particles = std::move(particles);
    t.thickLines = thick;
    return t;
}

// Object ids used below (all decoration objects without a hitbox):
// 233/279/280/281/282 block designs, 395/396 hexagons, 236 ring, 496 frame,
// 406/414/906 grass, 907/909 bushes, 3086/3088 crystals, 940/941 spikes of grass,
// 450-452 pillars, 41/106/110 chains, 48/129/130 clouds,
// 86/87/97 cogwheels, 181/182 cart wheels, 997/998 ring segments,
// 1764 dot, 1765 cross, 1596 skull, 939 flower.

int lower(int c) { return std::tolower(c); }

std::string lowered(std::string s) {
    for (auto& c : s) c = char(lower(static_cast<unsigned char>(c)));
    return s;
}

// Splits into words so "red" does not match inside "bored".
std::vector<std::string> words(std::string const& s) {
    std::vector<std::string> out;
    std::string current;
    for (unsigned char c : s) {
        if (std::isalnum(c) || c == '#') current += char(lower(c));
        else if (!current.empty()) {
            out.push_back(current);
            current.clear();
        }
    }
    if (!current.empty()) out.push_back(current);
    return out;
}

Color scale(Color c, double f) {
    auto s = [f](std::uint8_t v) { return std::uint8_t(std::clamp(std::lround(v * f), 0L, 255L)); };
    return { s(c.r), s(c.g), s(c.b) };
}

Color mix(Color a, Color b, double f) {
    auto m = [f](std::uint8_t x, std::uint8_t y) {
        return std::uint8_t(std::clamp(std::lround(x + (y - x) * f), 0L, 255L));
    };
    return { m(a.r, b.r), m(a.g, b.g), m(a.b, b.b) };
}

} // namespace

// Fills the extra art shades from the basic colours, for themes that do not list their own.
static void deriveShades(Color* role) {
    role[Deep1] = role[Far];
    role[Deep2] = mix(role[Far], role[Fill], 0.4);
    role[Deep3] = mix(role[Far], role[Fill], 0.7);
    role[Rock] = role[Panel];
    role[RockLight] = mix(role[Panel], role[Line], 0.25);
    role[Leaf] = role[Accent];
    role[LeafLight] = mix(role[Accent], role[Line], 0.4);
}

std::vector<Theme> const& themes() {
    static std::vector<Theme> list = {
        make("neon", "Neon", 0x0A0A18, 0x2A2A70, 0x00F0FF, 0x0090FF, 0xFF2BD6, 0x7052FF,
             0x140A32, 0x0C0624, { 280, 282, 279 }, {}, {}, { 395, 396, 236 }, { 1764 }),
        make("tech", "Cyber / Tech", 0x08120F, 0x12302A, 0x2BFFB0, 0x00C46A, 0xC8FF3D, 0x2F9C7A,
             0x06201A, 0x04140F, { 280, 233, 281 }, { 450, 451, 452 }, { 41, 110 },
             { 395, 396, 997 }, { 1765, 1764 }),
        make("nature", "Nature (simple)", 0x2A1B0E, 0x4A3018, 0x8CE04A, 0x4FB83A, 0xFFE36B, 0x2F6E45,
             0x4FA8D8, 0x1E5A32, { 233, 282 }, { 406, 414, 906, 907, 909, 939 }, { 106, 41 },
             { 48, 129, 130 }, { 1764 }, true),
        make("industrial", "Industrial / Gears", 0x1A1512, 0x54423A, 0xFFA733, 0xD96A00, 0xC9C9C9,
             0x9A7658, 0x2A1C12, 0x1A100A, { 233, 281, 280 }, { 450, 452 }, { 41, 106, 110 },
             { 86, 87, 181 }, { 1765 }, true),
        make("hell", "Hell / Lava", 0x120303, 0x3A0A06, 0xFF4A1C, 0xFF1E00, 0xFFC12B, 0x6E150C,
             0x250402, 0x120101, { 282, 233 }, { 940, 941, 906 }, { 106, 41 }, { 86, 997, 998 },
             { 1764, 1596 }, true),
        make("ice", "Ice / Crystal", 0x0C2A44, 0x1C5478, 0xD8FAFF, 0x6FD8FF, 0x9EF0FF, 0x4F90C0,
             0x1A5A8C, 0x0E3656, { 282, 281 }, { 3086, 3088 }, { 3086, 3088 }, { 395, 396, 129 },
             { 1764, 1765 }),
        make("space", "Space / Night", 0x07061A, 0x17124A, 0xB58CFF, 0x6A3DFF, 0xFFF2A8, 0x6A4CD0,
             0x08041C, 0x05020F, { 279, 282 }, { 3086 }, {}, { 236, 997, 998, 395 },
             { 1764, 1765, 1764 }),
        make("candy", "Candy / Pastel", 0x8A3F8F, 0xC76BB0, 0xFFFFFF, 0xFF8AD8, 0x8AF5E8, 0xFFB6E6,
             0xF29AD0, 0xB45AA8, { 279, 280 }, { 939, 907, 909 }, { 41 }, { 48, 129, 236 },
             { 1764 }, true),
        make("gothic", "Dark / Gothic", 0x050507, 0x15141C, 0x9A96B0, 0x4B3A78, 0xB0203A, 0x2A2836,
             0x0C0B12, 0x060609, { 233, 281 }, { 940, 941, 1596 }, { 106, 41, 110 },
             { 396, 182, 87 }, { 1765 }),
        make("city", "City / Synthwave", 0x14082A, 0x2E1258, 0xFF4FA3, 0xFF2E88, 0x35E0FF, 0x9A48E0,
             0x2A0E4E, 0x160630, { 280, 279 }, { 450, 451, 452 }, {}, { 395, 236 }, { 1764 }),
        make("minimal", "Clean / Minimal", 0x101018, 0x20202E, 0xFFFFFF, 0x8090C0, 0xD0D0E0,
             0x404058, 0x202440, 0x14162A, { 279 }, {}, {}, { 396 }, {}),
        make("cosmos", "Cosmos (black & white)", 0x030304, 0x1E1E24, 0xF2F2F6, 0x9A9AA8, 0xB8B8C4,
             0x5C5C68, 0x0B0B0F, 0x050507, { 282, 281, 280 }, {}, {}, { 396 }, { 1764, 1764, 1765 }),
        make("ocean", "Underwater", 0x3B2416, 0x7A4A28, 0xD9F6FF, 0x4FD8E8, 0xE0557E, 0x176A70,
             0x1F8FA0, 0x2E2015, {}, {}, {}, {}, { 1764 }),
        make("castle", "Castle / Medieval", 0x3A3748, 0x5C586E, 0xC9C5DC, 0x6E66A0, 0xC23A35, 0x4A465C,
             0x14101F, 0x0A0810, {}, {}, {}, {}, { 1764 }, true),
        make("demon", "Extreme Demon", 0x070304, 0x2A0D12, 0xFF3B4E, 0xC4001F, 0xE11D35, 0x300A10,
             0x16040A, 0x0C0205, {}, {}, {}, {}, {}),
        make("wild", "Art Nature", 0x2A0E2E, 0x431743, 0xFFE9F2, 0xFF4FC8, 0xFF3FB4, 0xE8694A,
             0xFF8A3D, 0x1C0820, {}, {}, {}, {}, {}),
        make("radiant", "Glowing Art", 0x030303, 0x2A2A2E, 0xFFFFFF, 0xBFC4D6, 0xC9C9D2, 0x1A1A1F,
             0x010102, 0x000000, {}, {}, {}, {}, {}),
        make("frost", "Ice Art", 0x030B30, 0x0A2E8C, 0xF2FCFF, 0x1E7BFF, 0x3FD0FF, 0x061446,
             0x010418, 0x020824, {}, {}, {}, {}, {}),
        make("mono", "Black and White", 0x08080A, 0x2C2E36, 0xFFFFFF, 0xFFFFFF, 0xB4B8C4, 0x6A6E7A,
             0xD6D9E2, 0xEEF0F5, {}, {}, {}, {}, {}),
    };
    // Which constructions each theme builds, and how bright its far details are.
    static bool const ready = [] {
        using S = Structure;
        for (auto& t : list) {
            t.role[FarLight] = mix(t.role[Far], t.role[Line], 0.45);
            t.role[Fog] = mix(t.role[Far], t.role[Line], 0.3);
            t.role[Extra] = mix(t.role[Accent], t.role[Line], 0.5);
            deriveShades(t.role);
            if (t.key == "cosmos") {
                t.role[Panel] = hex(0x5A5A64);
                t.blocks = Blocks::Tiles;
                t.spikeRings = 2;
                t.fog = 0.2f;
                t.glowOpacity = 0.3f;
                t.lineArt = true;
                t.farOpacity = 0.6f;
            }
            if (t.key == "neon" || t.key == "tech" || t.key == "space" || t.key == "minimal" || t.key == "city" ||
                t.key == "gothic" || t.key == "hell")
                t.spikeRings = 1;
            if (t.key == "space" || t.key == "gothic" || t.key == "hell") t.fog = 0.12f;
            if (t.key == "neon" || t.key == "tech" || t.key == "space" || t.key == "gothic") t.lineArt = true;
            if (t.key == "nature") t.structures = { Structure::Forest };
            if (t.key == "nature") t.role[Extra] = hex(0xFF7A9C);
            if (t.key == "city") t.role[Extra] = hex(0xFFD36B);
            if (t.key == "cosmos") t.role[Extra] = hex(0xE8E8EE);
            if (t.key == "ocean") t.role[Extra] = hex(0xFFB03A);
            if (t.key == "castle") t.role[Extra] = hex(0xE8B83C);
            if (t.key == "ocean") {
                t.role[FarLight] = hex(0x8A55B0);
                t.role[Fog] = hex(0x9FEFFF);
                t.blocks = Blocks::Wood;
                t.structures = { Structure::Reef };
                t.fog = 0.12f;
                t.farOpacity = 0.85f;
                t.glowOpacity = 0.3f;
            }
            if (t.key == "castle") {
                t.role[FarLight] = hex(0x77728E);
                t.blocks = Blocks::Bricks;
                t.structures = { Structure::Castle };
                t.stars = 1;
                t.farOpacity = 1.f;
                t.glowOpacity = 0.4f;
            }
            if (t.key == "cosmos") { t.structures = { S::BlackHole, S::Planet, S::BlackHole, S::Machine }; t.stars = 1; }
            else if (t.key == "space") { t.structures = { S::Planet, S::BlackHole, S::Frames }; t.stars = 1; }
            else if (t.key == "industrial" || t.key == "hell" || t.key == "gothic") t.structures = { S::Machine, S::Frames };
            else if (t.key == "neon" || t.key == "tech" || t.key == "city" || t.key == "ice") t.structures = { S::Frames, S::Machine };
            if (t.key == "demon") {
                // fill, panel, line, glow, accent, far, far light, fog, extra, background, ground
                static unsigned const sets[5][11] = {
                    { 0x070304, 0x2A0D12, 0xFF3B4E, 0xC4001F, 0xE11D35, 0x300A10, 0x8C2230, 0x8A1020, 0xFFB0A0, 0x16040A, 0x0C0205 },
                    { 0x05030A, 0x1A1030, 0xC9A2FF, 0x6A1FE0, 0x8E46F0, 0x1E0E38, 0x57299A, 0x40208A, 0x7DF9FF, 0x0C0618, 0x06030E },
                    { 0x090402, 0x2E1405, 0xFFB347, 0xE84E00, 0xFF7A18, 0x331204, 0x9A3C0A, 0x8A3400, 0xFFE08A, 0x180803, 0x0E0502 },
                    { 0x02060A, 0x0A1E2C, 0xA8F0FF, 0x0086B8, 0x29C7E8, 0x092232, 0x1F668A, 0x105070, 0xFFFFFF, 0x041018, 0x02090F },
                    { 0x050505, 0x1C1C1F, 0xEDEDED, 0x76767E, 0xB9B9C0, 0x1C1C20, 0x505059, 0x55555E, 0xFF2E3E, 0x0E0E10, 0x070708 },
                };
                t.palettes.clear();
                for (auto const& set : sets) {
                    Palette p;
                    for (int i = 0; i < Deep1; ++i) p.role[i] = hex(set[i]);
                    deriveShades(p.role);
                    p.background = hex(set[9]);
                    p.ground = hex(set[10]);
                    t.palettes.push_back(p);
                }
                std::copy(std::begin(t.palettes[0].role), std::end(t.palettes[0].role), std::begin(t.role));
                t.blocks = Blocks::Demon;
                t.spikeRings = 3;
                t.fog = 0.13f;
                t.farOpacity = 1.f;
                t.glowOpacity = 0.5f;
            }
            if (t.key == "wild") {
                // fill, panel, line, glow, accent, far, far light, fog, extra,
                // deep 1-3, rock, rock light, leaf, leaf light, sky, ground
                static unsigned const moods[4][RoleCount + 2] = {
                    // sunset grove
                    { 0x2A0E2E, 0x431743, 0xFFE9F2, 0xFF4FC8, 0xFF3FB4, 0xE8694A, 0xFFB36B, 0xFFB070, 0x6FF2FF,
                      0xD9503F, 0x8E2A55, 0x521A45, 0x5E2350, 0x9C3F5E, 0xB8384E, 0xFF9A4A, 0xFF8A3D, 0x1C0820 },
                    // golden jungle
                    { 0x2C2006, 0x4A360A, 0xFFFCE0, 0xFFE35A, 0xF06BC0, 0xDDA915, 0xFFE36A, 0xFFE680, 0x8CF4FF,
                      0xC08A10, 0x87590A, 0x533705, 0x674B0C, 0xA07C18, 0x86A818, 0xD8F03C, 0xF2C21A, 0x1E1604 },
                    // misty forest
                    { 0x1C2F28, 0x2C4638, 0xF6FFE8, 0xC8FF6A, 0xE96BD8, 0xA9D0AC, 0xE4F8C8, 0xEAFFE0, 0x5CE8FF,
                      0x8DB79A, 0x55806C, 0x2F5448, 0x40603F, 0x709052, 0x3F9A3A, 0x9BE04A, 0xC8E6B4, 0x14241E },
                    // amber cavern
                    { 0x140905, 0x2A140C, 0xFFF0D0, 0xFF9A2A, 0xFF6A1F, 0x6E3A22, 0xA8602E, 0xC8643A, 0x49D8FF,
                      0x472416, 0x33190F, 0x24100B, 0x4A261A, 0x80482A, 0xA8641F, 0xFFC04A, 0x5A2E1E, 0x0C0503 },
                };
                t.palettes.clear();
                for (auto const& mood : moods) {
                    Palette p;
                    for (int i = 0; i < RoleCount; ++i) p.role[i] = hex(mood[i]);
                    p.background = hex(mood[RoleCount]);
                    p.ground = hex(mood[RoleCount + 1]);
                    t.palettes.push_back(p);
                }
                std::copy(std::begin(t.palettes[0].role), std::end(t.palettes[0].role), std::begin(t.role));
                t.background = t.palettes[0].background;
                t.ground = t.palettes[0].ground;
                t.blocks = Blocks::Wild;
                t.spikeRings = 3;
                t.fog = 0.15f;
                t.farOpacity = 1.f;
                t.glowOpacity = 0.45f;
            }
            if (t.key == "radiant") {
                static unsigned const white[RoleCount] = {
                    0x030303, 0x2A2A2E, 0xFFFFFF, 0xBFC4D6, 0xC9C9D2, 0x1A1A1F, 0x5A5A66, 0x9AA0B8,
                    0xE8EEFF, 0x0E0E12, 0x17171C, 0x222228, 0x33333A, 0x77777F, 0x9A9AA4, 0xD0D0D8,
                };
                for (int i = 0; i < RoleCount; ++i) t.role[i] = hex(white[i]);
                t.blocks = Blocks::Radiant;
                t.spikeRings = 3;
                t.fog = 0.13f;
                t.farOpacity = 1.f;
                t.glowOpacity = 0.55f;
            }
            if (t.key == "frost" || t.key == "mono") {
                // fill, panel, line, glow, accent, far, far light, fog, extra,
                // deep 1-3, rock, rock light, leaf, leaf light
                static unsigned const ice[RoleCount] = {
                    0x030B30, 0x0A2E8C, 0xF2FCFF, 0x1E7BFF, 0x3FD0FF, 0x061446, 0x2A6CE0, 0x1A4BC0,
                    0xB8F2FF, 0x04103A, 0x061650, 0x020620, 0x0B45C8, 0x2592FF, 0x7A4DFF, 0x9FE4FF,
                };
                static unsigned const steel[RoleCount] = {
                    0x08080A, 0x3A3C46, 0xFFFFFF, 0xFFFFFF, 0xB4B8C4, 0x6A6E7A, 0xA8ACB8, 0xFFFFFF,
                    0xE6E9F0, 0x8A8E9A, 0x474A55, 0x15161B, 0x121317, 0x3A3C44, 0x5AA0FF, 0xFFA858,
                };
                bool const isIce = t.key == "frost";
                for (int i = 0; i < RoleCount; ++i) t.role[i] = hex(isIce ? ice[i] : steel[i]);
                t.blocks = isIce ? Blocks::Frost : Blocks::Mono;
                t.spikeRings = 3;
                t.fog = isIce ? 0.22f : 0.35f;
                t.farOpacity = 1.f;
                t.glowOpacity = isIce ? 0.5f : 0.6f;
            }
            // Set after the floating shapes above, which these replace.
            if (t.key == "ice") t.structures = { Structure::Crystals };
            if (t.key == "city") t.structures = { Structure::Skyline };
        }
        return true;
    }();
    (void)ready;
    return list;
}

Theme const& themeByKey(std::string const& key) {
    for (auto const& t : themes())
        if (t.key == key) return t;
    return themes().front();
}

bool parseHexColor(std::string const& text, Color& out) {
    std::string s = text;
    if (!s.empty() && s[0] == '#') s.erase(0, 1);
    if (s.size() != 6) return false;
    for (unsigned char c : s)
        if (!std::isxdigit(c)) return false;
    out = hex(unsigned(std::stoul(s, nullptr, 16)));
    return true;
}

Theme recolor(Theme t, Color primary, Color const* secondary) {
    t.palettes.clear(); // the player asked for particular colours
    Color const white { 255, 255, 255 };
    Color const black { 0, 0, 0 };
    Color const second = secondary ? *secondary : mix(primary, white, 0.45);
    t.role[Line] = mix(primary, white, 0.2);
    t.role[Glow] = primary;
    t.role[Fill] = scale(primary, 0.08);
    t.role[Panel] = scale(primary, 0.36);
    t.role[Accent] = second;
    t.role[Far] = mix(scale(second, 0.45), primary, 0.2);
    t.role[FarLight] = mix(t.role[Far], t.role[Line], 0.45);
    t.role[Fog] = mix(t.role[Far], t.role[Line], 0.3);
    t.role[Extra] = mix(second, white, 0.4);
    deriveShades(t.role);
    t.background = mix(black, primary, 0.22);
    t.ground = mix(black, primary, 0.13);
    return t;
}

PromptResult interpretPrompt(std::string const& prompt, std::string const& forcedKey) {
    struct Keyword { char const* word; char const* theme; };
    static Keyword const keywords[] = {
        { "kocmoc", "cosmos" }, { "mono", "mono" }, { "mechanical", "mono" }, { "machine", "mono" },
        { "frost", "frost" }, { "iceart", "frost" }, { "kochmoc", "cosmos" }, { "kockmoch", "cosmos" }, { "cosmos", "cosmos" },
        { "mysterious", "cosmos" }, { "blackhole", "cosmos" }, { "monochrome", "cosmos" },
        { "neon", "neon" }, { "glowy", "neon" }, { "tron", "neon" }, { "electric", "neon" },
        { "tech", "tech" }, { "cyber", "tech" }, { "cyberpunk", "tech" }, { "matrix", "tech" },
        { "digital", "tech" }, { "computer", "tech" },
        { "nature", "wild" }, { "forest", "wild" }, { "jungle", "wild" }, { "grass", "wild" },
        { "garden", "wild" },
        { "industrial", "industrial" }, { "factory", "industrial" }, { "gear", "industrial" },
        { "gears", "industrial" }, { "steampunk", "industrial" }, { "metal", "industrial" },
        { "hell", "hell" }, { "lava", "hell" }, { "fire", "hell" }, 
        { "volcano", "hell" }, { "inferno", "hell" },
        { "ice", "frost" }, { "icy", "frost" }, { "snow", "ice" }, { "winter", "ice" },
        { "frozen", "frost" }, { "crystal", "frost" }, { "christmas", "ice" },
        { "space", "space" }, { "galaxy", "space" }, { "night", "space" }, { "stars", "space" },
        { "cosmic", "space" },
        { "candy", "candy" }, { "pastel", "candy" }, { "cute", "candy" }, { "sweet", "candy" },
        { "gothic", "gothic" }, { "goth", "gothic" }, { "horror", "gothic" }, { "creepy", "gothic" },
        { "cave", "wild" },
        { "castle", "castle" }, { "medieval", "castle" }, { "knight", "castle" }, { "kingdom", "castle" },
        { "fortress", "castle" },
        { "underwater", "ocean" }, { "ocean", "ocean" }, { "sea", "ocean" }, { "water", "ocean" },
        { "coral", "ocean" }, { "reef", "ocean" }, { "shipwreck", "ocean" }, { "bubble", "ocean" },
        { "aquatic", "ocean" }, { "unleashed", "cosmos" },
        { "grove", "wild" }, { "enchanted", "wild" }, { "magical", "wild" },
        { "radiant", "radiant" }, { "monument", "radiant" }, { "celestial", "radiant" }, { "divine", "radiant" },
        { "glowing", "radiant" },
        { "city", "city" }, { "synthwave", "city" }, { "retrowave", "city" }, { "vaporwave", "city" },
        { "sunset", "city" },
        { "minimal", "minimal" }, { "clean", "minimal" }, { "simple", "minimal" },
    };
    struct Named { char const* word; unsigned value; };
    static Named const colors[] = {
        { "red", 0xFF2A2A }, { "orange", 0xFF8A1F }, { "yellow", 0xFFE02B }, { "gold", 0xFFC93C },
        { "lime", 0x9CFF2E }, { "green", 0x2EE66B }, { "teal", 0x1FD6B8 }, { "cyan", 0x22E5FF },
        { "aqua", 0x22E5FF }, { "blue", 0x2F6BFF }, { "purple", 0x9B3DFF }, { "violet", 0x8A4DFF },
        { "magenta", 0xFF2BD6 }, { "pink", 0xFF66B8 }, { "white", 0xE8ECFF }, { "gray", 0x9AA0B0 },
        { "grey", 0x9AA0B0 },
    };

    PromptResult result;
    auto const list = words(lowered(prompt));

    std::string key = forcedKey;
    if (key.empty() || key == "auto") {
        key.clear();
        for (auto const& w : list) {
            for (auto const& k : keywords)
                if (w == k.word) { key = k.theme; break; }
            if (!key.empty()) break;
        }
        // "extreme demon underwater" is still underwater; the demon words decide only on their own.
        for (auto const& w : list)
            if (key.empty() && (w == "demon" || w == "extreme")) key = "demon";
        if (key.empty()) key = "neon";
    }
    result.theme = themeByKey(key);
    bool const monochrome = key == "cosmos";

    std::vector<Color> picked;
    std::string previous;
    for (auto const& w : list) {
        Color c;
        if (w.size() == 7 && w[0] == '#' && parseHexColor(w, c)) picked.push_back(c);
        for (auto const& n : colors) {
            bool const greyWord = w == "grey" || w == "gray" || w == "white";
            if (w == n.word && !(monochrome && greyWord)) picked.push_back(hex(n.value));
        }

        bool const negated = previous == "no" || previous == "without";
        if (w == "glow") result.glow = negated ? 0 : 1;
        if (w == "background" && negated) result.scenery = 0;
        if (w == "detailed" || w == "busy" || w == "heavy" || w == "insane") result.densityDelta = 0.3;
        if (w == "light" || w == "subtle" || w == "sparse" || w == "minimal") result.densityDelta = -0.25;
        previous = w;
    }
    if (!picked.empty())
        result.theme = recolor(result.theme, picked[0], picked.size() > 1 ? &picked[1] : nullptr);
    return result;
}

} // namespace deco
