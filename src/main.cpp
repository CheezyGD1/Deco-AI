
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "DECOAIPopup.hpp"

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

            if (sprite) {
                auto button = CCMenuItemSpriteExtra::create(
                    sprite,
                    this,
                    menu_selector(MyMenuLayer::onDecoAI)
                );

                menu->addChild(button);
                button->setID("deco-ai-button"_spr);
                menu->updateLayout();
            }
        }

        return true;
    }

    void onDecoAI(CCObject*) {
        DecoAIPopup::create()->show();
    }
};
