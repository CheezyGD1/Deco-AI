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

        const float width = std::max(80.f, bounds.maxX - bounds.minX);
        const float height = std::max(60.f, bounds.maxY - bounds.minY);
        const float left = bounds.minX;
        const float right = bounds.maxX;
        const float bottom = bounds.minY;
        const float top = bounds.maxY;
        const float centerX = (left + right) * 0.5f;
        const float centerY = (bottom + top) * 0.5f;

        const unsigned int seed = static_cast<unsigned int>(
            std::abs(static_cast<int>(centerX * 13.f + centerY * 7.f)) + selectedCount * 7919u
        );
        std::mt19937 rng(seed);
        std::uniform_real_distribution<float> unit(0.f, 1.f);
        std::uniform_real_distribution<float> angle(-8.f, 8.f);
        std::uniform_real_distribution<float> smallScale(0.48f, 0.82f);
        std::uniform_real_distribution<float> mediumScale(0.82f, 1.22f);

        auto palette = stylePalette();
        auto pick = [&](size_t index) -> ccColor3B {
            return palette.colors[index % 4];
        };

        // Frame the selected section with repeated structural pieces.
        const float step = std::clamp(width / (g_density == 0 ? 9.f : g_density == 2 ? 18.f : 13.f), 28.f, 92.f);
        const float edgeY = std::max(12.f, std::min(34.f, height * 0.18f));
        for (float x = left; x <= right && g_lastBatch.size() < kMaxPlacements; x += step) {
            addDecoration(editor, 1764, x, top + edgeY, 0.72f, 0.72f, 0.f, pick(1));
            addDecoration(editor, 1765, x, bottom - edgeY, 0.72f, 0.72f, 180.f, pick(1));
            if (unit(rng) > 0.42f) {
                addDecoration(editor, 939, x, centerY + (unit(rng) - 0.5f) * height * 0.42f,
                    smallScale(rng), smallScale(rng), angle(rng), pick(2));
            }
        }

        // Add balanced side pillars and corner accents.
        const float sideOffset = std::max(18.f, std::min(48.f, width * 0.12f));
        const float pillarStep = std::clamp(height / 5.f, 26.f, 68.f);
        for (float y = bottom; y <= top && g_lastBatch.size() < kMaxPlacements; y += pillarStep) {
            addDecoration(editor, 1766, left - sideOffset, y, 0.68f, 0.88f, 90.f, pick(1));
            addDecoration(editor, 1767, right + sideOffset, y, 0.68f, 0.88f, -90.f, pick(1));
        }

        // Controlled interior detailing creates depth without filling every gap.
        const int target = g_density == 0 ? 42 : g_density == 2 ? 150 : 90;
        const int detailCount = std::clamp(
            target + static_cast<int>(std::min<size_t>(selectedCount, 30)),
            24, static_cast<int>(kMaxPlacements)
        );
        const float safeWidth = std::max(12.f, width - 36.f);
        const float safeHeight = std::max(12.f, height - 36.f);
        for (int i = 0; i < detailCount && g_lastBatch.size() < kMaxPlacements; ++i) {
            const float x = centerX + (unit(rng) - 0.5f) * safeWidth;
            const float y = centerY + (unit(rng) - 0.5f) * safeHeight;
            const bool focal = (i % 7) == 0;
            const int objectID = focal ? 1020 : kDecorationObjectIDs[rng() % kDecorationObjectIDs.size()];
            const float scale = focal ? mediumScale(rng) : smallScale(rng);
            addDecoration(
                editor, objectID, x, y, scale,
                focal ? scale * 1.18f : scale,
                angle(rng), pick(focal ? 3 : (rng() % 3) + 1)
            );
        }

        // A centered focal motif gives the composition a clear visual anchor.
        addDecoration(editor, 1021, centerX, centerY, 1.25f, 1.25f, 0.f, pick(3));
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
