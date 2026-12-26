#include <Geode/Geode.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Button.hpp>

#include "DecoPopup.hpp"

using namespace geode::prelude;

class $modify(PromptDecoEditorUI, EditorUI) {
    struct Fields {
        Button* button = nullptr;
    };

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto sprite = ButtonSprite::create("Deco", "goldFont.fnt", "GJ_button_03.png");
        sprite->setScale(.55f);
        auto holder = CCNode::create();
        holder->setContentSize(sprite->getScaledContentSize());
        sprite->setPosition(holder->getContentSize() / 2);
        holder->addChild(sprite);

        auto button = Button::createWithNode(holder, [this](auto) {
            if (auto popup = promptdeco::DecoPopup::create(this)) popup->show();
        });
        auto const size = CCDirector::get()->getWinSize();
        auto const x = Mod::get()->getSettingValue<int64_t>("button-x");
        auto const y = Mod::get()->getSettingValue<int64_t>("button-y");
        button->setPosition({ size.width * x / 100.f, size.height * y / 100.f });
        button->setID("open-button"_spr);
        this->addChild(button, 100);
        m_fields->button = button;
        return true;
    }

    // The game hides the editor controls during playtest; follow along.
    void showUI(bool show) {
        EditorUI::showUI(show);
        if (auto button = m_fields->button) button->setVisible(show);
    }
};
