#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextArea.hpp>
#include <Geode/ui/TextInput.hpp>

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace DecoAI {
    constexpr size_t MAX_PROMPT_LENGTH = 100;

    enum class Difficulty {
        Beginner = 0,
        Intermediate = 1,
        Advanced = 2
    };

    struct Tutorial {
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

    static std::string trim(std::string value) {
        const auto isSpace = [](unsigned char c) { return std::isspace(c) != 0; };
        value.erase(value.begin(), std::find_if(value.begin(), value.end(),
            [&](unsigned char c) { return !isSpace(c); }));
        value.erase(std::find_if(value.rbegin(), value.rend(),
            [&](unsigned char c) { return !isSpace(c); }).base(), value.end());
        return value;
    }

    // This is a deterministic, offline rule-based guide generator. It does not
    // contact a server or use a machine-learning model.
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

        if (tech) {
            t.objects = {"Block structures", "Thin outline details", "Glow decorations", "Small panel and line details"};
            t.colors = {"#100D20 - deep background", "#5725A8 - main purple", "#A45CFF - neon accent", "#E5D5FF - highlights"};
            t.layers = {"Background: dark geometric silhouettes", "Glow: soft light behind structures", "Structure: layered blocks and outlines", "Details: panels, lines and small accents"};
        } else if (nature) {
            t.objects = {"Natural block shapes", "Leaf-like decorations", "Rock details", "Soft light decorations"};
            t.colors = {"#10251C - deep green", "#286B45 - forest green", "#79B77B - light green", "#D2E8B5 - highlights"};
            t.layers = {"Background: distant tree silhouettes", "Middle: trunks and large plants", "Foreground: rocks and leaves", "Details: small foliage and lighting"};
        } else if (fire) {
            t.objects = {"Rock-like blocks", "Flame decorations", "Glow decorations", "Small spark details"};
            t.colors = {"#240D0B - dark red", "#9C2515 - deep orange", "#FF6A20 - bright orange", "#FFD36A - hot highlights"};
            t.layers = {"Background: dark warm atmosphere", "Glow: orange light behind structures", "Structure: rocky shapes and outlines", "Details: flames and sparks"};
        } else {
            t.objects = {"Basic blocks", "Outline objects", "Glow decorations", "Small decorative details"};
            t.colors = purple
                ? std::vector<std::string>{"#160D29 - dark purple", "#51258A - main purple", "#A45CFF - bright purple", "#E8D7FF - highlights"}
                : std::vector<std::string>{"#171727 - dark base", "#394A75 - secondary", "#779BCE - highlights", "#FFFFFF - details"};
            t.layers = {"Background: dark shapes behind the design", "Glow: lighting behind the main structure", "Structure: main blocks and outlines", "Details: small decorations and highlights"};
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

        if (glow) {
            t.steps.push_back("Keep the brightest glow near the focal point and fade it outward.");
        }

        return t;
    }

    static std::string format(const Tutorial& t) {
        std::string out = "RECOMMENDED OBJECTS\n";
        for (const auto& item : t.objects) out += "- " + item + "\n";

        out += "\nCOLOR PALETTE\n";
        for (const auto& item : t.colors) out += "- " + item + "\n";

        out += "\nDECORATION LAYERS\n";
        for (const auto& item : t.layers) out += "- " + item + "\n";

        out += "\nBUILDING STEPS\n";
        for (size_t i = 0; i < t.steps.size(); ++i) {
            out += std::to_string(i + 1) + ". " + t.steps[i] + "\n";
        }

        out += "\nOffline guide: suggestions are generated from built-in theme rules.";
        return out;
    }
}

class DecoAITutorialPopup : public geode::Popup {
protected:
    bool init(std::string content) {
        if (!Popup::init(340.f, 280.f)) return false;
        this->setTitle("DECO AI Tutorial");

        auto scroll = ScrollLayer::create({300.f, 205.f});
        if (!scroll) return false;
        scroll->setPosition({170.f, 132.f});
        m_mainLayer->addChild(scroll);

        auto area = SimpleTextArea::create(content, "chatFont.fnt", 0.48f, 280.f);
        if (!area) return false;

        const float contentHeight = std::max(205.f, area->getContentSize().height + 24.f);
        scroll->m_contentLayer->setContentSize({300.f, contentHeight});
        area->setAnchorPoint({0.5f, 1.f});
        area->setPosition({150.f, contentHeight - 12.f});
        scroll->m_contentLayer->addChild(area);

        return true;
    }

public:
    static DecoAITutorialPopup* create(std::string content) {
        auto ret = new DecoAITutorialPopup();
        if (ret && ret->init(std::move(content))) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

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
        if (!m_difficultyLabel) return;
        m_difficulty = (m_difficulty + 1) % 3;
        const auto label = std::string("Difficulty: ") + difficultyName();
        m_difficultyLabel->setString(label.c_str());
    }

    void onGenerate(CCObject*) {
        if (!m_prompt) return;

        const std::string prompt = DecoAI::trim(m_prompt->getString());
        if (prompt.empty()) {
            FLAlertLayer::create("DECO AI", "Enter a decoration idea first.", "OK")->show();
            return;
        }
        if (prompt.size() > DecoAI::MAX_PROMPT_LENGTH) {
            FLAlertLayer::create("DECO AI", "Please keep your idea under 100 characters.", "OK")->show();
            return;
        }

        const auto tutorial = DecoAI::generate(
            prompt, static_cast<DecoAI::Difficulty>(m_difficulty)
        );
        auto result = DecoAITutorialPopup::create(DecoAI::format(tutorial));
        if (result) result->show();
        else FLAlertLayer::create("DECO AI", "The tutorial window could not be created.", "OK")->show();
    }

    bool init() {
        if (!Popup::init(340.f, 260.f)) return false;
        this->setTitle("DECO AI");

        auto subtitle = CCLabelBMFont::create("OFFLINE DECORATION TUTOR", "bigFont.fnt");
        if (!subtitle) return false;
        subtitle->setScale(0.38f);
        subtitle->setPosition({170.f, 205.f});
        m_mainLayer->addChild(subtitle);

        auto promptLabel = CCLabelBMFont::create("DESCRIBE YOUR DECORATION", "bigFont.fnt");
        if (!promptLabel) return false;
        promptLabel->setScale(0.42f);
        promptLabel->setPosition({170.f, 170.f});
        m_mainLayer->addChild(promptLabel);

        m_prompt = TextInput::create(290.f, "Example: purple futuristic city...", "chatFont.fnt");
        if (!m_prompt) return false;
        m_prompt->setMaxCharCount(DecoAI::MAX_PROMPT_LENGTH);
        m_prompt->setPosition({170.f, 130.f});
        m_mainLayer->addChild(m_prompt);

        m_difficultyLabel = CCLabelBMFont::create("Difficulty: Beginner", "bigFont.fnt");
        if (!m_difficultyLabel) return false;
        m_difficultyLabel->setScale(0.48f);
        m_difficultyLabel->setPosition({170.f, 92.f});
        m_mainLayer->addChild(m_difficultyLabel);

        auto difficultyLabel = CCLabelBMFont::create("CHANGE DIFFICULTY", "bigFont.fnt");
        if (!difficultyLabel) return false;
        difficultyLabel->setScale(0.43f);
        auto difficultyButton = CCMenuItemSpriteExtra::create(
            difficultyLabel, this, menu_selector(DecoAIPopup::onDifficulty)
        );
        if (!difficultyButton) return false;
        auto difficultyMenu = CCMenu::create();
        if (!difficultyMenu) return false;
        difficultyMenu->addChild(difficultyButton);
        difficultyMenu->setPosition({170.f, 58.f});
        m_mainLayer->addChild(difficultyMenu);

        auto generateLabel = CCLabelBMFont::create("GENERATE TUTORIAL", "bigFont.fnt");
        if (!generateLabel) return false;
        generateLabel->setScale(0.52f);
        auto generateButton = CCMenuItemSpriteExtra::create(
            generateLabel, this, menu_selector(DecoAIPopup::onGenerate)
        );
        if (!generateButton) return false;
        auto generateMenu = CCMenu::create();
        if (!generateMenu) return false;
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

void openDecoAI() {
    auto popup = DecoAIPopup::create();
    if (popup) popup->show();
    else FLAlertLayer::create("DECO AI", "The DECO AI window could not be opened.", "OK")->show();
}

class $modify(DecoAIMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto menu = this->getChildByID("bottom-menu");
        if (menu) {
            auto sprite = CCSprite::createWithSpriteFrameName("GJ_likeBtn_001.png");
            if (sprite) {
                auto button = CCMenuItemSpriteExtra::create(
                    sprite, this, menu_selector(DecoAIMenuLayer::onOpenDecoAI)
                );
                if (button) {
                    button->setID("deco-ai-button"_spr);
                    menu->addChild(button);
                    menu->updateLayout();
                }
            }
        }
        return true;
    }

    void onOpenDecoAI(CCObject*) {
        auto popup = DecoAIPopup::create();
        if (popup) popup->show();
        else FLAlertLayer::create("DECO AI", "The DECO AI window could not be opened.", "OK")->show();
    }
};
