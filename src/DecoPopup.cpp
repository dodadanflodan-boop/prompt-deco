#include "DecoPopup.hpp"
#include "Ai.hpp"
#include "Editor.hpp"

#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemToggler.hpp>

#include <algorithm>
#include <cstdlib>

using namespace geode::prelude;

namespace promptdeco {

DecoPopup* DecoPopup::create(EditorUI* ui) {
    auto popup = new DecoPopup();
    if (popup->init(ui)) {
        popup->autorelease();
        return popup;
    }
    delete popup;
    return nullptr;
}

bool DecoPopup::init(EditorUI* ui) {
    if (!Popup::init(400.f, 280.f)) return false;
    m_ui = ui;
    this->setTitle("Prompt Deco");

    auto mod = Mod::get();
    m_theme = std::clamp(
        static_cast<int>(mod->getSavedValue<int64_t>("theme", 0)), 0, static_cast<int>(deco::themes().size())
    );
    m_density = std::clamp(static_cast<int>(mod->getSavedValue<int64_t>("density", 60)), 0, 100);

    m_prompt = TextInput::create(350.f, "Describe the look: purple lava cave...", "chatFont.fnt");
    m_prompt->setCommonFilter(CommonFilter::Any);
    m_prompt->setMaxCharCount(160);
    m_prompt->setString(mod->getSavedValue<std::string>("prompt", ""));
    m_mainLayer->addChildAtPosition(m_prompt, Anchor::Top, { 0.f, -52.f });

    auto label = [this](char const* text, Anchor anchor, CCPoint offset, float scale) {
        auto node = CCLabelBMFont::create(text, "bigFont.fnt");
        node->setScale(scale);
        m_mainLayer->addChildAtPosition(node, anchor, offset);
        return node;
    };

    // theme picker
    int const count = static_cast<int>(deco::themes().size()) + 1;
    m_themeLabel = label("", Anchor::Top, { 0.f, -87.f }, .45f);
    this->addButton("<", { -130.f, -87.f }, "GJ_button_04.png", .6f, [this, count](auto) {
        m_theme = (m_theme + count - 1) % count;
        this->refreshLabels();
    });
    this->addButton(">", { 130.f, -87.f }, "GJ_button_04.png", .6f, [this, count](auto) {
        m_theme = (m_theme + 1) % count;
        this->refreshLabels();
    });

    // density
    m_densityLabel = label("", Anchor::Top, { 0.f, -116.f }, .45f);
    this->addButton("-", { -130.f, -116.f }, "GJ_button_04.png", .6f, [this](auto) {
        m_density = std::max(0, m_density - 10);
        this->refreshLabels();
    });
    this->addButton("+", { 130.f, -116.f }, "GJ_button_04.png", .6f, [this](auto) {
        m_density = std::min(100, m_density + 10);
        this->refreshLabels();
    });

    // switches
    this->addToggle("Glow", "glow", true, { -165.f, -148.f });
    this->addToggle("Block design", "block-design", true, { -45.f, -148.f });
    this->addToggle("Scenery", "scenery", true, { 90.f, -148.f });
    this->addToggle("BG colors", "level-colors", true, { -165.f, -176.f });
    this->addToggle("Beat pulse", "beat-pulse", false, { -45.f, -176.f });
    this->addToggle("Use AI", "use-ai", false, { 90.f, -176.f });

    label("BPM", Anchor::Top, { -30.f, -204.f }, .4f);
    m_bpmInput = TextInput::create(70.f, "120");
    m_bpmInput->setCommonFilter(CommonFilter::UFloat);
    m_bpmInput->setMaxCharCount(6);
    m_bpmInput->setString(mod->getSavedValue<std::string>("bpm", "120"));
    m_bpmInput->setScale(.7f);
    m_mainLayer->addChildAtPosition(m_bpmInput, Anchor::Top, { 25.f, -204.f });

    this->addButton("Decorate", { -115.f, -236.f }, "GJ_button_01.png", .8f, [this](auto) { this->run(false); });
    this->addButton("Reroll", { 0.f, -236.f }, "GJ_button_02.png", .8f, [this](auto) { this->run(true); });
    this->addButton("Remove", { 110.f, -236.f }, "GJ_button_06.png", .8f, [this](auto) {
        if (m_busy) return;
        auto const outcome = removeAll(m_ui);
        this->setStatus(outcome.message, !outcome.ok);
    });
    this->addButton("?", { 175.f, -20.f }, "GJ_button_05.png", .6f, [this](auto) { this->showHelp(); });

    m_status = label("", Anchor::Bottom, { 0.f, 16.f }, .35f);
    this->refreshLabels();
    this->setStatus(
        hasSelection(m_ui) ? "Will decorate the selected objects" : "Nothing selected: will decorate the whole level"
    );
    return true;
}

// Positions are relative to the top centre of the popup.
Button* DecoPopup::addButton(
    char const* text, CCPoint position, char const* background, float scale, Button::ButtonCallback callback
) {
    auto sprite = ButtonSprite::create(text, "goldFont.fnt", background);
    sprite->setScale(scale);
    auto holder = CCNode::create();
    holder->setContentSize(sprite->getScaledContentSize());
    sprite->setPosition(holder->getContentSize() / 2);
    holder->addChild(sprite);
    auto button = Button::createWithNode(holder, std::move(callback));
    m_mainLayer->addChildAtPosition(button, Anchor::Top, position);
    return button;
}

void DecoPopup::addToggle(char const* text, char const* key, bool fallback, CCPoint position) {
    bool const on = Mod::get()->getSavedValue<bool>(key, fallback);
    auto box = [](bool checked) {
        auto sprite = CCSprite::createWithSpriteFrameName(checked ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png");
        sprite->setScale(.6f);
        return sprite;
    };
    auto node = CCNode::create();
    node->setContentSize({ 24.f, 24.f });
    auto sprite = box(on);
    sprite->setPosition({ 12.f, 12.f });
    node->addChild(sprite);
    auto button = Button::createWithNode(node, [key, fallback, sprite](auto) {
        bool const value = !Mod::get()->getSavedValue<bool>(key, fallback);
        Mod::get()->setSavedValue<bool>(key, value);
        if (auto frame = CCSpriteFrameCache::get()->spriteFrameByName(
                value ? "GJ_checkOn_001.png" : "GJ_checkOff_001.png"))
            sprite->setDisplayFrame(frame);
    });
    m_mainLayer->addChildAtPosition(button, Anchor::Top, position);

    auto label = CCLabelBMFont::create(text, "bigFont.fnt");
    label->setScale(.35f);
    label->setAnchorPoint({ 0.f, .5f });
    m_mainLayer->addChildAtPosition(label, Anchor::Top, position + ccp(16.f, 0.f));
}

void DecoPopup::refreshLabels() {
    std::string const name = m_theme == 0 ? "Auto (from prompt)" : deco::themes()[m_theme - 1].name;
    m_themeLabel->setString(fmt::format("Style: {}", name).c_str());
    m_themeLabel->limitLabelWidth(220.f, .45f, .2f);
    m_densityLabel->setString(fmt::format("Detail: {}%", m_density).c_str());
}

void DecoPopup::setStatus(std::string const& text, bool error) {
    m_status->setString(text.c_str());
    m_status->setColor(error ? ccColor3B { 255, 110, 110 } : ccColor3B { 255, 255, 255 });
    m_status->limitLabelWidth(370.f, .35f, .15f);
}

void DecoPopup::save() {
    auto mod = Mod::get();
    mod->setSavedValue<std::string>("prompt", m_prompt->getString());
    mod->setSavedValue<std::string>("bpm", m_bpmInput->getString());
    mod->setSavedValue<int64_t>("theme", m_theme);
    mod->setSavedValue<int64_t>("density", m_density);
}

void DecoPopup::run(bool reroll) {
    if (m_busy) return;
    this->save();
    auto mod = Mod::get();
    if (reroll) mod->setSavedValue<int64_t>("seed", mod->getSavedValue<int64_t>("seed", 1) + 1);

    std::string const prompt = m_prompt->getString();
    std::string const key = m_theme == 0 ? "auto" : deco::themes()[m_theme - 1].key;
    auto const offline = deco::interpretPrompt(prompt, key);

    bool const useAi = mod->getSavedValue<bool>("use-ai", false) && !prompt.empty();
    if (!useAi) return this->finish(offline);
    // Reroll reuses the last AI answer instead of asking again.
    std::string const cacheKey = key + "|" + prompt;
    if (reroll && m_aiCache && m_aiCacheKey == cacheKey) return this->finish(*m_aiCache);
    if (!ai::hasKey()) {
        this->setStatus("Add your free Gemini API key in the mod settings, or turn off Use AI", true);
        return;
    }

    m_busy = true;
    this->setStatus("Asking the AI...");
    this->askAi(prompt, key, offline, 1);
}

void DecoPopup::askAi(std::string const& prompt, std::string const& key, deco::PromptResult offline, int attempt) {
    m_task.spawn(ai::request(prompt), [this, prompt, key, offline, attempt](web::WebResponse response) {
        // Busy servers and timeouts (negative codes) are usually temporary.
        int const code = response.code();
        bool const temporary = !response.ok() && (code < 0 || code == 429 || code >= 500);
        if (temporary && attempt < 2) {
            this->setStatus("The AI is busy, trying once more...");
            return this->askAi(prompt, key, offline, attempt + 1);
        }
        m_busy = false;
        auto parsed = ai::parse(response, offline);
        if (!parsed) {
            if (!temporary) return this->setStatus(parsed.unwrapErr(), true);
            this->finish(offline);
            this->setStatus("The AI is busy, so this was decorated without it.", true);
            return;
        }
        auto style = std::move(parsed).unwrap();
        // A style picked by hand wins over the AI's choice; keep the AI's colours.
        if (key != "auto") {
            auto chosen = deco::themeByKey(key);
            std::copy(std::begin(style.theme.role), std::end(style.theme.role), std::begin(chosen.role));
            chosen.background = style.theme.background;
            chosen.ground = style.theme.ground;
            if (style.theme.palettes.empty()) chosen.palettes.clear();
            style.theme = chosen;
        }
        m_aiCache = style;
        m_aiCacheKey = key + "|" + prompt;
        this->finish(style);
    });
}

void DecoPopup::finish(deco::PromptResult const& style) {
    auto mod = Mod::get();
    Request request;
    request.theme = style.theme;
    request.options.density = std::clamp(m_density / 100.0 + style.densityDelta, 0.0, 1.0);
    request.options.glow = style.glow == -1 ? mod->getSavedValue<bool>("glow", true) : style.glow == 1;
    request.options.scenery = style.scenery == -1 ? mod->getSavedValue<bool>("scenery", true) : style.scenery == 1;
    request.options.blockDesign = mod->getSavedValue<bool>("block-design", true);
    request.options.seed = static_cast<std::uint32_t>(mod->getSavedValue<int64_t>("seed", 1));
    request.options.maxPieces = static_cast<std::size_t>(mod->getSettingValue<int64_t>("max-objects"));
    request.levelColors = mod->getSavedValue<bool>("level-colors", true);
    request.beatPulse = mod->getSavedValue<bool>("beat-pulse", false);
    request.bpm = std::strtod(m_bpmInput->getString().c_str(), nullptr);
    if (request.beatPulse && !(request.bpm >= 20 && request.bpm <= 400)) {
        this->setStatus("Enter the song's BPM (20 to 400)", true);
        return;
    }

    auto const outcome = apply(m_ui, request);
    this->setStatus(outcome.message, !outcome.ok);
}

void DecoPopup::showHelp() {
    FLAlertLayer::create(
        "Prompt Deco",
        "<cy>Select</c> objects to decorate only those, or nothing for the whole level.\n"
        "<cg>Decorate</c> replaces earlier decoration from this mod. <co>Reroll</c> tries a new variation.\n"
        "<cr>Remove</c> deletes it. Editor <cy>Undo</c> works too: press it twice after a re-run. Undo keeps the colors; Remove restores them.",
        "OK"
    )->show();
}

} // namespace promptdeco
