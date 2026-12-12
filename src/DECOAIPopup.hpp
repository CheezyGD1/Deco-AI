#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>
#include "TutorialGenerator.hpp"

using namespace geode::prelude;

class DecoAIPopup : public geode::Popup<> {
protected:
    TextInput* m_promptInput = nullptr;
    int m_difficulty = 0;

    bool init() {
        if (!Popup::init(320.f, 220.f))
            return false;

        setTitle("DECO AI");

        auto subtitle = CCLabelBMFont::create(
            "What decoration do you want to build?",
            "bigFont.fnt"
        );

        subtitle->setScale(0.42f);
        subtitle->setPosition({160.f, 165.f});
        m_mainLayer->addChild(subtitle);

        m_promptInput = TextInput::create(
            270.f,
            "Describe your decoration...",
            "chatFont.fnt"
        );

        m_promptInput->setPosition({160.f, 125.f});
        m_mainLayer->addChild(m_promptInput);

        auto difficulty = CCLabelBMFont::create(
            "Difficulty: Beginner",
            "bigFont.fnt"
        );

        difficulty->setScale(0.45f);
        difficulty->setPosition({160.f, 85.f});
        m_mainLayer->addChild(difficulty);

        auto info = CCLabelBMFont::create(
            "Tutorials for building decorations manually",
            "goldFont.fnt"
        );

        info->setScale(0.34f);
        info->setPosition({160.f, 45.f});
        m_mainLayer->addChild(info);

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
