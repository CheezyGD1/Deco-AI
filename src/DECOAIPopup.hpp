
#pragma once

#include <Geode/Geode.hpp>
#include "DECOAI.hpp"

using namespace geode::prelude;

class TutorialPopup : public geode::Popup<> {
protected:
    DecoAI::Tutorial m_tutorial;

    bool init(DecoAI::Tutorial tutorial) {
        m_tutorial = tutorial;

        if (!Popup::init(340.f, 300.f))
            return false;

        setTitle("Your Decoration Tutorial");

        auto title = CCLabelBMFont::create(
            m_tutorial.title.c_str(),
            "bigFont.fnt"
        );

        title->setScale(0.38f);
        title->setPosition({170.f, 255.f});
        m_mainLayer->addChild(title);

        auto objectsTitle = CCLabelBMFont::create(
            "RECOMMENDED OBJECTS",
            "bigFont.fnt"
        );

        objectsTitle->setScale(0.42f);
        objectsTitle->setPosition({170.f, 220.f});
        m_mainLayer->addChild(objectsTitle);

        std::string objectsText;

        for (auto const& object : m_tutorial.objects) {
            objectsText += "- " + object + "\n";
        }

        auto objects = CCLabelBMFont::create(
            objectsText.c_str(),
            "chatFont.fnt"
        );

        objects->setScale(0.38f);
        objects->setPosition({170.f, 190.f});
        m_mainLayer->addChild(objects);

        auto colorsTitle = CCLabelBMFont::create(
            "COLOR PALETTE",
            "bigFont.fnt"
        );

        colorsTitle->setScale(0.42f);
        colorsTitle->setPosition({170.f, 145.f});
        m_mainLayer->addChild(colorsTitle);

        std::string colorsText;

        for (auto const& color : m_tutorial.colors) {
            colorsText += color + "   ";
        }

        auto colors = CCLabelBMFont::create(
            colorsText.c_str(),
            "chatFont.fnt"
        );

        colors->setScale(0.42f);
        colors->setPosition({170.f, 120.f});
        m_mainLayer->addChild(colors);

        auto stepsTitle = CCLabelBMFont::create(
            "BUILDING STEPS",
            "bigFont.fnt"
        );

        stepsTitle->setScale(0.42f);
        stepsTitle->setPosition({170.f, 85.f});
        m_mainLayer->addChild(stepsTitle);

        float y = 60.f;

        for (size_t i = 0; i < m_tutorial.steps.size(); i++) {
            std::string stepText =
                std::to_string(i + 1) + ". " +
                m_tutorial.steps[i];

            auto step = CCLabelBMFont::create(
                stepText.c_str(),
                "chatFont.fnt"
            );

            step->setScale(0.32f);
            step->setAnchorPoint({0.f, 0.5f});
            step->setPosition({20.f, y});
            m_mainLayer->addChild(step);

            y -= 17.f;

            if (y < 10.f)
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
