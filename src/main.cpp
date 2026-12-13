#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <alphalaneous.editortab_api/API.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr int kDecorationObjectID = 1; // Vanilla Geometry Dash basic block.
    constexpr float kGrid = 30.f;
    constexpr size_t kMaxGeneratedObjects = 100;

    static EditorUI* g_editor = nullptr;

    struct Bounds {
        float minX = 0.f;
        float maxX = 0.f;
        float minY = 0.f;
        float maxY = 0.f;
    };

    static bool getSelectionBounds(EditorUI* editor, Bounds& bounds, size_t& count) {
        if (!editor) return false;
        auto selected = editor->getSelectedObjects();
        count = selected ? selected->count() : 0;
        if (!count) return false;

        bool first = true;
        for (unsigned int i = 0; i < count; ++i) {
            auto object = typeinfo_cast<GameObject*>(selected->objectAtIndex(i));
            if (!object) continue;
            const auto p = object->getPosition();
            if (first) {
                bounds = {p.x, p.x, p.y, p.y};
                first = false;
            } else {
                bounds.minX = std::min(bounds.minX, p.x);
                bounds.maxX = std::max(bounds.maxX, p.x);
                bounds.minY = std::min(bounds.minY, p.y);
                bounds.maxY = std::max(bounds.maxY, p.y);
            }
        }
        return !first;
    }

    static float snapDown(float value) {
        return std::floor(value / kGrid) * kGrid;
    }

    static float snapUp(float value) {
        return std::ceil(value / kGrid) * kGrid;
    }

    static size_t decorateSelection(EditorUI* editor) {
        Bounds b;
        size_t selectedCount = 0;
        if (!getSelectionBounds(editor, b, selectedCount)) {
            FLAlertLayer::create(
                "DECO AI",
                "Select a section of your level first, then press AUTO DECO.",
                "OK"
            )->show();
            return 0;
        }

        const float left = snapDown(b.minX) - kGrid;
        const float right = snapUp(b.maxX) + kGrid;
        const float bottom = snapDown(b.minY) - kGrid;
        const float top = snapUp(b.maxY) + kGrid;

        std::vector<CCPoint> positions;
        positions.reserve(kMaxGeneratedObjects);

        auto add = [&](float x, float y) {
            if (positions.size() >= kMaxGeneratedObjects) return;
            for (const auto& p : positions) {
                if (std::abs(p.x - x) < 1.f && std::abs(p.y - y) < 1.f) return;
            }
            positions.emplace_back(x, y);
        };

        // First pass: frame the selected section with actual in-game block objects.
        for (float x = left; x <= right && positions.size() < kMaxGeneratedObjects; x += kGrid) {
            add(x, bottom);
            add(x, top);
        }
        for (float y = bottom + kGrid; y < top && positions.size() < kMaxGeneratedObjects; y += kGrid) {
            add(left, y);
            add(right, y);
        }

        // Second pass: add a sparse staggered accent line around the outside.
        // This deliberately stays outside the selected objects instead of overwriting them.
        const float outerBottom = bottom - kGrid;
        const float outerTop = top + kGrid;
        for (float x = left + kGrid; x < right && positions.size() < kMaxGeneratedObjects; x += kGrid * 2.f) {
            add(x, outerBottom);
            add(x, outerTop);
        }
        for (float y = bottom + kGrid; y < top && positions.size() < kMaxGeneratedObjects; y += kGrid * 2.f) {
            add(left - kGrid, y);
            add(right + kGrid, y);
        }

        if (positions.empty()) {
            FLAlertLayer::create("DECO AI", "There was no room to generate decoration here.", "OK")->show();
            return 0;
        }

        // EditorUI::createObject routes creation through Geometry Dash's editor object system.
        // That preserves real object serialization and the editor's normal undo behavior.
        for (const auto& position : positions) {
            editor->createObject(kDecorationObjectID, position);
        }

        const auto message = fmt::format(
            "Added {} real Geometry Dash block objects around your {} selected object(s). Use Undo if you want to revert.",
            positions.size(), selectedCount
        );
        FLAlertLayer::create("DECO AI", message, "NICE")->show();
        return positions.size();
    }
}

class $modify(DecoAIEditorUI, EditorUI) {
    static void onModify(auto& self) {
        static auto listener = alpha::editor_tabs::AllTabsInitializedEvent().listen([] {
            if (g_editor) {
                static_cast<DecoAIEditorUI*>(g_editor)->addDecoAITab();
            }
        });
        (void)listener;
        (void)self;
    }

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        g_editor = this;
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
            title->setPosition({90.f, 105.f});
            tab->addChild(title);
        }

        auto hint = CCLabelBMFont::create("SELECT A SECTION", "chatFont.fnt");
        if (hint) {
            hint->setScale(0.42f);
            hint->setPosition({90.f, 82.f});
            hint->setColor({190, 170, 255});
            tab->addChild(hint);
        }

        auto label = CCLabelBMFont::create("AUTO DECO", "bigFont.fnt");
        if (!label) return;
        label->setScale(0.52f);
        auto button = CCMenuItemSpriteExtra::create(
            label, this, menu_selector(DecoAIEditorUI::onAutoDeco)
        );
        if (!button) return;

        auto menu = CCMenu::create();
        if (!menu) return;
        menu->addChild(button);
        menu->setPosition({90.f, 48.f});
        tab->addChild(menu);

        auto note = CCLabelBMFont::create("GENERATES REAL GD OBJECTS", "chatFont.fnt");
        if (note) {
            note->setScale(0.34f);
            note->setPosition({90.f, 19.f});
            note->setColor({160, 150, 190});
            tab->addChild(note);
        }

        auto icon = CCLabelBMFont::create("AI", "bigFont.fnt");
        if (!icon) return;
        buildMode->createTab("cheez.gd.decoai/editor-tab", tab, icon, 14);
    }

    void onAutoDeco(CCObject*) {
        decorateSelection(this);
    }
};
