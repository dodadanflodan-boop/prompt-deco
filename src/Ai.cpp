// Optional: asks Google Gemini to turn the prompt into a style (theme + colours).
// Only the text of the prompt is sent, never the level.
#include "Ai.hpp"

#include <asp/time/Duration.hpp>

using namespace geode::prelude;

namespace promptdeco::ai {

bool hasKey() {
    return !Mod::get()->getSettingValue<std::string>("gemini-api-key").empty();
}

web::WebFuture request(std::string const& prompt) {
    std::string themeList;
    for (auto const& theme : deco::themes()) themeList += theme.key + " ";

    std::string const instructions = fmt::format(
        "You choose the art style for a Geometry Dash level decoration. "
        "Answer with one JSON object and nothing else, with these fields: "
        "\"theme\" (one of: {}), \"density\" (number from 0 to 1), \"glow\" (boolean), "
        "and \"colors\", an object with hex strings like #RRGGBB for: "
        "fill (very dark block backing), panel (block design, a bit lighter than fill), "
        "line (bright block outline), glow, accent (small details), far (background shapes), "
        "farLight (highlights on background shapes), "
        "background, ground. Keep the outlines clearly readable against the background. "
        "The player's request: {}",
        themeList, prompt
    );

    matjson::Value const body = matjson::makeObject({
        { "contents", std::vector<matjson::Value> { matjson::makeObject({
            { "parts", std::vector<matjson::Value> { matjson::makeObject({ { "text", instructions } }) } },
        }) } },
        { "generationConfig", matjson::makeObject({ { "responseMimeType", "application/json" } }) },
    });

    auto const model = Mod::get()->getSettingValue<std::string>("gemini-model");
    web::WebRequest req;
    req.header("x-goog-api-key", Mod::get()->getSettingValue<std::string>("gemini-api-key"));
    req.header("Content-Type", "application/json");
    req.bodyJSON(body);
    req.timeout(asp::time::Duration::fromSecs(45));
    return req.post(fmt::format(
        "https://generativelanguage.googleapis.com/v1beta/models/{}:generateContent", model
    ));
}

Result<deco::PromptResult> parse(web::WebResponse const& response, deco::PromptResult fallback) {
    if (!response.ok()) {
        int const code = response.code();
        if (code == 400 || code == 401 || code == 403) return Err("The AI rejected the request. Check your API key.");
        if (code == 404) return Err("AI model not found. Check the model name in settings.");
        if (code == 429) return Err("AI limit reached. Try again in a minute.");
        return Err(fmt::format("AI request failed (code {})", code));
    }
    auto root = response.json();
    if (!root) return Err("The AI sent an unreadable answer.");
    auto text = root.unwrap()["candidates"][0]["content"]["parts"][0]["text"].asString();
    if (!text) return Err("The AI sent an empty answer.");
    auto parsed = matjson::parse(text.unwrap());
    if (!parsed) return Err("The AI answer was not valid JSON.");
    matjson::Value const spec = parsed.unwrap();
    if (!spec.isObject()) return Err("The AI answer had the wrong shape.");

    deco::PromptResult out = fallback;
    if (auto key = spec["theme"].asString()) out.theme = deco::themeByKey(key.unwrap());
    if (auto density = spec["density"].asDouble())
        out.densityDelta = std::clamp(density.unwrap(), 0.0, 1.0) - 0.6; // relative to the default
    if (auto glow = spec["glow"].asBool()) out.glow = glow.unwrap() ? 1 : 0;

    // Styles that change colour along the level keep their own hand-picked sets.
    if (!out.theme.palettes.empty()) return Ok(std::move(out));
    auto const& colors = spec["colors"];
    auto read = [&](char const* name, deco::Color& target) {
        if (auto value = colors[name].asString()) deco::parseHexColor(value.unwrap(), target);
    };
    read("fill", out.theme.role[deco::Fill]);
    read("panel", out.theme.role[deco::Panel]);
    read("line", out.theme.role[deco::Line]);
    read("glow", out.theme.role[deco::Glow]);
    read("accent", out.theme.role[deco::Accent]);
    read("far", out.theme.role[deco::Far]);
    read("farLight", out.theme.role[deco::FarLight]);
    read("background", out.theme.background);
    read("ground", out.theme.ground);
    return Ok(std::move(out));
}

} // namespace promptdeco::ai
