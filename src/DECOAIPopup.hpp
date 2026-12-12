
#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>

#include "TutorialGenerator.hpp"
#include "TutorialPopup.hpp"

using namespace geode::prelude;

class DecoAIPopup : public geode::Popup<> {
protected:
    TextInput* m_promptInput = nullptr;
    int m_difficulty = 0;

    void onGenerate(CCObject*) {
        std::string prompt = m_promptInput->getString();

        if (prompt.empty()) {
            FLAlertLayer::create(
                "DECO AI",
                "Please describe a decoration first!",
                "OK"
            )->show();
            return;
        }

        auto tutorial = DecoAI::generateTutorial(
            prompt,
            static_cast<DecoAI::Difficulty>(m_difficulty)
        );

        TutorialPopup::create(tutorial)->show();
    }

    bool init() {
        if (!Popup::init(320.f, 260.f))
            return false;

        setTitle("DECO AI");

        auto subtitle = CCLabelBMFont::create(
            "What decoration do you want to build?",
            "bigFont.fnt"
        );

        subtitle->setScale(0.42f);
        subtitle->setPosition({160.f, 185.f});
        m_mainLayer->addChild(subtitle);

        m_promptInput = TextInput::create(
            270.f,
            "Describe your decoration...",
            "chatFont.fnt"
        );

        m_promptInput->setPosition({160.f, 145.f});
        m_mainLayer->addChild(m_promptInput);

        auto difficulty = CCLabelBMFont::create(
            "Difficulty: Beginner",
            "bigFont.fnt"
        );

        difficulty->setScale(0.45f);
        difficulty->setPosition({160.f, 105.f});
        m_mainLayer->addChild(difficulty);

        auto info = CCLabelBMFont::create(
            "Build decorations manually with guided steps!",
            "goldFont.fnt"
        );

        info->setScale(0.34f);
        info->setPosition({160.f, 70.f});
        m_mainLayer->addChild(info);

        auto buttonLabel = CCLabelBMFont::create(
            "GENERATE TUTORIAL",
            "bigFont.fnt"
        );

        buttonLabel->setScale(0.55f);

        auto button = CCMenuItemLabel::create(
            buttonLabel,
            this,
            menu_selector(DecoAIPopup::onGenerate)
        );

        auto menu = CCMenu::create();
        menu->addChild(button);
        menu->setPosition({160.f, 30.f});
        m_mainLayer->addChild(menu);

        return true;
    }

public:
    static DecoAIPopup* create() {
        auto ret = new DecoAIPopup();

        if (ret->init()) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }
};
