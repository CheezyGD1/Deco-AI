
#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>

#include "TutorialGenerator.hpp"
#include "TutorialPopup.hpp"

using namespace geode::prelude;

class DecoAIPopup : public geode::Popup<> {
protected:
    TextInput* m_promptInput = nullptr;
    CCLabelBMFont* m_difficultyLabel = nullptr;
    int m_difficulty = 0;

    void onDifficulty(CCObject*) {
        m_difficulty = (m_difficulty + 1) % 3;

        const char* names[] = {
            "Beginner",
            "Intermediate",
            "Advanced"
        };

        m_difficultyLabel->setString(
            (std::string("Difficulty: ") +
             names[m_difficulty]).c_str()
        );
    }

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
        if (!Popup::init(320.f, 280.f))
            return false;

        setTitle("DECO AI");

        auto subtitle = CCLabelBMFont::create(
            "What decoration do you want to build?",
            "bigFont.fnt"
        );

        subtitle->setScale(0.42f);
        subtitle->setPosition({160.f, 205.f});
        m_mainLayer->addChild(subtitle);

        m_promptInput = TextInput::create(
            270.f,
            "Describe your decoration...",
            "chatFont.fnt"
        );

        m_promptInput->setPosition({160.f, 165.f});
        m_mainLayer->addChild(m_promptInput);

        m_difficultyLabel = CCLabelBMFont::create(
            "Difficulty: Beginner",
            "bigFont.fnt"
        );

        m_difficultyLabel->setScale(0.45f);
        m_difficultyLabel->setPosition({160.f, 120.f});
        m_mainLayer->addChild(m_difficultyLabel);

        auto difficultyLabel = CCLabelBMFont::create(
            "CHANGE DIFFICULTY",
            "bigFont.fnt"
        );

        difficultyLabel->setScale(0.45f);

        auto difficultyButton = CCMenuItemLabel::create(
            difficultyLabel,
            this,
            menu_selector(DecoAIPopup::onDifficulty)
        );

        auto difficultyMenu = CCMenu::create();
        difficultyMenu->addChild(difficultyButton);
        difficultyMenu->setPosition({160.f, 85.f});
        m_mainLayer->addChild(difficultyMenu);

        auto generateLabel = CCLabelBMFont::create(
            "GENERATE TUTORIAL",
            "bigFont.fnt"
        );

        generateLabel->setScale(0.55f);

        auto generateButton = CCMenuItemLabel::create(
            generateLabel,
            this,
            menu_selector(DecoAIPopup::onGenerate)
        );

        auto generateMenu = CCMenu::create();
        generateMenu->addChild(generateButton);
        generateMenu->setPosition({160.f, 40.f});
        m_mainLayer->addChild(generateMenu);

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
