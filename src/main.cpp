#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <random>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr size_t kMaxPlacements = 240;
    constexpr std::array<int, 8> kDecorationObjectIDs = {
        939, 1020, 1021, 1764, 1765, 1766, 1767, 1
    };

    enum class Style { Auto, Neon, Nature, Lava, Cosmic, Ice };
    enum class Template { Amethyst, Tech, Teal, Classic, Inferno, Arctic, Organic, Monochrome };
    enum class Agent { Architect, Artist, Detailer };
    static Style g_style = Style::Auto;
    static Template g_template = Template::Amethyst;
    static int g_density = 1;
    static Agent g_agent = Agent::Architect;
    static CCLabelBMFont* g_agentLabel = nullptr;
    static CCLabelBMFont* g_styleLabel = nullptr;
    static CCLabelBMFont* g_templateLabel = nullptr;
    static CCLabelBMFont* g_densityLabel = nullptr;
    static std::vector<Ref<GameObject>> g_lastBatch;

    struct Bounds {
        float minX = 0.f;
        float maxX = 0.f;
        float minY = 0.f;
        float maxY = 0.f;
    };

    struct Palette {
        ccColor3B colors[4];
    };

    static const char* styleName() {
        switch (g_style) {
            case Style::Neon: return "NEON";
            case Style::Nature: return "NATURE";
            case Style::Lava: return "LAVA";
            case Style::Cosmic: return "COSMIC";
            case Style::Ice: return "ICE";
            default: return "AUTO";
        }
    }

    static const char* templateName() {
        switch (g_template) {
            case Template::Tech: return "TECH GRID";
            case Template::Teal: return "TEAL CORE";
            case Template::Classic: return "CLASSIC";
            case Template::Inferno: return "INFERNO";
            case Template::Arctic: return "ARCTIC";
            case Template::Organic: return "ORGANIC";
            case Template::Monochrome: return "MONOCHROME";
            default: return "AMETHYST";
        }
    }

    static const char* densityName() {
        return g_density == 0 ? "LOW" : g_density == 2 ? "HIGH" : "MED";
    }

    static const char* agentName() {
        switch (g_agent) {
            case Agent::Artist: return "ARTIST";
            case Agent::Detailer: return "DETAILER";
            default: return "ARCHITECT";
        }
    }

    static Palette stylePalette() {
        switch (g_style) {
            case Style::Neon:
                return Palette{{ ccColor3B{18, 12, 42}, ccColor3B{117, 45, 220}, ccColor3B{35, 220, 255}, ccColor3B{245, 80, 210} }};
            case Style::Nature:
                return Palette{{ ccColor3B{13, 35, 29}, ccColor3B{45, 130, 85}, ccColor3B{135, 220, 120}, ccColor3B{225, 190, 95} }};
            case Style::Lava:
                return Palette{{ ccColor3B{42, 13, 12}, ccColor3B{170, 43, 20}, ccColor3B{255, 115, 35}, ccColor3B{255, 205, 85} }};
            case Style::Cosmic:
                return Palette{{ ccColor3B{15, 17, 48}, ccColor3B{65, 65, 175}, ccColor3B{155, 100, 235}, ccColor3B{90, 210, 255} }};
            case Style::Ice:
                return Palette{{ ccColor3B{15, 39, 58}, ccColor3B{65, 145, 190}, ccColor3B{150, 225, 255}, ccColor3B{225, 250, 255} }};
            default:
                return Palette{{ ccColor3B{19, 12, 39}, ccColor3B{77, 35, 145}, ccColor3B{157, 82, 245}, ccColor3B{70, 210, 255} }};
        }
    }

    static bool selectionBounds(EditorUI* editor, Bounds& out, size_t& count) {
        if (!editor) return false;
        auto selected = editor->getSelectedObjects();
        count = selected ? selected->count() : 0;
        if (!count) return false;

        bool first = true;
        for (unsigned int i = 0; i < count; ++i) {
            auto object = typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
            if (!object) continue;
            auto p = object->getPosition();
            if (first) {
                out = { p.x, p.x, p.y, p.y };
                first = false;
            } else {
                out.minX = std::min(out.minX, p.x);
                out.maxX = std::max(out.maxX, p.x);
                out.minY = std::min(out.minY, p.y);
                out.maxY = std::max(out.maxY, p.y);
            }
        }
        if (first) return false;
        // A vertical or horizontal selection can have a zero-width/height AABB.
        // Expand only that axis so the Worker accepts narrow selected sections.
        if (out.maxX - out.minX < 1.f) {
            out.minX -= 50.f;
            out.maxX += 50.f;
        }
        if (out.maxY - out.minY < 1.f) {
            out.minY -= 50.f;
            out.maxY += 50.f;
        }
        return true;
    }

    static void removeLastBatch(EditorUI* editor) {
        if (!editor || !editor->m_editorLayer) return;
        auto layer = editor->m_editorLayer;
        for (auto& object : g_lastBatch) {
            if (object && object->getParent()) {
                layer->removeObject(object.data(), true);
            }
        }
        g_lastBatch.clear();
    }

    static void addDecoration(
        EditorUI* editor,
        int objectID,
        float x,
        float y,
        float scaleX,
        float scaleY,
        float rotation,
        ccColor3B color
    ) {
        if (!editor || !editor->m_editorLayer || g_lastBatch.size() >= kMaxPlacements) return;
        auto object = editor->m_editorLayer->createObject(objectID, { x, y }, true);
        if (!object) return;

        object->m_isNoTouch = true;
        object->setRotation(rotation);
        object->updateCustomScaleX(scaleX);
        object->updateCustomScaleY(scaleY);
        object->setObjectColor(color);
        g_lastBatch.emplace_back(object);
    }

    static matjson::Value makeAIRequest(Bounds const& bounds, CCArray* selected) {
        auto objects = matjson::Value::array();
        if (selected) {
            const auto count = std::min<unsigned int>(selected->count(), 180);
            for (unsigned int i = 0; i < count; ++i) {
                auto object = typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
                if (!object) continue;
                const auto p = object->getPosition();
                objects.push(matjson::makeObject({{"x", p.x}, {"y", p.y}}));
            }
        }
        return matjson::makeObject({
            {"bounds", matjson::makeObject({{"minX", bounds.minX}, {"maxX", bounds.maxX}, {"minY", bounds.minY}, {"maxY", bounds.maxY}})},
            {"selectedObjects", objects}, {"style", styleName()}, {"template", templateName()}, {"density", densityName()}, {"agent", agentName()},
            {"maxPlacements", static_cast<int>(kMaxPlacements)}
        });
    }

    static size_t applyAIPlan(EditorUI* editor, Bounds const& bounds, matjson::Value const& plan) {
        if (!editor || !editor->m_editorLayer || !plan["placements"].isArray()) return 0;
        removeLastBatch(editor);
        auto entries = plan["placements"].asArray();
        if (!entries) return 0;
        for (auto const& entry : entries.unwrap()) {
            if (g_lastBatch.size() >= kMaxPlacements) break;
            const int objectID = entry["objectId"].as<int>().unwrapOr(-1);
            if (std::find(kDecorationObjectIDs.begin(), kDecorationObjectIDs.end(), objectID) == kDecorationObjectIDs.end()) continue;
            const float x = entry["x"].as<float>().unwrapOr(std::numeric_limits<float>::quiet_NaN());
            const float y = entry["y"].as<float>().unwrapOr(std::numeric_limits<float>::quiet_NaN());
            const float sx = entry["scaleX"].as<float>().unwrapOr(1.f);
            const float sy = entry["scaleY"].as<float>().unwrapOr(1.f);
            const float rotation = entry["rotation"].as<float>().unwrapOr(0.f);
            if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(sx) || !std::isfinite(sy) || !std::isfinite(rotation)) continue;
            if (x < bounds.minX - 100.f || x > bounds.maxX + 100.f || y < bounds.minY - 100.f || y > bounds.maxY + 100.f) continue;
            ccColor3B color{157, 82, 245};
            auto rgb = entry["color"].asArray();
            if (rgb && rgb.unwrap().size() == 3) {
                const auto& c = rgb.unwrap();
                color = ccColor3B{
                    static_cast<GLubyte>(std::clamp<int>(c[0].as<int>().unwrapOr(157), 0, 255)),
                    static_cast<GLubyte>(std::clamp<int>(c[1].as<int>().unwrapOr(82), 0, 255)),
                    static_cast<GLubyte>(std::clamp<int>(c[2].as<int>().unwrapOr(245), 0, 255))
                };
            }
            addDecoration(editor, objectID, x, y, std::clamp(sx, 0.15f, 2.5f), std::clamp(sy, 0.15f, 2.5f), std::clamp(rotation, -360.f, 360.f), color);
        }
        return g_lastBatch.size();
    }
}

