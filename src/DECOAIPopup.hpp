
#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

class DecoAIPopup : public geode::Popup<> {
protected:
    TextInput* m_promptInput = nullptr;

    bool init() {
        if (!Popup::init(320.f, 220.f))
            return false;

        setTitle("DECO AI");

        auto subtitle = CCLabelBMFont::create(
            "What decoration do you want to build?",
            "bigFont.fnt"
        );

        subtitle->setScale(0.42f);
        subtitle->setPosition({160.f, 145.f});
        m_mainLayer->addChild(subtitle);

        m_promptInput = TextInput::create(
            270.f,
            "Describe your decoration...",
            "chatFont.fnt"
        );

        m_promptInput->setPosition({160.f, 105.f});
        m_mainLayer->addChild(m_promptInput);

        auto info = CCLabelBMFont::create(
            "DECO AI will teach you step by step!",
            "goldFont.fnt"
        );

        info->setScale(0.42f);
        info->setPosition({160.f, 65.f});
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
