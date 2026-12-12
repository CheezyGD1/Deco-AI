
#pragma once

#include <Geode/Geode.hpp>

using namespace geode::prelude;

class DecoAIPopup : public geode::Popup<> {
protected:
    bool init() {
        if (!Popup::init(280.f, 190.f))
            return false;

        setTitle("DECO AI");

        auto subtitle = CCLabelBMFont::create(
            "Your Geometry Dash decoration tutor",
            "bigFont.fnt"
        );

        subtitle->setScale(0.38f);
        subtitle->setPosition({140.f, 135.f});
        m_mainLayer->addChild(subtitle);

        auto info = CCLabelBMFont::create(
            "Describe your dream decoration!",
            "goldFont.fnt"
        );

        info->setScale(0.5f);
        info->setPosition({140.f, 85.f});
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
