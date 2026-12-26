#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/web.hpp>
#include <optional>
#include <string>
#include "engine/Engine.hpp"

namespace promptdeco {

class DecoPopup : public geode::Popup {
public:
    static DecoPopup* create(EditorUI* ui);

private:
    EditorUI* m_ui = nullptr;
    geode::TextInput* m_prompt = nullptr;
    geode::TextInput* m_bpmInput = nullptr;
    cocos2d::CCLabelBMFont* m_themeLabel = nullptr;
    cocos2d::CCLabelBMFont* m_densityLabel = nullptr;
    cocos2d::CCLabelBMFont* m_status = nullptr;
    geode::async::TaskHolder<geode::utils::web::WebResponse> m_task;
    bool m_busy = false;
    std::string m_aiCacheKey;
    std::optional<deco::PromptResult> m_aiCache;

    int m_theme = 0; // 0 is "Auto", then themes() in order
    int m_density = 60;

    bool init(EditorUI* ui);
    geode::Button* addButton(
        char const* text, cocos2d::CCPoint position, char const* background, float scale,
        geode::Button::ButtonCallback callback
    );
    void addToggle(char const* text, char const* key, bool fallback, cocos2d::CCPoint position);
    void refreshLabels();
    void setStatus(std::string const& text, bool error = false);
    void save();
    void run(bool reroll);
    void finish(deco::PromptResult const& style);
    void askAi(std::string const& prompt, std::string const& key, deco::PromptResult offline, int attempt);
    void showHelp();
};

} // namespace promptdeco
