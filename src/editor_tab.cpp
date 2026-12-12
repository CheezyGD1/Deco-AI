#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <alphalaneous.editortab_api/API.hpp>

using namespace geode::prelude;

void openDecoAI();

class $modify(DecoAIEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        // Add DECO AI as a native tab in the Build mode, alongside the
        // existing object-category tabs.
        auto buildMode = alpha::editor_tabs::getMode(alpha::editor_tabs::Build);
        if (!buildMode) {
            log::warn("DECO AI: Editor Tab API did not expose Build mode");
            return true;
        }

        // Avoid creating a duplicate tab if EditorUI is reinitialized.
        if (buildMode->getTab("cheez.gd.decoai/editor-tab")) return true;

        auto tab = alpha::editor_tabs::EditorTab::create();
        if (!tab) {
            log::warn("DECO AI: could not create editor tab");
            return true;
        }
        tab->setItemless(true);

        auto title = CCLabelBMFont::create("DECO AI", "bigFont.fnt");
        if (title) {
            title->setScale(0.42f);
            title->setPosition({90.f, 95.f});
            tab->addChild(title);
        }

        auto buttonLabel = CCLabelBMFont::create("OPEN DECORATOR", "bigFont.fnt");
        if (buttonLabel) {
            buttonLabel->setScale(0.48f);
            auto button = CCMenuItemSpriteExtra::create(
                buttonLabel, this, menu_selector(DecoAIEditorUI::onOpenDecoAIEditor)
            );
            if (button) {
                auto menu = CCMenu::create();
                if (menu) {
                    menu->addChild(button);
                    menu->setPosition({90.f, 55.f});
                    tab->addChild(menu);
                }
            }
        }

        auto icon = CCLabelBMFont::create("AI", "bigFont.fnt");
        if (!icon) icon = CCLabelBMFont::create("A", "bigFont.fnt");
        if (!icon) return true;

        buildMode->createTab("cheez.gd.decoai/editor-tab", tab, icon, 999);
        return true;
    }

    void onOpenDecoAIEditor(CCObject*) {
        openDecoAI();
    }
};
