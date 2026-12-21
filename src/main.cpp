#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <alphalaneous.editortab_api/API.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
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
    enum class Template { Amethyst, Tech, Teal, Classic };
    static Style g_style = Style::Auto;
    static Template g_template = Template::Amethyst;
    static int g_density = 1;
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
            default: return "AMETHYST";
        }
    }

    static const char* densityName() {
        return g_density == 0 ? "LOW" : g_density == 2 ? "HIGH" : "MED";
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
        return !first;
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

    static size_t generateLocalDecoration(EditorUI* editor, Bounds const& bounds, size_t selectedCount) {
        if (!editor || !editor->m_editorLayer) return 0;
        removeLastBatch(editor);

        const float width = std::max(120.f, bounds.maxX - bounds.minX);
        const float height = std::max(90.f, bounds.maxY - bounds.minY);
        const float cx = (bounds.minX + bounds.maxX) * 0.5f;
        const float cy = (bounds.minY + bounds.maxY) * 0.5f;
        const float left = cx - width * 0.5f;
        const float right = cx + width * 0.5f;
        const float bottom = cy - height * 0.5f;
        const float top = cy + height * 0.5f;
        const float margin = std::clamp(std::min(width, height) * 0.14f, 20.f, 38.f);
        const float inL = left + margin;
        const float inR = right - margin;
        const float inB = bottom + margin;
        const float inT = top - margin;
        const float inW = std::max(24.f, inR - inL);
        const float inH = std::max(24.f, inT - inB);
        const float step = g_density == 0 ? 104.f : g_density == 2 ? 64.f : 82.f;
        const auto palette = stylePalette();
        auto color = [&](size_t i) { return palette.colors[i % 4]; };

        // All four presets are hand-arranged GD object compositions. No scatter placement.
        // Their visual direction is based on the real editor references in templates/README.md.
        for (float x = left + 12.f; x <= right - 12.f && g_lastBatch.size() < kMaxPlacements; x += step) {
            addDecoration(editor, 1764, x, top + 10.f, 0.62f, 0.62f, 0.f, color(1));
            addDecoration(editor, 1765, x, bottom - 10.f, 0.62f, 0.62f, 180.f, color(1));
        }
        for (float y = bottom + 12.f; y <= top - 12.f && g_lastBatch.size() < kMaxPlacements; y += step) {
            addDecoration(editor, 1766, left - 10.f, y, 0.62f, 0.78f, 90.f, color(1));
            addDecoration(editor, 1767, right + 10.f, y, 0.62f, 0.78f, -90.f, color(1));
        }

        switch (g_template) {
            case Template::Amethyst: {
                // Framed purple-glow look: one focal crystal/core and paired side ornaments.
                const float scale = std::clamp(std::min(width, height) / 125.f, 0.78f, 1.3f);
                addDecoration(editor, 1021, cx, cy, scale, scale, 0.f, color(3));
                const float offset = std::min(inW * 0.30f, 112.f);
                if (offset > 30.f) {
                    addDecoration(editor, 1020, cx - offset, cy, 0.66f, 0.66f, 0.f, color(2));
                    addDecoration(editor, 1020, cx + offset, cy, 0.66f, 0.66f, 0.f, color(2));
                }
                for (int i = 0; i < 4; ++i) {
                    const float x = (i % 2) ? inR : inL;
                    const float y = (i < 2) ? inT : inB;
                    addDecoration(editor, 939, x, y, 0.48f, 0.48f, 45.f, color(2));
                }
                break;
            }
            case Template::Tech: {
                // Repeated square-grid structure with aligned rails and node accents.
                const int ribs = g_density == 0 ? 2 : g_density == 2 ? 5 : 3;
                for (int i = 1; i <= ribs; ++i) {
                    const float x = inL + inW * static_cast<float>(i) / (ribs + 1);
                    addDecoration(editor, 1766, x, cy, 0.48f, 0.78f, 0.f, color(2));
                    addDecoration(editor, 1767, x, cy + 18.f, 0.36f, 0.48f, 0.f, color(1));
                }
                for (int i = 1; i <= 2; ++i) {
                    const float y = inB + inH * static_cast<float>(i) / 3.f;
                    addDecoration(editor, 1764, cx, y, 0.5f, 0.5f, 90.f, color(1));
                }
                addDecoration(editor, 1021, cx, cy, 0.82f, 0.82f, 0.f, color(3));
                break;
            }
            case Template::Teal: {
                // Teal mechanical look: twin rails, central hub, balanced side nodes.
                const float railY = std::min(inH * 0.28f, 46.f);
                for (float sign : { -1.f, 1.f }) {
                    const float y = cy + sign * railY;
                    for (float x = inL; x <= inR; x += step) {
                        addDecoration(editor, 1764, x, y, 0.46f, 0.46f, 0.f, color(1));
                    }
                }
                addDecoration(editor, 1021, cx, cy, 0.95f, 0.95f, 0.f, color(3));
                addDecoration(editor, 1020, inL + inW * 0.18f, cy, 0.58f, 0.58f, 0.f, color(2));
                addDecoration(editor, 1020, inR - inW * 0.18f, cy, 0.58f, 0.58f, 0.f, color(2));
                break;
            }
            case Template::Classic: {
                // Clean block-design frame: corner brackets and a restrained center marker.
                const float xInset = std::min(inW * 0.18f, 58.f);
                const float yInset = std::min(inH * 0.18f, 42.f);
                for (float sign : { -1.f, 1.f }) {
                    addDecoration(editor, 1766, cx + sign * (inW * 0.5f - xInset), cy, 0.54f, 0.88f, 0.f, color(2));
                    addDecoration(editor, 1764, cx, cy + sign * (inH * 0.5f - yInset), 0.54f, 0.54f, 90.f, color(1));
                }
                addDecoration(editor, 939, cx, cy, 0.72f, 0.72f, 0.f, color(3));
                break;
            }
        }

        // Sparse supporting details are placed on a fixed grid and kept away from the focal point.
        const int columns = g_density == 0 ? 2 : g_density == 2 ? 5 : 3;
        const int rows = g_density == 0 ? 2 : g_density == 2 ? 4 : 3;
        for (int row = 0; row < rows && g_lastBatch.size() < kMaxPlacements; ++row) {
            for (int col = 0; col < columns && g_lastBatch.size() < kMaxPlacements; ++col) {
                if (row == rows / 2 && col == columns / 2) continue;
                const float x = inL + inW * (static_cast<float>(col) + 0.5f) / columns;
                const float y = inB + inH * (static_cast<float>(row) + 0.5f) / rows;
                const bool accent = ((row + col) % 2) == 0;
                addDecoration(editor, accent ? 939 : 1, x, y,
                    accent ? 0.46f : 0.34f, accent ? 0.46f : 0.34f,
                    0.f, color(accent ? 2 : 1));
            }
        }
        return g_lastBatch.size();
    }
}

