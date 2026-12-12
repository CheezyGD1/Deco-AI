#pragma once

#include <Geode/Geode.hpp>
#include "DECOAI.hpp"

using namespace geode::prelude;

class TutorialPopup : public geode::Popup<> {
protected:
    DecoAI::Tutorial m_tutorial;

    bool init(DecoAI::Tutorial tutorial) {
        m_tutorial = tutorial;

        if (!Popup::init(320.f, 260.f))
            return false;

        setTitle("Your Decoration Tutorial");

        float y = 205.f;

        auto title = CCLabelBMFont::create(
            m_tutorial.title.c_str(),
            "bigFont.fnt"
        );

        title->setScale(0.42f);
        title->setPosition({160.f, y});
        m_mainLayer->addChild(title);

        y -= 45.f;

        for (auto const& step : m_tutorial.steps) {
            auto label = CCLabelBMFont::create(
                step.c_str(),
                "chatFont.fnt"
            );

            label->setScale(0.36f);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({25.f, y});
            m_mainLayer->addChild(label);

            y -= 27.f;

            if (y < 25.f)
                break;
        }

        return true;
    }

public:
    static TutorialPopup* create(DecoAI::Tutorial tutorial) {
        auto ret = new TutorialPopup();

        if (ret->init(tutorial)) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }
};
