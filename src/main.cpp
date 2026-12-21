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
    static Style g_style = Style::Auto;
    static int g_density = 1;
    static CCLabelBMFont* g_styleLabel = nullptr;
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

        const float rawWidth = bounds.maxX - bounds.minX;
        const float rawHeight = bounds.maxY - bounds.minY;
        const float width = std::max(120.f, rawWidth);
        const float height = std::max(90.f, rawHeight);
        const float cx = (bounds.minX + bounds.maxX) * 0.5f;
        const float cy = (bounds.minY + bounds.maxY) * 0.5f;
        const float left = cx - width * 0.5f;
        const float right = cx + width * 0.5f;
        const float bottom = cy - height * 0.5f;
        const float top = cy + height * 0.5f;

        // Use a stable seed, but keep the composition grid-driven rather than noisy.
        const uint32_t seed = static_cast<uint32_t>(
            std::abs(static_cast<int>(cx * 13.f + cy * 7.f)) + selectedCount * 7919u
        );
        std::mt19937 rng(seed);
        std::uniform_real_distribution<float> tinyJitter(-2.5f, 2.5f);
        std::uniform_real_distribution<float> angle(-3.f, 3.f);
        auto palette = stylePalette();
        auto color = [&](size_t i) { return palette.colors[i % 4]; };

        const float margin = std::clamp(std::min(width, height) * 0.12f, 18.f, 34.f);
        const float innerLeft = left + margin;
        const float innerRight = right - margin;
        const float innerBottom = bottom + margin;
        const float innerTop = top - margin;
        const float innerWidth = std::max(24.f, innerRight - innerLeft);
        const float innerHeight = std::max(24.f, innerTop - innerBottom);
        const float edgeStep = g_density == 0 ? 96.f : g_density == 2 ? 52.f : 72.f;

        // 1) A clean outer frame. Pieces are evenly spaced and aligned.
        for (float x = left + 10.f; x <= right - 10.f && g_lastBatch.size() < kMaxPlacements; x += edgeStep) {
            addDecoration(editor, 1764, x, top + 12.f, 0.68f, 0.68f, 0.f, color(1));
            addDecoration(editor, 1765, x, bottom - 12.f, 0.68f, 0.68f, 180.f, color(1));
        }
        for (float y = bottom + 12.f; y <= top - 12.f && g_lastBatch.size() < kMaxPlacements; y += edgeStep) {
            addDecoration(editor, 1766, left - 12.f, y, 0.66f, 0.82f, 90.f, color(1));
            addDecoration(editor, 1767, right + 12.f, y, 0.66f, 0.82f, -90.f, color(1));
        }

        // 2) A small number of matching structural ribs creates readable sections.
        const int ribCount = std::clamp(static_cast<int>(innerWidth / 190.f), 1, 4);
        for (int i = 1; i <= ribCount; ++i) {
            const float x = innerLeft + innerWidth * (static_cast<float>(i) / (ribCount + 1));
            addDecoration(editor, 1766, x, cy, 0.52f, 0.72f, 0.f, color(2));
            addDecoration(editor, 1767, x, cy + 22.f, 0.38f, 0.52f, 0.f, color(1));
        }

        // 3) One deliberate focal cluster, with two smaller balanced satellites.
        const float focalScale = std::clamp(std::min(width, height) / 115.f, 0.78f, 1.35f);
        addDecoration(editor, 1021, cx, cy, focalScale, focalScale, 0.f, color(3));
        const float satelliteOffset = std::min(innerWidth * 0.29f, 115.f);
        if (satelliteOffset > 32.f) {
            addDecoration(editor, 1020, cx - satelliteOffset, cy, 0.66f, 0.66f, 0.f, color(2));
            addDecoration(editor, 1020, cx + satelliteOffset, cy, 0.66f, 0.66f, 0.f, color(2));
        }

        // 4) Sparse, aligned accents. Density changes spacing, never turns into confetti.
        const int columns = g_density == 0 ? 3 : g_density == 2 ? 6 : 4;
        const int rows = g_density == 0 ? 2 : g_density == 2 ? 4 : 3;
        for (int row = 0; row < rows && g_lastBatch.size() < kMaxPlacements; ++row) {
            for (int col = 0; col < columns && g_lastBatch.size() < kMaxPlacements; ++col) {
                // Leave the focal zone open so the center remains readable.
                if (row == rows / 2 && col == columns / 2) continue;
                const float x = innerLeft + innerWidth * (static_cast<float>(col) + 0.5f) / columns;
                const float y = innerBottom + innerHeight * (static_cast<float>(row) + 0.5f) / rows;
                const bool major = ((row + col) % 3) == 0;
                addDecoration(
                    editor, major ? 939 : 1,
                    x + tinyJitter(rng), y + tinyJitter(rng),
                    major ? 0.62f : 0.42f, major ? 0.62f : 0.42f,
                    angle(rng), color(major ? 2 : 1)
                );
            }
        }

        // Keep the result intentionally restrained; selected-object count does not inflate it.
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

        g_styleLabel = CCLabelBMFont::create("", "bigFont.fnt");
        if (g_styleLabel) {
            g_styleLabel->setScale(0.39f);
            auto button = CCMenuItemSpriteExtra::create(g_styleLabel, this, menu_selector(DecoAIEditorUI::onStyle));
            auto menu = CCMenu::create();
            if (button && menu) {
                menu->addChild(button);
                menu->setPosition({ 90.f, 78.f });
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
                menu->setPosition({ 90.f, 53.f });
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
        makeButton("GENERATE", 25.f, menu_selector(DecoAIEditorUI::onAutoDeco));
        makeButton("UNDO", 2.f, menu_selector(DecoAIEditorUI::onUndoDeco));

        auto icon = CCLabelBMFont::create("AD", "bigFont.fnt");
        if (icon) buildMode->createTab("cheez.gd.decoai/auto-deco", tab, icon, 14);
    }

    void updateOptionLabels() {
        if (g_styleLabel) g_styleLabel->setString((std::string("STYLE: ") + styleName()).c_str());
        if (g_densityLabel) g_densityLabel->setString((std::string("DENSITY: ") + densityName()).c_str());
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
