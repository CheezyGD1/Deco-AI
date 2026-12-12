#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/TextInput.hpp>

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace DecoAI {
    enum class Difficulty {
        Beginner = 0,
        Intermediate = 1,
        Advanced = 2
    };

    struct Tutorial {
        std::string title;
        std::vector<std::string> objects;
        std::vector<std::string> colors;
        std::vector<std::string> layers;
        std::vector<std::string> steps;
    };

    static std::string lower(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return value;
    }

    static Tutorial generate(const std::string& prompt, Difficulty difficulty) {
        const auto p = lower(prompt);
        const bool tech = p.find("tech") != std::string::npos ||
                          p.find("cyber") != std::string::npos ||
                          p.find("neon") != std::string::npos;
        const bool nature = p.find("forest") != std::string::npos ||
                            p.find("nature") != std::string::npos ||
                            p.find("plant") != std::string::npos;
        const bool fire = p.find("fire") != std::string::npos ||
                          p.find("lava") != std::string::npos;
        const bool purple = p.find("purple") != std::string::npos;
        const bool glow = p.find("glow") != std::string::npos ||
                          p.find("neon") != std::string::npos;

        Tutorial t;
        t.title = "Decoration guide: " + prompt;

        if (tech) {
            t.objects = {"Block structures", "Thin outline details", "Glow decorations", "Small panel and line details"};
            t.colors = {"#100D20 - deep background", "#5725A8 - main purple", "#A45CFF - neon accent", "#E5D5FF - highlights"};
            t.layers = {"1. Background: dark geometric silhouettes", "2. Glow: soft light behind structures", "3. Structure: layered blocks and outlines", "4. Details: panels, lines and small accents"};
        } else if (nature) {
            t.objects = {"Natural block shapes", "Leaf-like decorations", "Rock details", "Soft light decorations"};
            t.colors = {"#10251C - deep green", "#286B45 - forest green", "#79B77B - light green", "#D2E8B5 - highlights"};
            t.layers = {"1. Background: distant tree silhouettes", "2. Middle: trunks and large plants", "3. Foreground: rocks and leaves", "4. Details: small foliage and lighting"};
        } else if (fire) {
            t.objects = {"Rock-like blocks", "Flame decorations", "Glow decorations", "Small spark details"};
            t.colors = {"#240D0B - dark red", "#9C2515 - deep orange", "#FF6A20 - bright orange", "#FFD36A - hot highlights"};
            t.layers = {"1. Background: dark warm atmosphere", "2. Glow: orange light behind structures", "3. Structure: rocky shapes and outlines", "4. Details: flames and sparks"};
        } else {
            t.objects = {"Basic blocks", "Outline objects", "Glow decorations", "Small decorative details"};
            t.colors = purple
                ? std::vector<std::string>{"#160D29 - dark purple", "#51258A - main purple", "#A45CFF - bright purple", "#E8D7FF - highlights"}
                : std::vector<std::string>{"#171727 - dark base", "#394A75 - secondary", "#779BCE - highlights", "#FFFFFF - details"};
            t.layers = {"1. Background: dark shapes behind the design", "2. Glow: lighting behind the main structure", "3. Structure: main blocks and outlines", "4. Details: small decorations and highlights"};
        }

        if (difficulty == Difficulty::Beginner) {
            t.steps = {
                "Choose a small section of your level and plan one clear focal shape.",
                "Build the main silhouette with simple blocks; keep the outline readable.",
                "Add a darker backing layer behind the silhouette.",
                "Place a few decorations inside the shape, leaving some empty space.",
                "Add a restrained glow behind the focal shape, not over every object.",
                "Use the palette consistently and test the section while playing."
            };
        } else if (difficulty == Difficulty::Intermediate) {
            t.steps = {
                "Sketch the composition with a foreground, structure and background.",
                "Build the largest background shapes first, using darker colors.",
                "Construct the main structure with varied block sizes and clean outlines.",
                "Add inner panels, patterns or foliage that match your theme.",
                "Place glow behind important edges and separate it from the structure.",
                "Use the brightest palette color only on focal details.",
                "Check readability at normal gameplay speed and remove clutter."
            };
        } else {
            t.steps = {
                "Plan a focal point, secondary shapes and a clear visual path through the section.",
                "Create depth with at least three distinct visual planes.",
                "Build the silhouette, then add offset outlines and controlled interior patterns.",
                "Use repeated motifs with deliberate size and spacing variation.",
                "Add lighting behind selected forms and preserve dark contrast areas.",
                "Introduce small accents only where they improve rhythm or guide the eye.",
                "Review at gameplay speed, adjust contrast, and remove details that compete with the focal point."
            };
        }

        if (glow)
            t.steps.push_back("Since you asked for glow, keep the brightest glow near the focal point and fade it outward.");

        return t;
    }

    static std::string format(const Tutorial& t) {
        std::string out = t.title + "\n\nRECOMMENDED OBJECTS\n";
        for (const auto& item : t.objects) out += "- " + item + "\n";
        out += "\nCOLOR PALETTE\n";
        for (const auto& item : t.colors) out += "- " + item + "\n";
        out += "\nDECORATION LAYERS\n";
        for (const auto& item : t.layers) out += "- " + item + "\n";
        out += "\nBUILDING STEPS\n";
        for (size_t i = 0; i < t.steps.size(); ++i)
            out += std::to_string(i + 1) + ". " + t.steps[i] + "\n";
        out += "\nOffline guide: this version uses built-in theme rules, not a connected online AI.";
        return out;
    }
}