class $modify(DecoAIEditorUI, EditorUI) {
    struct Fields {
        CCLayerColor* m_decoPanel = nullptr;
        CCMenuItemSpriteExtra* m_decoButton = nullptr;
    };

    static EditorUI* g_editor;

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        g_editor = this;
        g_lastBatch.clear();
        createDecoButton();
        createDecoPanel();
        return true;
    }

    void createDecoButton() {
        // The editor's music button sits in the upper-left control cluster.
        // Place DECO AI immediately beside it rather than creating another editor tab.
        auto label = CCLabelBMFont::create("DA", "bigFont.fnt");
        if (!label) return;
        label->setScale(0.52f);
        m_fields->m_decoButton = CCMenuItemSpriteExtra::create(
            label, this, menu_selector(DecoAIEditorUI::onToggleDecoPanel)
        );
        auto menu = CCMenu::create();
        if (!m_fields->m_decoButton || !menu) return;
        menu->addChild(m_fields->m_decoButton);
        auto size = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({ size.width * 0.125f, size.height * 0.81f });
        addChild(menu, 1000);
    }

    void addPanelCard(float y, float h, ccColor4B color) {
        auto card = CCLayerColor::create(color, 356.f, h);
        if (!card) return;
        card->setPosition({22.f, y});
        m_fields->m_decoPanel->addChild(card, 1);
    }

    void addPanelOption(char const* title, CCLabelBMFont*& value, float y, SEL_MenuHandler handler) {
        addPanelCard(y - 12.f, 42.f, {48, 35, 78, 255});
        auto titleLabel = CCLabelBMFont::create(title, "bigFont.fnt");
        if (titleLabel) {
            titleLabel->setAnchorPoint({0.f, 0.5f});
            titleLabel->setScale(0.34f);
            titleLabel->setPosition({38.f, y + 3.f});
            m_fields->m_decoPanel->addChild(titleLabel, 3);
        }
        value = CCLabelBMFont::create("", "bigFont.fnt");
        if (!value) return;
        value->setScale(0.39f);
        auto button = CCMenuItemSpriteExtra::create(value, this, handler);
        auto menu = CCMenu::create();
        if (!button || !menu) return;
        menu->addChild(button);
        menu->setPosition({245.f, y + 3.f});
        m_fields->m_decoPanel->addChild(menu, 4);
    }

    void createDecoPanel() {
        auto size = CCDirector::sharedDirector()->getWinSize();
        const float panelW = std::min(410.f, size.width - 24.f);
        const float panelH = std::min(390.f, size.height - 24.f);
        m_fields->m_decoPanel = CCLayerColor::create({ 13, 9, 31, 250 }, panelW, panelH);
        if (!m_fields->m_decoPanel) return;
        m_fields->m_decoPanel->setPosition({ (size.width - panelW) / 2.f, (size.height - panelH) / 2.f });
        m_fields->m_decoPanel->setZOrder(1001);
        addChild(m_fields->m_decoPanel);

        // Purple frame and inset give the panel a real app-like surface.
        auto frame = CCLayerColor::create({ 111, 55, 184, 255 }, panelW, panelH);
        if (frame) {
            frame->setPosition({0.f, 0.f});
            m_fields->m_decoPanel->addChild(frame, -1);
        }
        auto inset = CCLayerColor::create({ 20, 13, 43, 255 }, panelW - 4.f, panelH - 4.f);
        if (inset) {
            inset->setPosition({2.f, 2.f});
            m_fields->m_decoPanel->addChild(inset, 0);
        }

        auto header = CCLayerColor::create({ 57, 29, 101, 255 }, panelW - 4.f, 76.f);
        if (header) {
            header->setPosition({2.f, panelH - 78.f});
            m_fields->m_decoPanel->addChild(header, 2);
        }
        auto heading = CCLabelBMFont::create("DECO AI", "bigFont.fnt");
        if (heading) {
            heading->setScale(0.78f);
            heading->setAnchorPoint({0.f, 0.5f});
            heading->setPosition({22.f, panelH - 31.f});
            m_fields->m_decoPanel->addChild(heading, 3);
        }
        auto subtitle = CCLabelBMFont::create("AI-POWERED LEVEL DECORATOR", "bigFont.fnt");
        if (subtitle) {
            subtitle->setScale(0.30f);
            subtitle->setAnchorPoint({0.f, 0.5f});
            subtitle->setPosition({24.f, panelH - 55.f});
            m_fields->m_decoPanel->addChild(subtitle, 3);
        }

        auto closeLabel = CCLabelBMFont::create("X", "bigFont.fnt");
        if (closeLabel) {
            closeLabel->setScale(0.58f);
            auto close = CCMenuItemSpriteExtra::create(closeLabel, this, menu_selector(DecoAIEditorUI::onToggleDecoPanel));
            auto menu = CCMenu::create();
            if (close && menu) {
                menu->addChild(close);
                menu->setPosition({panelW - 25.f, panelH - 28.f});
                m_fields->m_decoPanel->addChild(menu, 5);
            }
        }

        const float left = 22.f;
        auto section = CCLabelBMFont::create("DESIGN YOUR DECORATION", "bigFont.fnt");
        if (section) {
            section->setScale(0.36f);
            section->setAnchorPoint({0.f, 0.5f});
            section->setPosition({left, panelH - 100.f});
            m_fields->m_decoPanel->addChild(section, 3);
        }

        addPanelOption("AI SPECIALIST", g_agentLabel, panelH - 137.f, menu_selector(DecoAIEditorUI::onAgent));
        addPanelOption("VISUAL TEMPLATE", g_templateLabel, panelH - 188.f, menu_selector(DecoAIEditorUI::onTemplate));
        addPanelOption("COLOR STYLE", g_styleLabel, panelH - 239.f, menu_selector(DecoAIEditorUI::onStyle));
        addPanelOption("DETAIL DENSITY", g_densityLabel, panelH - 290.f, menu_selector(DecoAIEditorUI::onDensity));

        // Four palette chips preview the active theme at a glance.
        auto palette = stylePalette();
        for (int i = 0; i < 4; ++i) {
            auto chip = CCLayerColor::create({palette.colors[i].r, palette.colors[i].g, palette.colors[i].b, 255}, 22.f, 10.f);
            if (chip) {
                chip->setPosition({panelW - 125.f + i * 25.f, 13.f});
                m_fields->m_decoPanel->addChild(chip, 3);
            }
        }

        auto makeAction = [&](char const* text, float y, ccColor4B color, SEL_MenuHandler handler, float width) {
            auto bg = CCLayerColor::create(color, width, 38.f);
            if (bg) {
                bg->setPosition({(panelW - width) / 2.f, y - 19.f});
                m_fields->m_decoPanel->addChild(bg, 2);
            }
            auto label = CCLabelBMFont::create(text, "bigFont.fnt");
            if (!label) return;
            label->setScale(0.43f);
            auto button = CCMenuItemSpriteExtra::create(label, this, handler);
            auto menu = CCMenu::create();
            if (!button || !menu) return;
            menu->addChild(button);
            menu->setPosition({panelW / 2.f, y});
            m_fields->m_decoPanel->addChild(menu, 4);
        };
        makeAction("GENERATE DECORATION", 69.f, {112, 54, 184, 255}, menu_selector(DecoAIEditorUI::onAutoDeco), panelW - 44.f);
        makeAction("UNDO LAST GENERATION", 25.f, {55, 45, 76, 255}, menu_selector(DecoAIEditorUI::onUndoDeco), panelW - 44.f);

        updateOptionLabels();
        m_fields->m_decoPanel->setVisible(false);
    }
    void onToggleDecoPanel(CCObject*) {
        if (m_fields->m_decoPanel) m_fields->m_decoPanel->setVisible(!m_fields->m_decoPanel->isVisible());
    }

    void updateOptionLabels() {
        if (g_templateLabel) g_templateLabel->setString((std::string("TEMPLATE: ") + templateName()).c_str());
        if (g_agentLabel) g_agentLabel->setString((std::string("AI ROLE: ") + agentName()).c_str());
        if (g_styleLabel) g_styleLabel->setString((std::string("STYLE: ") + styleName()).c_str());
        if (g_densityLabel) g_densityLabel->setString((std::string("DENSITY: ") + densityName()).c_str());
    }

    void onTemplate(CCObject*) {
        g_template = static_cast<Template>((static_cast<int>(g_template) + 1) % 8);
        updateOptionLabels();
    }

    void onAgent(CCObject*) {
        g_agent = static_cast<Agent>((static_cast<int>(g_agent) + 1) % 3);
        updateOptionLabels();
    }

    void onStyle(CCObject*) {
        g_style = static_cast<Style>((static_cast<int>(g_style) + 1) % 6);
        updateOptionLabels();
    }

    void onDensity(CCObject*) {
        g_density = (g_density + 1) % 3;
        updateOptionLabels();
    }

    void onAutoDeco(CCObject*) {
        Bounds bounds;
        size_t selectedCount = 0;
        if (!selectionBounds(this, bounds, selectedCount)) {
            Notification::create("Select a section first", NotificationIcon::Error)->show();
            return;
        }

        if (bounds.maxX - bounds.minX < 1.f && bounds.maxY - bounds.minY < 1.f) {
            Notification::create("Select a wider section to decorate", NotificationIcon::Error)->show();
            return;
        }

        const auto endpoint = Mod::get()->getSettingValue<std::string>("worker-url");
        const auto accessKey = Mod::get()->getSettingValue<std::string>("access-key");
        if (endpoint.empty() || accessKey.empty()) {
            Notification::create("Set Worker URL and access key in DECO AI settings", NotificationIcon::Error)->show();
            return;
        }
        auto payload = makeAIRequest(bounds, getSelectedObjects());
        auto request = web::WebRequest()
            .header("Content-Type", "application/json")
            .header("X-DecoAI-Key", accessKey)
            .bodyJSON(payload)
            .timeout(asp::Duration::fromSecs(90));
        Notification::create("AI is designing your decoration...", NotificationIcon::Info)->show();
        async::spawn(request.post(endpoint), [this, bounds](web::WebResponse response) {
            if (!response.ok()) {
                auto errorBody = response.string().unwrapOr("No response body");
                log::warn("Deco-AI worker error: {}", errorBody);
                Notification::create(fmt::format("AI HTTP {}: {}", response.code(), errorBody.substr(0, 110)), NotificationIcon::Error)->show();
                return;
            }
            auto parsed = response.json();
            if (!parsed) {
                Notification::create("AI returned invalid JSON", NotificationIcon::Error)->show();
                return;
            }
            const auto placed = applyAIPlan(this, bounds, parsed.unwrap());
            if (!placed) {
                Notification::create("AI returned no valid GD placements", NotificationIcon::Error)->show();
                return;
            }
            Notification::create(fmt::format("AI designed and placed {} GD objects", placed), NotificationIcon::Success)->show();
        });
    }

    void onUndoDeco(CCObject*) {
        if (g_lastBatch.empty()) {
            Notification::create("Nothing to undo", NotificationIcon::Error)->show();
            return;
        }
        removeLastBatch(this);
        Notification::create("Generated decoration removed", NotificationIcon::Success)->show();
    }
};
EditorUI* DecoAIEditorUI::g_editor = nullptr;
