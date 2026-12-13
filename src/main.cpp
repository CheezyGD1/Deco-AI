#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <alphalaneous.editortab_api/API.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr int kBlockObjectID = 1;
    constexpr int kColorTriggerObjectID = 899;
        constexpr size_t kMaxPieces[] = { 80, 150, 240 };

    enum class Style { Neon, Nature, Lava, Cosmic, Ice };
    static Style g_style = Style::Neon;
    static int g_density = 1;
    static CCLabelBMFont* g_styleLabel = nullptr;
    static CCLabelBMFont* g_densityLabel = nullptr;
    static std::vector<Ref<GameObject>> g_lastBatch;

    struct Bounds {
        float minX = 0.f, maxX = 0.f, minY = 0.f, maxY = 0.f;
    };
    struct Piece {
        CCPoint pos;
        float sx, sy, rotation;
        int color;
        int objectID;
    };
    struct Palette {
        ccColor3B colors[4];
    };

    static const char* styleName() {
        switch (g_style) {
            case Style::Nature: return "NATURE";
            case Style::Lava: return "LAVA";
            case Style::Cosmic: return "COSMIC";
            case Style::Ice: return "ICE";
            default: return "NEON";
        }
    }
    static const char* densityName() {
        return g_density == 0 ? "LOW" : g_density == 2 ? "HIGH" : "MED";
    }
    static Palette paletteForStyle() {
        switch (g_style) {
            case Style::Nature: return {{{ 48, 112, 67 }, { 104, 170, 92 }, { 188, 220, 132 }, { 225, 240, 190 }}};
            case Style::Lava: return {{{ 126, 35, 20 }, { 205, 69, 24 }, { 255, 137, 43 }, { 255, 218, 112 }}};
            case Style::Cosmic: return {{{ 57, 38, 126 }, { 112, 76, 194 }, { 182, 145, 255 }, { 150, 224, 255 }}};
            case Style::Ice: return {{{ 55, 111, 165 }, { 95, 177, 220 }, { 174, 226, 246 }, { 235, 250, 255 }}};
            default: return {{{ 47, 26, 104 }, { 103, 55, 184 }, { 178, 91, 255 }, { 232, 205, 255 }}};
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

    static void remember(GameObject* object) {
        if (object) g_lastBatch.emplace_back(object);
    }

    static void removeLastBatch(EditorUI* editor) {
        if (!editor || !editor->m_editorLayer) return;
        auto layer = editor->m_editorLayer;
        for (auto& object : g_lastBatch) {
            if (object && object->getParent()) layer->removeObject(object.data(), true);
        }
        g_lastBatch.clear();
    }

    static int addPaletteChannel(EditorUI* editor, ccColor3B color, float x, float y) {
        auto triggerObject = editor->m_editorLayer->createObject(kColorTriggerObjectID, { x, y }, true);
        auto trigger = typeinfo_cast<EffectGameObject*>(triggerObject);
        if (!trigger) return 0;
        const int channel = editor->m_editorLayer->getNextColorChannel();
        trigger->m_triggerTargetColor = color;
        trigger->m_targetGroupID = channel;
        trigger->m_duration = 0.f;
        remember(trigger);
        return channel;
    }

    static void addBlock(EditorUI* editor, Piece const& piece, int channel, ccColor3B color) {
        auto object = editor->m_editorLayer->createObject(piece.objectID, piece.pos, true);
        if (!object) return;
        object->m_isNoTouch = true;
        object->setRotation(piece.rotation);
        object->updateCustomScaleX(piece.sx);
        object->updateCustomScaleY(piece.sy);
        if (object->m_baseColor) object->m_baseColor->m_colorID = channel;
        object->setObjectColor(color);
        remember(object);
    }

    static std::vector<Piece> generatePieces(Bounds const& b) {
        std::vector<Piece> pieces;
        const size_t limit = kMaxPieces[g_density];
        const float step = g_density == 0 ? 90.f : g_density == 2 ? 30.f : 60.f;
        const float left = b.minX - 45.f, right = b.maxX + 45.f;
        const float bottom = b.minY - 45.f, top = b.maxY + 45.f;
        const float midX = (left + right) * 0.5f;
        const float midY = (bottom + top) * 0.5f;

        auto add = [&](float x, float y, float sx, float sy, float rot, int color, int objectID = kBlockObjectID) {
            if (pieces.size() >= limit) return;
            pieces.push_back({ { x, y }, sx, sy, rot, color % 4, objectID });
        };

        // Continuous frame around the selected section, made from real GD block objects.
        for (float x = left; x <= right && pieces.size() < limit; x += step) {
            add(x, bottom, std::min(2.4f, step / 30.f), 0.20f, 0.f, 1);
            add(x, top, std::min(2.4f, step / 30.f), 0.20f, 0.f, 1);
        }
        for (float y = bottom + step; y < top && pieces.size() < limit; y += step) {
            add(left, y, 0.20f, std::min(2.4f, step / 30.f), 90.f, 1);
            add(right, y, 0.20f, std::min(2.4f, step / 30.f), 90.f, 1);
        }

        // Theme-specific accents use real, decorative Geometry Dash object IDs.
        float outer = g_density == 0 ? 120.f : g_density == 2 ? 60.f : 90.f;
        int n = 0;
        for (float x = left + 15.f; x < right && pieces.size() < limit; x += outer, ++n) {
            float y = (n % 2 == 0) ? bottom - 30.f : top + 30.f;
            switch (g_style) {
                case Style::Nature:
                    add(x, y, 0.16f, 1.5f, (n % 2 ? -35.f : 35.f), 2, 1766);
                    add(x + 12.f, y + 12.f, 0.75f, 0.75f, 0.f, 3, 939);
                    break;
                case Style::Lava:
                    add(x, y, 1.7f, 0.16f, (n % 2 ? -18.f : 18.f), 2, 1767);
                    add(x + 18.f, y + 12.f, 0.85f, 0.85f, 45.f, 3, 1765);
                    break;
                case Style::Cosmic:
                    add(x, y, 0.9f, 0.9f, 45.f, 3, 1764);
                    add(x + 22.f, y, 1.0f, 0.10f, 0.f, 2, 1767);
                    add(x, y + 22.f, 0.10f, 1.0f, 0.f, 2, 1767);
                    break;
                case Style::Ice:
                    add(x, y, 0.18f, 1.8f, (n % 2 ? -25.f : 25.f), 2, 1766);
                    add(x + 13.f, y + 8.f, 0.85f, 0.85f, (n % 2 ? 25.f : -25.f), 3, 1764);
                    break;
                default:
                    add(x, y, 1.8f, 0.14f, (n % 2 ? 45.f : -45.f), 2, 1767);
                    add(x + 15.f, y + 15.f, 0.85f, 0.85f, 90.f, 3, 1765);
                    break;
            }
        }

        // Side accents keep narrow selections from looking empty.
        for (float y = bottom + outer; y < top && pieces.size() < limit; y += outer) {
            add(left - 30.f, y, 0.14f, 1.2f, 90.f, 2, 1767);
            add(right + 30.f, y, 0.14f, 1.2f, 90.f, 2, 1767);
        }
        // Interior detailing gives the selected area a designed focal pattern.
        const float innerStep = g_density == 0 ? 150.f : g_density == 2 ? 72.f : 108.f;
        int detailIndex = 0;
        for (float x = b.minX + innerStep; x < b.maxX && pieces.size() < limit; x += innerStep) {
            for (float y = b.minY + innerStep; y < b.maxY && pieces.size() < limit; y += innerStep) {
                const int paletteIndex = (detailIndex++ % 3) + 1;
                switch (g_style) {
                    case Style::Nature:
                        add(x, y, 0.8f, 0.8f, 0.f, paletteIndex, 939);
                        if ((detailIndex % 2) == 0)
                            add(x + 18.f, y + 10.f, 0.12f, 0.8f, 35.f, 3, 1766);
                        break;
                    case Style::Lava:
                        add(x, y, 0.9f, 0.9f, 45.f, paletteIndex, 1765);
                        add(x + 18.f, y - 12.f, 0.7f, 0.7f, 0.f, 3, 1764);
                        break;
                    case Style::Cosmic:
                        add(x, y, 0.85f, 0.85f, 0.f, paletteIndex, 1021);
                        add(x + 22.f, y + 14.f, 0.6f, 0.6f, 45.f, 3, 1764);
                        break;
                    case Style::Ice:
                        add(x, y, 0.8f, 0.8f, 0.f, paletteIndex, 1764);
                        add(x + 16.f, y + 12.f, 0.7f, 0.7f, 0.f, 3, 1766);
                        break;
                    default:
                        add(x, y, 0.8f, 0.8f, 45.f, paletteIndex, 1020);
                        add(x + 18.f, y + 12.f, 0.65f, 0.65f, 0.f, 3, 1765);
                        break;
                }
            }
        }

        (void)midX;
        (void)midY;
        return pieces;
    }

    static size_t decorateSelection(EditorUI* editor) {
        Bounds bounds;
        size_t selectedCount = 0;
        if (!selectionBounds(editor, bounds, selectedCount)) {
            Notification::create("Select a section first", NotificationIcon::Error)->show();
            return 0;
        }
        if (!editor->m_editorLayer) return 0;

        // Replace only the previous DECO AI batch; the user's original objects remain untouched.
        removeLastBatch(editor);

        auto palette = paletteForStyle();
        int channels[4] = {};
        const float triggerX = bounds.minX - 90.f;
        for (int i = 0; i < 4; ++i) {
            channels[i] = addPaletteChannel(editor, palette.colors[i],
                triggerX - 30.f * (float)(i / 2), bounds.minY + 30.f * (float)(i % 2));
        }

        auto pieces = generatePieces(bounds);
        for (auto const& piece : pieces) {
            int channel = channels[piece.color];
            if (channel <= 0) channel = 0;
            addBlock(editor, piece, channel, palette.colors[piece.color]);
        }

        if (g_lastBatch.empty()) {
            Notification::create("Couldn't create decoration here", NotificationIcon::Error)->show();
            return 0;
        }
        Notification::create(
            fmt::format("Added {} {} decoration objects", pieces.size(), styleName()),
            NotificationIcon::Success
        )->show();
        return pieces.size();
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
        if (!buildMode || buildMode->getTab("cheez.gd.decoai/editor-tab")) return;
        auto tab = alpha::editor_tabs::EditorTab::create();
        if (!tab) return;
        tab->setItemless(true);

        auto title = CCLabelBMFont::create("DECO AI", "bigFont.fnt");
        if (title) {
            title->setScale(0.46f);
            title->setPosition({ 90.f, 105.f });
            tab->addChild(title);
        }

        auto makeButton = [&](char const* text, float y, SEL_MenuHandler handler) {
            auto label = CCLabelBMFont::create(text, "bigFont.fnt");
            if (!label) return;
            label->setScale(0.43f);
            auto button = CCMenuItemSpriteExtra::create(label, this, handler);
            if (!button) return;
            auto menu = CCMenu::create();
            if (!menu) return;
            menu->addChild(button);
            menu->setPosition({ 90.f, y });
            tab->addChild(menu);
        };

        g_styleLabel = CCLabelBMFont::create("", "bigFont.fnt");
        if (g_styleLabel) {
            g_styleLabel->setScale(0.40f);
            auto styleButton = CCMenuItemSpriteExtra::create(g_styleLabel, this, menu_selector(DecoAIEditorUI::onStyle));
            auto styleMenu = CCMenu::create();
            if (styleButton && styleMenu) {
                styleMenu->addChild(styleButton);
                styleMenu->setPosition({ 90.f, 78.f });
                tab->addChild(styleMenu);
            }
        }
        g_densityLabel = CCLabelBMFont::create("", "bigFont.fnt");
        if (g_densityLabel) {
            g_densityLabel->setScale(0.40f);
            auto densityButton = CCMenuItemSpriteExtra::create(g_densityLabel, this, menu_selector(DecoAIEditorUI::onDensity));
            auto densityMenu = CCMenu::create();
            if (densityButton && densityMenu) {
                densityMenu->addChild(densityButton);
                densityMenu->setPosition({ 90.f, 54.f });
                tab->addChild(densityMenu);
            }
        }
        updateOptionLabels();
        makeButton("AUTO DECO", 28.f, menu_selector(DecoAIEditorUI::onAutoDeco));
        makeButton("UNDO DECO", 3.f, menu_selector(DecoAIEditorUI::onUndoDeco));

        auto icon = CCLabelBMFont::create("AI", "bigFont.fnt");
        if (icon) buildMode->createTab("cheez.gd.decoai/editor-tab", tab, icon, 14);
    }

    void updateOptionLabels() {
        if (g_styleLabel) g_styleLabel->setString((std::string("STYLE: ") + styleName()).c_str());
        if (g_densityLabel) g_densityLabel->setString((std::string("DENSITY: ") + densityName()).c_str());
    }

    void onStyle(CCObject*) {
        g_style = static_cast<Style>((static_cast<int>(g_style) + 1) % 5);
        updateOptionLabels();
    }
    void onDensity(CCObject*) {
        g_density = (g_density + 1) % 3;
        updateOptionLabels();
    }
    void onAutoDeco(CCObject*) { decorateSelection(this); }
    void onUndoDeco(CCObject*) { removeLastBatch(this); Notification::create("Last DECO AI batch removed", NotificationIcon::Success)->show(); }
};

EditorUI* DecoAIEditorUI::g_editor = nullptr;
