#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextArea.hpp>
#include <Geode/ui/TextInput.hpp>
#include <alphalaneous.editortab_api/API.hpp>

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace DecoAI {
    constexpr size_t MAX_PROMPT_LENGTH = 100;

    enum class Difficulty { Beginner = 0, Intermediate = 1, Advanced = 2 };

    struct Step {
        std::string title;
        std::string object;
        std::string color;
        std::string placement;
        std::string instruction;
        ccColor4B swatch;
    };

    struct Tutorial {
        std::string theme;
        std::vector<std::string> palette;
        std::vector<Step> steps;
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

    static Tutorial generate(const std::string& prompt, Difficulty difficulty) {
        const auto p = lower(prompt);
        const bool tech = p.find("tech") != std::string::npos || p.find("cyber") != std::string::npos || p.find("neon") != std::string::npos;
        const bool nature = p.find("forest") != std::string::npos || p.find("nature") != std::string::npos || p.find("plant") != std::string::npos;
        const bool fire = p.find("fire") != std::string::npos || p.find("lava") != std::string::npos;
        const bool purple = p.find("purple") != std::string::npos;
        const bool glow = p.find("glow") != std::string::npos || tech;

        Tutorial t;
        std::string mainColor;
        std::string accentColor;
        std::string highlightColor;
        ccColor4B mainSwatch;
        ccColor4B accentSwatch;
        ccColor4B highlightSwatch;

        if (tech) {
            t.theme = "NEON CITY";
            t.palette = {"#100D20 - deep background", "#5725A8 - main purple", "#A45CFF - neon accent", "#E5D5FF - highlights"};
            mainColor = "#5725A8"; accentColor = "#A45CFF"; highlightColor = "#E5D5FF";
            mainSwatch = {87, 37, 168, 255}; accentSwatch = {164, 92, 255, 255}; highlightSwatch = {229, 213, 255, 255};
        } else if (nature) {
            t.theme = "FOREST";
            t.palette = {"#10251C - deep green", "#286B45 - forest green", "#79B77B - light green", "#D2E8B5 - highlights"};
            mainColor = "#286B45"; accentColor = "#79B77B"; highlightColor = "#D2E8B5";
            mainSwatch = {40, 107, 69, 255}; accentSwatch = {121, 183, 123, 255}; highlightSwatch = {210, 232, 181, 255};
        } else if (fire) {
            t.theme = "LAVA";
            t.palette = {"#240D0B - dark red", "#9C2515 - deep orange", "#FF6A20 - bright orange", "#FFD36A - hot highlights"};
            mainColor = "#9C2515"; accentColor = "#FF6A20"; highlightColor = "#FFD36A";
            mainSwatch = {156, 37, 21, 255}; accentSwatch = {255, 106, 32, 255}; highlightSwatch = {255, 211, 106, 255};
        } else if (purple) {
            t.theme = "PURPLE";
            t.palette = {"#160D29 - dark purple", "#51258A - main purple", "#A45CFF - bright purple", "#E8D7FF - highlights"};
            mainColor = "#51258A"; accentColor = "#A45CFF"; highlightColor = "#E8D7FF";
            mainSwatch = {81, 37, 138, 255}; accentSwatch = {164, 92, 255, 255}; highlightSwatch = {232, 215, 255, 255};
        } else {
            t.theme = "CLASSIC CONTRAST";
            t.palette = {"#171727 - dark base", "#394A75 - secondary", "#779BCE - highlights", "#FFFFFF - details"};
            mainColor = "#394A75"; accentColor = "#779BCE"; highlightColor = "#FFFFFF";
            mainSwatch = {57, 74, 117, 255}; accentSwatch = {119, 155, 206, 255}; highlightSwatch = {255, 255, 255, 255};
        }

        t.steps.push_back({
            "1. Build the main shape", "Basic block (Geometry Dash object ID 1)", mainColor,
            "Place blocks to form the main silhouette; keep the shape readable.",
            "Use the basic block for the large structure. Leave gaps for details instead of filling every space.",
            mainSwatch
        });
        t.steps.push_back({
            "2. Add the backing layer", "Basic block (object ID 1), darker tint", t.palette.front(),
            "Place behind the main shape and offset it slightly.",
            "Duplicate the silhouette with a darker color behind it to create depth. Keep this layer visually quiet.",
            {30, 24, 45, 255}
        });
        t.steps.push_back({
            "3. Add theme decorations", "Decoration sprite: d_spikes_01_001.png", accentColor,
            "Place around the outside edges and near corners of the structure.",
            "Use a small number of matching decoration pieces. Rotate or space them to follow the shape.",
            accentSwatch
        });
        t.steps.push_back({
            "4. Add the highlight", "Small block detail (object ID 1)", highlightColor,
            "Place on selected corners and edges facing the focal point.",
            "Use the brightest palette color on only a few small details so the important parts stand out.",
            highlightSwatch
        });

        if (glow) {
            t.steps.push_back({
                "5. Add controlled lighting", "Glow decoration from the Decoration tab", accentColor,
                "Place behind the structure; keep the glow centered on the focal area.",
                "Put glow behind the blocks, not over the whole design. Reduce its strength if it hides the outline.",
                accentSwatch
            });
        } else {
            t.steps.push_back({
                "5. Add depth details", "Small block details (object ID 1)", accentColor,
                "Place inside the structure with consistent spacing.",
                "Repeat a simple detail pattern. Vary its size or spacing slightly, but keep the rhythm consistent.",
                accentSwatch
            });
        }

        if (difficulty == Difficulty::Intermediate || difficulty == Difficulty::Advanced) {
            t.steps.push_back({
                "6. Add a second detail pass", "Decoration sprite: d_spikes_01_001.png", highlightColor,
                "Place beside the first decoration layer, not directly on top of it.",
                "Add a few secondary details to connect empty areas. Avoid covering the main silhouette.",
                highlightSwatch
            });
        }
        if (difficulty == Difficulty::Advanced) {
            t.steps.push_back({
                "7. Final contrast pass", "Basic block and decoration details", mainColor,
                "Check the whole section at normal gameplay zoom.",
                "Remove details that compete with the focal point. Keep a clear dark-to-bright visual path.",
                mainSwatch
            });
        }

        return t;
    }
}

class DecoAITutorialPopup : public geode::Popup {
protected:
    bool init(const DecoAI::Tutorial& tutorial, const std::string& selectionInfo) {
        if (!Popup::init(340.f, 290.f)) return false;
        setTitle("DECO AI - BUILD GUIDE");

        auto heading = CCLabelBMFont::create(tutorial.theme.c_str(), "bigFont.fnt");
        if (heading) {
            heading->setScale(0.48f);
            heading->setPosition({170.f, 244.f});
            m_mainLayer->addChild(heading);
        }

        auto note = CCLabelBMFont::create("SCHEMATIC PREVIEW - HIGHLIGHT = PLACEMENT TARGET", "chatFont.fnt");
        if (note) {
            note->setScale(0.42f);
            note->setPosition({170.f, 224.f});
            note->setColor({190, 170, 255});
            m_mainLayer->addChild(note);
        }

        if (!selectionInfo.empty()) {
            auto selection = SimpleTextArea::create(selectionInfo, "chatFont.fnt", 0.38f, 280.f);
            if (selection) {
                selection->setAnchorPoint({0.5f, 0.5f});
                selection->setPosition({170.f, 197.f});
                m_mainLayer->addChild(selection);
            }
        }

        auto scroll = ScrollLayer::create({300.f, 158.f});
        if (!scroll) return false;
        scroll->setPosition({170.f, 108.f});
        m_mainLayer->addChild(scroll);

        const float cardHeight = 112.f;
        const float gap = 7.f;
        const float contentHeight = 16.f + tutorial.steps.size() * (cardHeight + gap) + 70.f + 96.f;
        scroll->m_contentLayer->setContentSize({300.f, contentHeight});

        float y = contentHeight - cardHeight - 8.f;
        for (size_t i = 0; i < tutorial.steps.size(); ++i) {
            const auto& step = tutorial.steps[i];
            auto card = CCLayerColor::create({23, 21, 38, 255}, 286.f, cardHeight);
            if (!card) continue;
            card->setAnchorPoint({0.f, 0.f});
            card->setPosition({7.f, y});
            scroll->m_contentLayer->addChild(card);

            auto preview = CCLayerColor::create({12, 11, 24, 255}, 76.f, 82.f);
            if (preview) {
                preview->setAnchorPoint({0.f, 0.f});
                preview->setPosition({8.f, 15.f});
                card->addChild(preview);

                auto back = CCLayerColor::create({42, 35, 65, 255}, 52.f, 46.f);
                if (back) {
                    back->setAnchorPoint({0.f, 0.f});
                    back->setPosition({12.f, 18.f});
                    preview->addChild(back);
                }

                auto outline = CCLayerColor::create(step.swatch, 31.f, 31.f);
                if (outline) {
                    outline->setAnchorPoint({0.f, 0.f});
                    outline->setPosition({21.f, 26.f});
                    preview->addChild(outline);
                }

                auto block = CCLayerColor::create({20, 17, 32, 255}, 23.f, 23.f);
                if (block) {
                    block->setAnchorPoint({0.f, 0.f});
                    block->setPosition({25.f, 30.f});
                    preview->addChild(block);
                }

                auto detailA = CCLayerColor::create(step.swatch, 13.f, 13.f);
                if (detailA) {
                    detailA->setAnchorPoint({0.f, 0.f});
                    detailA->setPosition({8.f, 7.f});
                    preview->addChild(detailA);
                }
                auto detailB = CCLayerColor::create(step.swatch, 13.f, 13.f);
                if (detailB) {
                    detailB->setAnchorPoint({0.f, 0.f});
                    detailB->setPosition({55.f, 7.f});
                    preview->addChild(detailB);
                }

                const CCPoint targetPositions[] = {
                    {55.f, 58.f}, {8.f, 58.f}, {55.f, 7.f}, {8.f, 7.f},
                    {33.f, 58.f}, {33.f, 7.f}, {55.f, 33.f}
                };
                auto marker = CCLayerColor::create({255, 255, 255, 255}, 8.f, 8.f);
                if (marker) {
                    marker->setAnchorPoint({0.f, 0.f});
                    marker->setPosition(targetPositions[i % 7]);
                    preview->addChild(marker);
                }
            }

            auto title = CCLabelBMFont::create(step.title.c_str(), "bigFont.fnt");
            if (title) {
                title->setScale(0.36f);
                title->setAnchorPoint({0.f, 0.5f});
                title->setPosition({92.f, 94.f});
                card->addChild(title);
            }

            const std::string details = "Object: " + step.object +
                "\nColor: " + step.color +
                "\nPlace: " + step.placement +
                "\n" + step.instruction;
            auto body = SimpleTextArea::create(details, "chatFont.fnt", 0.40f, 182.f);
            if (body) {
                body->setAnchorPoint({0.f, 1.f});
                body->setPosition({92.f, 82.f});
                card->addChild(body);
            }

            y -= cardHeight + gap;
        }

        auto paletteCard = CCLayerColor::create({23, 21, 38, 255}, 286.f, 58.f);
        if (paletteCard) {
            paletteCard->setAnchorPoint({0.f, 0.f});
            paletteCard->setPosition({7.f, 103.f});
            scroll->m_contentLayer->addChild(paletteCard);

            auto paletteTitle = CCLabelBMFont::create("COLOR PALETTE", "bigFont.fnt");
            if (paletteTitle) {
                paletteTitle->setScale(0.34f);
                paletteTitle->setAnchorPoint({0.f, 0.5f});
                paletteTitle->setPosition({10.f, 43.f});
                paletteCard->addChild(paletteTitle);
            }

            std::string paletteDetails;
            for (const auto& color : tutorial.palette) {
                if (!paletteDetails.empty()) paletteDetails += "\n";
                paletteDetails += color;
            }
            auto paletteText = SimpleTextArea::create(paletteDetails, "chatFont.fnt", 0.36f, 250.f);
            if (paletteText) {
                paletteText->setAnchorPoint({0.f, 1.f});
                paletteText->setPosition({10.f, 35.f});
                paletteCard->addChild(paletteText);
            }
        }

        auto finishedCard = CCLayerColor::create({23, 21, 38, 255}, 286.f, 88.f);
        if (finishedCard) {
            finishedCard->setAnchorPoint({0.f, 0.f});
            finishedCard->setPosition({7.f, 8.f});
            scroll->m_contentLayer->addChild(finishedCard);

            auto finishedTitle = CCLabelBMFont::create("FINISHED SECTION PREVIEW", "bigFont.fnt");
            if (finishedTitle) {
                finishedTitle->setScale(0.34f);
                finishedTitle->setAnchorPoint({0.f, 0.5f});
                finishedTitle->setPosition({10.f, 73.f});
                finishedCard->addChild(finishedTitle);
            }

            auto scene = CCLayerColor::create({12, 11, 24, 255}, 264.f, 54.f);
            if (scene) {
                scene->setAnchorPoint({0.f, 0.f});
                scene->setPosition({11.f, 9.f});
                finishedCard->addChild(scene);

                const auto baseColor = tutorial.steps.empty() ? ccColor4B{81, 37, 138, 255} : tutorial.steps[0].swatch;
                const auto detailColor = tutorial.steps.size() > 2 ? tutorial.steps[2].swatch : baseColor;
                const auto lightColor = tutorial.steps.size() > 3 ? tutorial.steps[3].swatch : detailColor;

                auto backing = CCLayerColor::create({40, 32, 58, 255}, 104.f, 35.f);
                if (backing) {
                    backing->setAnchorPoint({0.f, 0.f});
                    backing->setPosition({15.f, 9.f});
                    scene->addChild(backing);
                }

                auto structure = CCLayerColor::create(baseColor, 88.f, 25.f);
                if (structure) {
                    structure->setAnchorPoint({0.f, 0.f});
                    structure->setPosition({22.f, 14.f});
                    scene->addChild(structure);
                }

                auto detail = CCLayerColor::create(detailColor, 18.f, 18.f);
                if (detail) {
                    detail->setAnchorPoint({0.f, 0.f});
                    detail->setPosition({126.f, 23.f});
                    scene->addChild(detail);
                }

                auto highlight = CCLayerColor::create(lightColor, 9.f, 9.f);
                if (highlight) {
                    highlight->setAnchorPoint({0.f, 0.f});
                    highlight->setPosition({153.f, 35.f});
                    scene->addChild(highlight);
                }

                auto lowerLine = CCLayerColor::create(detailColor, 220.f, 3.f);
                if (lowerLine) {
                    lowerLine->setAnchorPoint({0.f, 0.f});
                    lowerLine->setPosition({20.f, 5.f});
                    scene->addChild(lowerLine);
                }
            }
        }

        return true;
    }

public:
    static DecoAITutorialPopup* create(const DecoAI::Tutorial& tutorial, const std::string& selectionInfo) {
        auto ret = new DecoAITutorialPopup();
        if (ret && ret->init(tutorial, selectionInfo)) {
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
    CCSprite* m_difficultySprite = nullptr;
    CCLabelBMFont* m_templateLabel = nullptr;
    std::string m_templatePrompt;
    std::string m_selectionInfo;
    int m_difficulty = 0;

    const char* difficultyName() const {
        if (m_difficulty == 1) return "HARD";
        if (m_difficulty == 2) return "INSANE";
        return "EASY";
    }

    const char* difficultyFrame() const {
        if (m_difficulty == 1) return "diffIcon_03_btn_001.png";
        if (m_difficulty == 2) return "diffIcon_05_btn_001.png";
        return "diffIcon_01_btn_001.png";
    }

    void updateDifficultyFace() {
        if (m_difficultySprite) {
            auto frame = CCSpriteFrameCache::sharedSpriteFrameCache()->spriteFrameByName(difficultyFrame());
            if (frame) m_difficultySprite->setDisplayFrame(frame);
        }
        if (m_difficultyLabel) m_difficultyLabel->setString(difficultyName());
    }

    void onDifficulty(CCObject*) {
        m_difficulty = (m_difficulty + 1) % 3;
        updateDifficultyFace();
    }

    void setTemplate(const std::string& prompt, const char* label) {
        m_templatePrompt = prompt;
        if (m_templateLabel) {
            const auto text = std::string("TEMPLATE: ") + label;
            m_templateLabel->setString(text.c_str());
        }
    }

    void onNeonTemplate(CCObject*) { setTemplate("purple neon cyber city", "NEON CITY"); }
    void onForestTemplate(CCObject*) { setTemplate("forest nature scene", "FOREST"); }
    void onLavaTemplate(CCObject*) { setTemplate("orange lava fire scene", "LAVA"); }

    void onGenerate(CCObject*) {
        if (!m_prompt) return;
        std::string prompt = DecoAI::trim(m_prompt->getString());
        if (prompt.empty()) prompt = m_templatePrompt;
        if (prompt.empty()) {
            FLAlertLayer::create("DECO AI", "Describe an idea or choose a built-in template first.", "OK")->show();
            return;
        }
        if (prompt.size() > DecoAI::MAX_PROMPT_LENGTH) {
            FLAlertLayer::create("DECO AI", "Please keep your idea under 100 characters.", "OK")->show();
            return;
        }

        const auto tutorial = DecoAI::generate(prompt, static_cast<DecoAI::Difficulty>(m_difficulty));
        auto result = DecoAITutorialPopup::create(tutorial, m_selectionInfo);
        if (result) result->show();
        else FLAlertLayer::create("DECO AI", "The guide window could not be created.", "OK")->show();
    }

    bool init(const std::string& selectionInfo) {
        if (!Popup::init(340.f, 300.f)) return false;
        setTitle("DECO AI");

        m_selectionInfo = selectionInfo;

        auto subtitle = CCLabelBMFont::create("OFFLINE DECORATION GUIDE", "bigFont.fnt");
        if (!subtitle) return false;
        subtitle->setScale(0.40f);
        subtitle->setPosition({170.f, 255.f});
        m_mainLayer->addChild(subtitle);

        if (!m_selectionInfo.empty()) {
            const bool hasSelection = m_selectionInfo.find("No objects selected") == std::string::npos;
            auto selected = CCLabelBMFont::create(
                hasSelection ? "EDITOR SELECTION READY" : "NO OBJECTS SELECTED",
                "chatFont.fnt"
            );
            if (selected) {
                selected->setScale(0.40f);
                selected->setPosition({170.f, 235.f});
                selected->setColor({180, 160, 255});
                m_mainLayer->addChild(selected);
            }
        }

        auto promptLabel = CCLabelBMFont::create("DESCRIBE YOUR DECORATION", "bigFont.fnt");
        if (!promptLabel) return false;
        promptLabel->setScale(0.40f);
        promptLabel->setPosition({170.f, 210.f});
        m_mainLayer->addChild(promptLabel);

        m_prompt = TextInput::create(290.f, "Example: purple futuristic city...", "chatFont.fnt");
        if (!m_prompt) return false;
        m_prompt->setMaxCharCount(DecoAI::MAX_PROMPT_LENGTH);
        m_prompt->setPosition({170.f, 180.f});
        m_mainLayer->addChild(m_prompt);

        m_templateLabel = CCLabelBMFont::create("CHOOSE A VISUAL TEMPLATE", "chatFont.fnt");
        if (m_templateLabel) {
            m_templateLabel->setScale(0.42f);
            m_templateLabel->setPosition({170.f, 148.f});
            m_mainLayer->addChild(m_templateLabel);
        }

        const ccColor4B templateColors[3] = {
            {111, 52, 190, 255}, {53, 128, 76, 255}, {205, 70, 25, 255}
        };
        const char* templateNames[3] = {"NEON", "FOREST", "LAVA"};
        for (int i = 0; i < 3; ++i) {
            auto preview = CCLayerColor::create({16, 13, 29, 255}, 44.f, 28.f);
            if (preview) {
                preview->setPosition({58.f + i * 107.f, 110.f});
                m_mainLayer->addChild(preview);
                auto mainShape = CCLayerColor::create(templateColors[i], 25.f, 15.f);
                if (mainShape) {
                    mainShape->setPosition({5.f, 5.f});
                    preview->addChild(mainShape);
                }
                auto accent = CCLayerColor::create({232, 216, 255, 255}, 7.f, 7.f);
                if (accent) {
                    accent->setPosition({32.f, 16.f});
                    preview->addChild(accent);
                }
                auto baseLine = CCLayerColor::create(templateColors[i], 36.f, 3.f);
                if (baseLine) {
                    baseLine->setPosition({4.f, 2.f});
                    preview->addChild(baseLine);
                }
            }
        }

        auto templateMenu = CCMenu::create();
        if (!templateMenu) return false;
        auto neonLabel = CCLabelBMFont::create(templateNames[0], "bigFont.fnt");
        auto forestLabel = CCLabelBMFont::create(templateNames[1], "bigFont.fnt");
        auto lavaLabel = CCLabelBMFont::create(templateNames[2], "bigFont.fnt");
        if (!neonLabel || !forestLabel || !lavaLabel) return false;
        neonLabel->setScale(0.42f); forestLabel->setScale(0.42f); lavaLabel->setScale(0.42f);
        auto neon = CCMenuItemSpriteExtra::create(neonLabel, this, menu_selector(DecoAIPopup::onNeonTemplate));
        auto forest = CCMenuItemSpriteExtra::create(forestLabel, this, menu_selector(DecoAIPopup::onForestTemplate));
        auto lava = CCMenuItemSpriteExtra::create(lavaLabel, this, menu_selector(DecoAIPopup::onLavaTemplate));
        if (!neon || !forest || !lava) return false;
        neon->setPosition({-107.f, 0.f}); forest->setPosition({0.f, 0.f}); lava->setPosition({107.f, 0.f});
        templateMenu->addChild(neon); templateMenu->addChild(forest); templateMenu->addChild(lava);
        templateMenu->setPosition({170.f, 96.f});
        m_mainLayer->addChild(templateMenu);

        auto difficultyMenu = CCMenu::create();
        if (!difficultyMenu) return false;
        m_difficultySprite = CCSprite::createWithSpriteFrameName(difficultyFrame());
        if (!m_difficultySprite) m_difficultySprite = CCSprite::createWithSpriteFrameName("difficulty_01_btn_001.png");
        if (!m_difficultySprite) return false;
        m_difficultySprite->setScale(0.78f);
        auto difficultyButton = CCMenuItemSpriteExtra::create(
            m_difficultySprite, this, menu_selector(DecoAIPopup::onDifficulty)
        );
        if (!difficultyButton) return false;
        difficultyMenu->addChild(difficultyButton);
        difficultyMenu->setPosition({170.f, 58.f});
        m_mainLayer->addChild(difficultyMenu);

        m_difficultyLabel = CCLabelBMFont::create("EASY", "bigFont.fnt");
        if (!m_difficultyLabel) return false;
        m_difficultyLabel->setScale(0.38f);
        m_difficultyLabel->setPosition({170.f, 34.f});
        m_mainLayer->addChild(m_difficultyLabel);

        auto generateLabel = CCLabelBMFont::create("GENERATE VISUAL GUIDE", "bigFont.fnt");
        if (!generateLabel) return false;
        generateLabel->setScale(0.48f);
        auto generateButton = CCMenuItemSpriteExtra::create(
            generateLabel, this, menu_selector(DecoAIPopup::onGenerate)
        );
        if (!generateButton) return false;
        auto generateMenu = CCMenu::create();
        if (!generateMenu) return false;
        generateMenu->addChild(generateButton);
        generateMenu->setPosition({170.f, 10.f});
        m_mainLayer->addChild(generateMenu);

        return true;
    }

public:
    static DecoAIPopup* create(const std::string& selectionInfo = "") {
        auto ret = new DecoAIPopup();
        if (ret && ret->init(selectionInfo)) {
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

void openDecoAIFromEditor(EditorUI* editor) {
    std::string selectionInfo;
    auto selected = editor ? editor->getSelectedObjects() : nullptr;
    const unsigned int count = selected ? selected->count() : 0;

    if (count == 0) {
        selectionInfo = "No objects selected yet. Select objects in the editor, then press USE SELECTION.";
    } else {
        selectionInfo = std::to_string(count) + " selected object(s): ";
        const unsigned int shown = std::min(count, 12u);
        for (unsigned int i = 0; i < shown; ++i) {
            auto object = static_cast<GameObject*>(selected->objectAtIndex(i));
            if (!object) continue;
            if (i) selectionInfo += ", ";
            selectionInfo += "ID " + std::to_string(object->m_objectID) +
                " @ (" + std::to_string(static_cast<int>(object->getPositionX())) +
                ", " + std::to_string(static_cast<int>(object->getPositionY())) + ")";
        }
        if (count > shown) selectionInfo += ", ...";
    }

    auto popup = DecoAIPopup::create(selectionInfo);
    if (popup) popup->show();
    else FLAlertLayer::create("DECO AI", "The selection guide could not be opened.", "OK")->show();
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
    void onOpenDecoAI(CCObject*) { openDecoAI(); }
};

static EditorUI* g_decoAIEditor = nullptr;

class $modify(DecoAIEditorUI, EditorUI) {
    static void onModify(auto& self) {
        // The API sends this event only after its vanilla Build tabs and modes exist.
        static auto listener = alpha::editor_tabs::AllTabsInitializedEvent().listen([] {
            if (g_decoAIEditor) {
                static_cast<DecoAIEditorUI*>(g_decoAIEditor)->addDecoAITab();
            }
        });
        (void) listener;
        (void) self;
    }

    bool init(LevelEditorLayer* layer) {
        g_decoAIEditor = this;
        return EditorUI::init(layer);
    }

    void addDecoAITab() {
        auto buildMode = alpha::editor_tabs::getMode(alpha::editor_tabs::Build);
        if (!buildMode) {
            log::warn("DECO AI: Editor Tab API Build mode was unavailable after tab initialization");
            return;
        }

        if (buildMode->getTab("cheez.gd.decoai/editor-tab")) return;

        auto tab = alpha::editor_tabs::EditorTab::create();
        if (!tab) {
            log::warn("DECO AI: could not create editor tab");
            return;
        }
        tab->setItemless(true);

        auto title = CCLabelBMFont::create("DECO AI", "bigFont.fnt");
        if (title) {
            title->setScale(0.42f);
            title->setPosition({90.f, 104.f});
            tab->addChild(title);
        }

        auto selectLabel = CCLabelBMFont::create("SELECT OBJECTS", "bigFont.fnt");
        if (selectLabel) {
            selectLabel->setScale(0.43f);
            auto selectButton = CCMenuItemSpriteExtra::create(
                selectLabel, this, menu_selector(DecoAIEditorUI::onSelectObjects)
            );
            if (selectButton) {
                auto menu = CCMenu::create();
                if (menu) {
                    menu->addChild(selectButton);
                    menu->setPosition({90.f, 66.f});
                    tab->addChild(menu);
                }
            }
        }

        auto useLabel = CCLabelBMFont::create("USE SELECTION", "bigFont.fnt");
        if (useLabel) {
            useLabel->setScale(0.43f);
            auto useButton = CCMenuItemSpriteExtra::create(
                useLabel, this, menu_selector(DecoAIEditorUI::onUseSelection)
            );
            if (useButton) {
                auto menu = CCMenu::create();
                if (menu) {
                    menu->addChild(useButton);
                    menu->setPosition({90.f, 30.f});
                    tab->addChild(menu);
                }
            }
        }

        auto icon = CCLabelBMFont::create("AI", "bigFont.fnt");
        if (!icon) return;
        // Native Build tabs use priorities 0-13; 14 places DECO AI beside the final custom tab.
        buildMode->createTab("cheez.gd.decoai/editor-tab", tab, icon, 14);
    }

    void onSelectObjects(CCObject*) {
        FLAlertLayer::create(
            "DECO AI - SELECT",
            "Tap objects or drag-select a section using Geometry Dash's normal editor selection. Then return to this tab and press USE SELECTION.",
            "OK"
        )->show();
    }

    void onUseSelection(CCObject*) {
        openDecoAIFromEditor(this);
    }
};
