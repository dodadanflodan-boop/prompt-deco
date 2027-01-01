// Everything that touches the game's editor lives here.
#include "Editor.hpp"

#include <Geode/binding/ColorAction.hpp>
#include <Geode/binding/EditorUI.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/GJGameLevel.hpp>
#include <Geode/binding/GJSpriteColor.hpp>
#include <Geode/binding/GJEffectManager.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/LevelSettingsObject.hpp>
#include <Geode/binding/UndoObject.hpp>
#include <Geode/utils/string.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <unordered_set>

using namespace geode::prelude;

namespace promptdeco {
namespace {

struct Bounds {
    double minX = 1e18, maxX = -1e18, minY = 1e18, maxY = -1e18;
    bool valid() const { return maxX >= minX; }
    void add(double x, double y) {
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
        minY = std::min(minY, y);
        maxY = std::max(maxY, y);
    }
};

int settingInt(char const* key) {
    return static_cast<int>(Mod::get()->getSettingValue<int64_t>(key));
}

// Every object this mod creates carries this group, so it can be found again after saving.
int markerGroup() { return settingInt("marker-group"); }

bool isOurs(GameObject* object, int marker) {
    if (!object->m_groups) return false;
    for (int i = 0; i < object->m_groupCount && i < 10; ++i)
        if (object->m_groups->at(i) == marker) return true;
    return false;
}

std::vector<GameObject*> allObjects(LevelEditorLayer* editor) {
    std::vector<GameObject*> out;
    if (!editor->m_objects) return out;
    out.reserve(editor->m_objects->count());
    for (auto object : CCArrayExt<GameObject*>(editor->m_objects))
        if (object) out.push_back(object);
    return out;
}

std::vector<GameObject*> selection(EditorUI* ui) {
    std::vector<GameObject*> out;
    if (auto array = ui->getSelectedObjects())
        for (auto object : CCArrayExt<GameObject*>(array))
            if (object) out.push_back(object);
    return out;
}

// Positions in the editor are shifted from positions in the level data.
// Measure the shift with a throwaway object instead of assuming it.
std::optional<CCPoint> measureOffset(LevelEditorLayer* editor) {
    auto probe = editor->createObjectsFromString("1,1764,2,300,3,300;", true, true);
    if (!probe || probe->count() == 0) return std::nullopt;
    auto object = static_cast<GameObject*>(probe->objectAtIndex(0));
    CCPoint const offset = object->getPosition() - ccp(300.f, 300.f);
    editor->removeObject(object, true);
    return offset;
}

std::optional<deco::Kind> kindOf(GameObject* object) {
    if (object->m_isTrigger || object->m_isInvisibleBlock || object->m_isHide) return std::nullopt;
    switch (object->m_objectType) {
        case GameObjectType::Decoration: return std::nullopt;
        case GameObjectType::Solid:
        case GameObjectType::Breakable: return deco::Kind::Solid;
        case GameObjectType::Slope: return deco::Kind::Slope;
        case GameObjectType::Hazard:
        case GameObjectType::AnimatedHazard: return deco::Kind::Hazard;
        default: return deco::Kind::Interactive; // orbs, pads, portals, coins
    }
}

// The hazards that may be decorated, as the engine numbers them. Hazards in a group are
// left alone, because triggers can move or fade them and the drawing would stay behind.
int plainSpike(GameObject* object) {
    if (object->m_groupCount > 0 || object->getRotationX() != object->getRotationY()) return 0;
    switch (object->m_objectID) {
        case 8: case 177: case 216: return 1;
        case 39: case 178: case 217: return 2;
        case 103: case 179: case 218: return 3;
        case 392: return 4;
        case 61: case 243: case 244: case 365: case 421: case 422: case 446: case 447:
        case 1715: case 1716: case 1719: case 1720: case 1721: case 1725: case 1726:
        case 1728: case 1729: case 1730: return 5;
        case 88: case 89: case 98: case 183: case 184: case 186: case 187: case 188:
        case 397: case 398: case 399: case 678: case 679: case 680: case 740: case 741: case 742:
        case 1619: case 1620: case 1701: case 1702: case 1703: case 1705: case 1706: case 1707:
        case 1708: case 1709: case 1710: return 6;
        default: return 0;
    }
}

void removeObjects(EditorUI* ui, std::vector<GameObject*> const& objects) {
    if (objects.empty()) return;
    auto editor = ui->m_editorLayer;
    auto array = CCArray::create();
    for (auto object : objects) array->addObject(object);
    editor->addToUndoList(UndoObject::createWithArray(array, UndoCommand::DeleteMulti), false);
    for (auto object : objects) editor->removeObject(object, true);
}

// ---- colour channels -------------------------------------------------------
// The first time the mod changes a channel it remembers the old settings, per level,
// so that Remove can put them back, even after restarting the game.

constexpr int kBackgroundChannel = 1000;
constexpr int kGroundChannel = 1001;

struct Saved {
    int r = 0, g = 0, b = 0, blending = 0, copyID = 0, playerColor = 0;
    float fromOpacity = 1.f, toOpacity = 1.f;
    int appliedR = 0, appliedG = 0, appliedB = 0; // what this mod set it to
};

using Backup = std::map<int, Saved>;

std::string backupKey(LevelEditorLayer* editor) {
    std::string const name = editor->m_level ? std::string(editor->m_level->m_levelName) : std::string();
    return "colors-" + name;
}

Backup loadBackup(LevelEditorLayer* editor) {
    Backup out;
    auto const text = Mod::get()->getSavedValue<std::string>(backupKey(editor), "");
    for (auto const& entry : geode::utils::string::split(text, ";")) {
        int id = 0;
        Saved s;
        if (std::sscanf(entry.c_str(), "%d:%d,%d,%d,%d,%d,%d,%f,%f,%d,%d,%d", &id, &s.r, &s.g, &s.b,
                        &s.blending, &s.copyID, &s.playerColor, &s.fromOpacity, &s.toOpacity,
                        &s.appliedR, &s.appliedG, &s.appliedB) == 12)
            out[id] = s;
    }
    return out;
}

void storeBackup(LevelEditorLayer* editor, Backup const& backup) {
    std::string text;
    for (auto const& [id, s] : backup)
        text += fmt::format("{}:{},{},{},{},{},{},{},{},{},{},{};", id, s.r, s.g, s.b, s.blending, s.copyID,
                            s.playerColor, s.fromOpacity, s.toOpacity, s.appliedR, s.appliedG, s.appliedB);
    Mod::get()->setSavedValue<std::string>(backupKey(editor), text);
}

GJEffectManager* effects(LevelEditorLayer* editor) {
    return editor->m_levelSettings ? editor->m_levelSettings->m_effectManager : nullptr;
}

ColorAction* channel(LevelEditorLayer* editor, int id) {
    auto manager = effects(editor);
    if (!manager) return nullptr;
    if (auto action = manager->getColorAction(id)) return action;
    auto action = ColorAction::create();
    if (action) manager->setColorAction(action, id);
    return action;
}

void writeChannel(ColorAction* action, int id, ccColor3B color, bool blending, float fromOpacity,
                  float toOpacity, int copyID, int playerColor) {
    action->m_colorID = id;
    action->m_color = color;
    action->m_fromColor = color;
    action->m_toColor = color;
    action->m_blending = blending;
    action->m_fromOpacity = fromOpacity;
    action->m_toOpacity = toOpacity;
    action->m_currentOpacity = fromOpacity;
    action->m_duration = 0.f;
    action->m_copyID = copyID;
    action->m_playerColor = playerColor;
}

void setChannel(LevelEditorLayer* editor, Backup& backup, int id, deco::Color c, bool blending, float opacity) {
    auto action = channel(editor, id);
    if (!action) return;
    auto found = backup.find(id);
    // Save the original again if the player has recoloured the channel since the last run.
    auto const now = action->m_fromColor;
    if (found == backup.end() || found->second.appliedR != now.r || found->second.appliedG != now.g ||
        found->second.appliedB != now.b) {
        Saved s;
        s.r = now.r;
        s.g = now.g;
        s.b = now.b;
        s.blending = action->m_blending;
        s.copyID = action->m_copyID;
        s.playerColor = action->m_playerColor;
        s.fromOpacity = action->m_fromOpacity;
        s.toOpacity = action->m_toOpacity;
        found = backup.insert_or_assign(id, s).first;
    }
    found->second.appliedR = c.r;
    found->second.appliedG = c.g;
    found->second.appliedB = c.b;
    writeChannel(action, id, { c.r, c.g, c.b }, blending, opacity, opacity, 0, 0);
}

void restoreColors(LevelEditorLayer* editor) {
    for (auto const& [id, s] : loadBackup(editor)) {
        auto action = channel(editor, id);
        if (!action) continue;
        auto const now = action->m_fromColor;
        // Leave channels alone if they were changed by hand afterwards.
        if (now.r != s.appliedR || now.g != s.appliedG || now.b != s.appliedB) continue;
        writeChannel(action, id, { GLubyte(s.r), GLubyte(s.g), GLubyte(s.b) }, s.blending != 0,
                     s.fromOpacity, s.toOpacity, s.copyID, s.playerColor);
    }
    Mod::get()->setSavedValue<std::string>(backupKey(editor), "");
}

bool isBlending(int role) { return role == deco::Glow || role == deco::Fog; }

float opacityOf(deco::Theme const& theme, int role) {
    switch (role) {
        case deco::Far: return theme.farOpacity;
        case deco::FarLight: return 0.6f;
        case deco::Glow: return theme.glowOpacity;
        case deco::Fog: return theme.fog;
        default: return 1.f;
    }
}

void applyColors(LevelEditorLayer* editor, Request const& request, int base) {
    auto const& theme = request.theme;
    Backup backup = loadBackup(editor);
    for (int role = 0; role < deco::RoleCount; ++role) {
        setChannel(editor, backup, base + role, theme.role[role], isBlending(role), opacityOf(theme, role));
    }
    if (request.levelColors) {
        setChannel(editor, backup, kBackgroundChannel, theme.background, false, 1.f);
        setChannel(editor, backup, kGroundChannel, theme.ground, false, 1.f);
    }
    storeBackup(editor, backup);
}

// True if the player's own objects already use one of the channels the mod wants.
bool channelsTaken(std::vector<GameObject*> const& objects, int marker, int base) {
    auto ours = [base](GJSpriteColor* color) {
        return color && color->m_colorID >= base && color->m_colorID < base + deco::RoleCount;
    };
    for (auto object : objects)
        if (!isOurs(object, marker) && (ours(object->m_baseColor) || ours(object->m_detailColor)))
            return true;
    return false;
}

std::string objectString(deco::Piece const& p, CCPoint shift, int base, int marker, int layer) {
    int const channel = base + static_cast<int>(p.role);
    return fmt::format(
        "1,{},2,{:.3f},3,{:.3f},4,{},5,{},6,{:.2f},128,{:.4f},129,{:.4f},21,{},22,{},24,{},25,{},57,{},20,{},64,1,67,1,96,1,121,1;",
        p.id, p.x + shift.x, p.y + shift.y, p.flipX ? 1 : 0, p.flipY ? 1 : 0, p.rotation, p.scaleX, p.scaleY,
        channel, channel, p.zLayer, p.zOrder, marker, layer
    );
}

std::string pulseString(double x, double y, deco::Color c, int channel, int marker, int layer) {
    return fmt::format(
        "1,1006,2,{:.3f},3,{:.3f},36,1,7,{},8,{},9,{},45,0,46,0.05,47,0.3,48,0,51,{},52,0,57,{},20,{};",
        x, y, c.r, c.g, c.b, channel, marker, layer
    );
}

// A color trigger that fades one channel to a new color when the player reaches it.
std::string colorString(double x, double y, deco::Color c, int channel, bool blending, float opacity,
                        int marker, int layer) {
    return fmt::format(
        "1,899,2,{:.3f},3,{:.3f},36,1,7,{},8,{},9,{},10,0.6,17,{},23,{},35,{:.3f},57,{},20,{};",
        x, y, c.r, c.g, c.b, blending ? 1 : 0, channel, opacity, marker, layer
    );
}

std::vector<deco::SpeedChange> speedChanges(std::vector<GameObject*> const& objects, CCPoint offset) {
    std::vector<deco::SpeedChange> out;
    for (auto object : objects) {
        int speed = -1;
        switch (object->m_objectID) {
            case 200: speed = 1; break;
            case 201: speed = 0; break;
            case 202: speed = 2; break;
            case 203: speed = 3; break;
            case 1334: speed = 4; break;
        }
        if (speed >= 0) out.push_back({ object->getPositionX() - offset.x, speed });
    }
    return out;
}

} // namespace

bool hasSelection(EditorUI* ui) {
    return !selection(ui).empty();
}

Outcome apply(EditorUI* ui, Request const& request) {
    auto editor = ui ? ui->m_editorLayer : nullptr;
    if (!editor) return { false, "The editor is not ready." };

    int const marker = markerGroup();
    // 999 is the last channel a level can use for itself, so the whole block has to end there.
    int const base = std::clamp(settingInt("first-color-channel"), 1, 1000 - deco::RoleCount);
    int const layer = settingInt("editor-layer");

    std::vector<GameObject*> const selected = selection(ui);
    if (channelsTaken(allObjects(editor), marker, base))
        return { false, fmt::format("Color channels {}-{} are in use. Change First Color Channel in settings.",
                                    base, base + deco::RoleCount - 1) };
    ui->deselectAll(); // never remove or replace objects while they are selected

    auto const offsetResult = measureOffset(editor);
    if (!offsetResult) return { false, "Could not create objects in this level." };
    CCPoint const offset = *offsetResult;

    auto const objects = allObjects(editor);
    std::vector<deco::LayoutObject> layout;
    layout.reserve(objects.size());
    Bounds bounds;
    bool const onlySelected = !selected.empty();
    std::unordered_set<GameObject*> const chosen(selected.begin(), selected.end());

    for (auto object : objects) {
        if (isOurs(object, marker)) continue;
        auto const kind = kindOf(object);
        if (!kind) continue;
        CCRect const rect = object->getObjectRect();
        deco::LayoutObject item;
        item.x = rect.getMidX() - offset.x;
        item.y = rect.getMidY() - offset.y;
        item.w = rect.size.width;
        item.h = rect.size.height;
        item.rotation = object->getRotation();
        item.flipX = object->m_isFlipX;
        item.flipY = object->m_isFlipY;
        item.kind = *kind;
        item.target = !onlySelected || chosen.contains(object);
        item.spike = plainSpike(object);
        item.drawX = object->getPositionX() - offset.x;
        item.drawY = object->getPositionY() - offset.y;
        item.drawScaleX = std::abs(object->getScaleX());
        item.drawScaleY = std::abs(object->getScaleY());
        // Thorns and saws come in many sizes; pass the real one along.
        if (item.spike == 5) item.drawScaleY *= object->getContentSize().height / 30.f;
        if (item.spike == 6) {
            item.drawScaleX *= object->getContentSize().width / 30.f;
            item.drawScaleY = item.drawScaleX;
        }
        if (item.target) bounds.add(item.x, item.y);
        layout.push_back(item);
    }
    if (!bounds.valid())
        return { false, onlySelected ? "The selection has no blocks or hazards to decorate."
                                     : "Build a layout first, then decorate it." };

    auto const result = deco::decorate(layout, request.theme, request.options);
    if (result.pieces.empty()) return { false, "Nothing to decorate here." };

    // Replace whatever this mod had placed in the same area before.
    std::vector<GameObject*> old;
    for (auto object : objects) {
        if (!isOurs(object, marker)) continue;
        if (onlySelected) {
            double const x = object->getPositionX() - offset.x;
            double const y = object->getPositionY() - offset.y;
            // Our triggers sit high above the level and a little before what they colour.
            bool const trigger = object->m_objectID == 899 || object->m_objectID == 1006;
            double const margin = trigger ? 200 : 45;
            if (x < bounds.minX - margin || x > bounds.maxX + margin) continue;
            if (!trigger && (y < bounds.minY - 150 || y > std::max(bounds.maxY, 150.0) + 320)) continue;
        }
        old.push_back(object);
    }
    removeObjects(ui, old);

    // Colours first: the game reads blending when an object is created.
    applyColors(editor, request, base);

    std::string data;
    data.reserve(result.pieces.size() * 130);
    for (auto const& piece : result.pieces) data += objectString(piece, CCPointZero, base, marker, layer);

    bool const platformer = editor->m_levelSettings && editor->m_levelSettings->m_platformerMode;

    // Color changes along the level. They rely on the level scrolling one way.
    auto const& palettes = request.theme.palettes;
    if (!platformer) {
        for (auto const& section : result.sections) {
            if (section.palette >= palettes.size()) continue;
            auto const& p = palettes[section.palette];
            int row = 0;
            auto place = [&](deco::Color c, int channel, bool blending, float opacity) {
                data += colorString(section.x, 525 + 30 * row++, c, channel, blending, opacity, marker, layer);
            };
            for (int role = 0; role < deco::RoleCount; ++role)
                place(p.role[role], base + role, isBlending(role), opacityOf(request.theme, role));
            if (request.levelColors) {
                place(p.background, kBackgroundChannel, false, 1.f);
                place(p.ground, kGroundChannel, false, 1.f);
            }
        }
    }

    // Beats are placed by distance, which only works when the level scrolls by itself.
    if (request.beatPulse && !platformer) {
        auto settings = editor->m_levelSettings;
        int const startSpeed = settings ? static_cast<int>(settings->m_startSpeed) : 0;
        double const songOffset = settings ? settings->m_songOffset : 0.0;
        auto const beats = deco::beatPositions(
            speedChanges(objects, offset), startSpeed, request.bpm, songOffset, bounds.minX, bounds.maxX, 2
        );
        for (double x : beats) {
            // Pulse in the colour of the part of the level the beat is in.
            deco::Color color = request.theme.role[deco::Accent];
            for (auto const& section : result.sections)
                if (section.x <= x && section.palette < palettes.size())
                    color = palettes[section.palette].role[deco::Accent];
            data += pulseString(x, 465, color, base + deco::Glow, marker, layer);
        }
    }

    auto created = editor->createObjectsFromString(data, true, true);
    if (!created || created->count() == 0) return { false, "The game did not create any objects." };

    // Safety net: decoration must never change how the level plays.
    auto kept = CCArray::create();
    std::vector<GameObject*> rejected;
    for (auto object : CCArrayExt<GameObject*>(created)) {
        if (object->m_objectID == 1006 || object->m_objectID == 899) {
            kept->addObject(object);
        } else if (object->m_objectType == GameObjectType::Decoration) {
            object->m_isNoTouch = true;
            kept->addObject(object);
        } else {
            rejected.push_back(object);
        }
    }
    for (auto object : rejected) {
        log::warn("Removed object {}: it is not pure decoration", object->m_objectID);
        editor->removeObject(object, true);
    }

    editor->addToUndoList(UndoObject::createWithArray(kept, UndoCommand::Paste), false);
    editor->updateBlendValues();
    editor->updateLevelColors();
    ui->updateButtons();
    ui->updateObjectInfoLabel();

    std::string note = result.truncated ? " (limit reached)" : "";
    if (request.beatPulse && platformer) note += " (no beat pulse in platformer)";
    return { true, fmt::format("Added {} objects{}", kept->count(), note) };
}

Outcome removeAll(EditorUI* ui) {
    auto editor = ui ? ui->m_editorLayer : nullptr;
    if (!editor) return { false, "The editor is not ready." };
    ui->deselectAll();

    int const marker = markerGroup();
    std::vector<GameObject*> ours;
    for (auto object : allObjects(editor))
        if (isOurs(object, marker)) ours.push_back(object);
    removeObjects(ui, ours);

    restoreColors(editor);
    editor->updateBlendValues();
    editor->updateLevelColors();
    ui->updateButtons();
    ui->updateObjectInfoLabel();
    return { true, fmt::format("Removed {} decoration objects", ours.size()) };
}

} // namespace promptdeco
