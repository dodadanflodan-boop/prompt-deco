#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <string>
#include "engine/Engine.hpp"

namespace promptdeco::ai {

bool hasKey();
geode::utils::web::WebFuture request(std::string const& prompt);
// Applies the AI's answer on top of `fallback`.
geode::Result<deco::PromptResult> parse(
    geode::utils::web::WebResponse const& response, deco::PromptResult fallback
);

} // namespace promptdeco::ai