class DecoAIPopup : public geode::Popup {
protected:
    TextInput* m_prompt = nullptr;
    CCLabelBMFont* m_difficultyLabel = nullptr;
    int m_difficulty = 0;

    const char* difficultyName() const {
        if (m_difficulty == 1) return "Intermediate";
        if (m_difficulty == 2) return "Advanced";
        return "Beginner";
    }

    void onDifficulty(CCObject*) {
        m_difficulty = (m_difficulty + 1) % 3;
        const auto label = std::string("Difficulty: ") + difficultyName();
        m_difficultyLabel->setString(label.c_str());
    }

    void onGenerate(CCObject*) {
        if (!m_prompt) return;
        const std::string prompt = m_prompt->getString();
        if (prompt.empty()) {
            FLAlertLayer::create("DECO AI", "Enter a decoration idea first.", "OK")->show();
            return;
        }

        const auto tutorial = DecoAI::generate(
            prompt, static_cast<DecoAI::Difficulty>(m_difficulty)
        );
        const auto content = DecoAI::format(tutorial);
        FLAlertLayer::create("DECO AI Tutorial", content.c_str(), "Close")->show();
    }

    bool init() {
        if (!Popup::init(340.f, 260.f))
            return false;

        this->setTitle("DECO AI");

        auto subtitle = CCLabelBMFont::create(
            "YOUR GEOMETRY DASH DECORATION TUTOR", "bigFont.fnt"
        );
        subtitle->setScale(0.34f);
        subtitle->setPosition({170.f, 205.f});
        m_mainLayer->addChild(subtitle);

        auto promptLabel = CCLabelBMFont::create("DESCRIBE YOUR DECORATION", "bigFont.fnt");
        promptLabel->setScale(0.42f);
        promptLabel->setPosition({170.f, 170.f});
        m_mainLayer->addChild(promptLabel);

        m_prompt = TextInput::create(
            290.f, "Example: purple futuristic city...", "chatFont.fnt"
        );
        m_prompt->setPosition({170.f, 130.f});
        m_mainLayer->addChild(m_prompt);

        m_difficultyLabel = CCLabelBMFont::create("Difficulty: Beginner", "bigFont.fnt");
        m_difficultyLabel->setScale(0.48f);
        m_difficultyLabel->setPosition({170.f, 92.f});
        m_mainLayer->addChild(m_difficultyLabel);

        auto difficultyLabel = CCLabelBMFont::create("CHANGE DIFFICULTY", "bigFont.fnt");
        difficultyLabel->setScale(0.43f);
        auto difficultyButton = CCMenuItemSpriteExtra::create(
            difficultyLabel, this, menu_selector(DecoAIPopup::onDifficulty)
        );
        auto difficultyMenu = CCMenu::create();
        difficultyMenu->addChild(difficultyButton);
        difficultyMenu->setPosition({170.f, 58.f});
        m_mainLayer->addChild(difficultyMenu);

        auto generateLabel = CCLabelBMFont::create("GENERATE TUTORIAL", "bigFont.fnt");
        generateLabel->setScale(0.52f);
        auto generateButton = CCMenuItemSpriteExtra::create(
            generateLabel, this, menu_selector(DecoAIPopup::onGenerate)
        );
        auto generateMenu = CCMenu::create();
        generateMenu->addChild(generateButton);
        generateMenu->setPosition({170.f, 23.f});
        m_mainLayer->addChild(generateMenu);

        return true;
    }

public:
    static DecoAIPopup* create() {
        auto ret = new DecoAIPopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(DecoAIMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init())
            return false;

        auto menu = this->getChildByID("bottom-menu");
        if (menu) {
            auto sprite = CCSprite::createWithSpriteFrameName("GJ_likeBtn_001.png");
            if (sprite) {
                auto button = CCMenuItemSpriteExtra::create(
                    sprite, this, menu_selector(DecoAIMenuLayer::onOpenDecoAI)
                );
                button->setID("deco-ai-button"_spr);
                menu->addChild(button);
                menu->updateLayout();
            }
        }
        return true;
    }

    void onOpenDecoAI(CCObject*) {
        DecoAIPopup::create()->show();
    }
};
