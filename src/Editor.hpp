#pragma once
#include <Geode/Geode.hpp>
#include <cstdint>
#include <string>
#include "engine/Engine.hpp"

namespace promptdeco {

struct Request {
    deco::Theme theme;
    deco::Options options;
    bool levelColors = true; // also recolour background and ground
    bool beatPulse = false;
    double bpm = 120;
};

struct Outcome {
    bool ok = false;
    std::string message;
};

Outcome apply(EditorUI* ui, Request const& request);
Outcome removeAll(EditorUI* ui);
bool hasSelection(EditorUI* ui);

} // namespace promptdeco
