
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init())
            return false;

        auto menu = this->getChildByID("bottom-menu");

        if (menu) {
            auto sprite = CCSprite::createWithSpriteFrameName(
                "GJ_likeBtn_001.png"
            );

            auto button = CCMenuItemSpriteExtra::create(
                sprite,
                this,
                menu_selector(MyMenuLayer::onDecoAI)
            );

            menu->addChild(button);
            button->setID("deco-ai-button"_spr);
            menu->updateLayout();
        }

        return true;
    }

    void onDecoAI(CCObject*) {
        FLAlertLayer::create(
            "DECO AI",
            "Welcome! Your Geometry Dash decoration tutor is coming soon.",
            "Let's Go"
        )->show();
    }
};
