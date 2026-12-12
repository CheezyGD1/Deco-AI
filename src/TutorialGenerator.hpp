
#pragma once

#include <Geode/Geode.hpp>
#include "DECOAI.hpp"

using namespace geode::prelude;

class TutorialPopup : public geode::Popup<> {
protected:
    DecoAI::Tutorial m_tutorial;

    bool init(DecoAI::Tutorial tutorial) {
        m_tutorial = tutorial;

        if (!Popup::init(360.f, 340.f))
            return false;

        setTitle("DECO AI Tutorial");

        auto title = CCLabelBMFont::create(
            m_tutorial.title.c_str(),
            "bigFont.fnt"
        );

        title->setScale(0.36f);
        title->setPosition({180.f, 290.f});
        m_mainLayer->addChild(title);

        auto addSection = [this](
            const char* heading,
            const std::vector<std::string>& items,
            float& y
        ) {
            auto label = CCLabelBMFont::create(
                heading,
                "bigFont.fnt"
            );

            label->setScale(0.42f);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({22.f, y});
            m_mainLayer->addChild(label);

            y -= 22.f;

            for (auto const& item : items) {
                auto line = CCLabelBMFont::create(
                    ("- " + item).c_str(),
                    "chatFont.fnt"
                );

                line->setScale(0.34f);
                line->setAnchorPoint({0.f, 0.5f});
                line->setPosition({25.f, y});
                m_mainLayer->addChild(line);

                y -= 17.f;
            }

            y -= 9.f;
        };

        float y = 260.f;

        addSection("RECOMMENDED OBJECTS", m_tutorial.objects, y);
        addSection("COLOR PALETTE", m_tutorial.colors, y);
        addSection("DECORATION LAYERS", m_tutorial.layers, y);
        addSection("BUILDING STEPS", m_tutorial.steps, y);

        auto footer = CCLabelBMFont::create(
            "BUILD IT YOURSELF. LEARN AS YOU GO.",
            "goldFont.fnt"
        );

        footer->setScale(0.30f);
        footer->setPosition({180.f, 12.f});
        m_mainLayer->addChild(footer);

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