class $modify(DecoAIEditorUI, EditorUI) {
    static void onModify(auto& self) {
        static auto listener = alpha::editor_tabs::AllTabsInitializedEvent().listen([] {
            if (g_editor) static_cast<DecoAIEditorUI*>(g_editor)->addDecoAITab();
        });
        (void)listener;
        (void)self;
    }

    static EditorUI* g_editor;

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        g_editor = this;
        g_lastBatch.clear();
        addDecoAITab();
        return true;
    }

    void addDecoAITab() {
        auto buildMode = alpha::editor_tabs::getMode(alpha::editor_tabs::Build);
        if (!buildMode || buildMode->getTab("cheez.gd.decoai/auto-deco")) return;

        auto tab = alpha::editor_tabs::EditorTab::create();
        if (!tab) return;
        tab->setItemless(true);

        auto title = CCLabelBMFont::create("AUTO DECO", "bigFont.fnt");
        if (title) {
            title->setScale(0.43f);
            title->setPosition({ 90.f, 105.f });
            tab->addChild(title);
        }

        g_templateLabel = CCLabelBMFont::create("", "bigFont.fnt");
        if (g_templateLabel) {
            g_templateLabel->setScale(0.36f);
            auto button = CCMenuItemSpriteExtra::create(g_templateLabel, this, menu_selector(DecoAIEditorUI::onTemplate));
            auto menu = CCMenu::create();
            if (button && menu) {
                menu->addChild(button);
                menu->setPosition({ 90.f, 84.f });
                tab->addChild(menu);
            }
        }

        g_styleLabel = CCLabelBMFont::create("", "bigFont.fnt");
        if (g_styleLabel) {
            g_styleLabel->setScale(0.39f);
            auto button = CCMenuItemSpriteExtra::create(g_styleLabel, this, menu_selector(DecoAIEditorUI::onStyle));
            auto menu = CCMenu::create();
            if (button && menu) {
                menu->addChild(button);
                menu->setPosition({ 90.f, 62.f });
                tab->addChild(menu);
            }
        }

        g_densityLabel = CCLabelBMFont::create("", "bigFont.fnt");
        if (g_densityLabel) {
            g_densityLabel->setScale(0.39f);
            auto button = CCMenuItemSpriteExtra::create(g_densityLabel, this, menu_selector(DecoAIEditorUI::onDensity));
            auto menu = CCMenu::create();
            if (button && menu) {
                menu->addChild(button);
                menu->setPosition({ 90.f, 40.f });
                tab->addChild(menu);
            }
        }

        updateOptionLabels();
        auto makeButton = [&](char const* text, float y, SEL_MenuHandler handler) {
            auto label = CCLabelBMFont::create(text, "bigFont.fnt");
            if (!label) return;
            label->setScale(0.43f);
            auto button = CCMenuItemSpriteExtra::create(label, this, handler);
            auto menu = CCMenu::create();
            if (!button || !menu) return;
            menu->addChild(button);
            menu->setPosition({ 90.f, y });
            tab->addChild(menu);
        };
        makeButton("GENERATE", 18.f, menu_selector(DecoAIEditorUI::onAutoDeco));
        makeButton("UNDO", -4.f, menu_selector(DecoAIEditorUI::onUndoDeco));

        auto icon = CCLabelBMFont::create("AD", "bigFont.fnt");
        if (icon) buildMode->createTab("cheez.gd.decoai/auto-deco", tab, icon, 14);
    }

    void updateOptionLabels() {
        if (g_templateLabel) g_templateLabel->setString((std::string("TEMPLATE: ") + templateName()).c_str());
        if (g_styleLabel) g_styleLabel->setString((std::string("STYLE: ") + styleName()).c_str());
        if (g_densityLabel) g_densityLabel->setString((std::string("DENSITY: ") + densityName()).c_str());
    }

    void onTemplate(CCObject*) {
        g_template = static_cast<Template>((static_cast<int>(g_template) + 1) % 4);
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

        const auto placed = generateLocalDecoration(this, bounds, selectedCount);
        if (!placed) {
            Notification::create("No decoration objects could be placed", NotificationIcon::Error)->show();
            return;
        }

        Notification::create(
            fmt::format("AUTO DECO placed {} objects locally", placed),
            NotificationIcon::Success
        )->show();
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
