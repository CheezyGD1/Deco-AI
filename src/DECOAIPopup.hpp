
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

    const char* getDifficultyName() {
        switch (m_difficulty) {
            case 1: return "Intermediate";
            case 2: return "Advanced";
            default: return "Beginner";
        }
    }

    void onDifficulty(CCObject*) {
        m_difficulty = (m_difficulty + 1) % 3;

        std::string text =
            std::string("Difficulty: ") + getDifficultyName();

        m_difficultyLabel->setString(text.c_str());
    }

    void onGenerate(CCObject*) {
        if (!m_promptInput)
            return;

        std::string prompt = m_promptInput->getString();

        if (prompt.empty()) {
            FLAlertLayer::create(
                "DECO AI",
                "Enter a decoration idea first!",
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
        if (!Popup::init(340.f, 280.f))
            return false;

        setTitle("DECO AI");

        auto subtitle = CCLabelBMFont::create(
            "YOUR GEOMETRY DASH DECORATION TUTOR",
            "bigFont.fnt"
        );

        subtitle->setScale(0.36f);
        subtitle->setPosition({170.f, 220.f});
        m_mainLayer->addChild(subtitle);

        auto promptTitle = CCLabelBMFont::create(
            "DESCRIBE YOUR DECORATION",
            "bigFont.fnt"
        );

        promptTitle->setScale(0.43f);
        promptTitle->setPosition({170.f, 185.f});
        m_mainLayer->addChild(promptTitle);

        m_promptInput = TextInput::create(
            290.f,
            "Example: purple futuristic city...",
            "chatFont.fnt"
        );

        m_promptInput->setPosition({170.f, 145.f});
        m_mainLayer->addChild(m_promptInput);

        m_difficultyLabel = CCLabelBMFont::create(
            "Difficulty: Beginner",
            "bigFont.fnt"
        );

        m_difficultyLabel->setScale(0.48f);
        m_difficultyLabel->setPosition({170.f, 105.f});
        m_mainLayer->addChild(m_difficultyLabel);

        auto difficultyText = CCLabelBMFont::create(
            "CHANGE DIFFICULTY",
            "bigFont.fnt"
        );

        difficultyText->setScale(0.45f);

        auto difficultyButton = CCMenuItemLabel::create(
            difficultyText,
            this,
            menu_selector(DecoAIPopup::onDifficulty)
        );

        auto difficultyMenu = CCMenu::create();
        difficultyMenu->addChild(difficultyButton);
        difficultyMenu->setPosition({170.f, 72.f});
        m_mainLayer->addChild(difficultyMenu);

        auto generateText = CCLabelBMFont::create(
            "GENERATE TUTORIAL",
            "bigFont.fnt"
        );

        generateText->setScale(0.55f);

        auto generateButton = CCMenuItemLabel::create(
            generateText,
            this,
            menu_selector(DecoAIPopup::onGenerate)
        );

        auto generateMenu = CCMenu::create();
        generateMenu->addChild(generateButton);
        generateMenu->setPosition({170.f, 32.f});
        m_mainLayer->addChild(generateMenu);

        auto footer = CCLabelBMFont::create(
            "BUILD IT YOURSELF. LEARN AS YOU GO.",
            "goldFont.fnt"
        );

        footer->setScale(0.32f);
        footer->setPosition({170.f, 12.f});
        m_mainLayer->addChild(footer);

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
