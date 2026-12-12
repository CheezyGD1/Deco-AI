
#include <Geode/Geode.hpp>

using namespace geode::prelude;

class DecoAIPopup : public geode::Popup<> {
protected:
    bool init() {
        if (!Popup::init(280.f, 190.f))
            return false;

        this->setTitle("DECO AI");

        auto subtitle = CCLabelBMFont::create(
            "Your Geometry Dash decoration tutor",
            "bigFont.fnt"
        );

        subtitle->setScale(0.38f);
        subtitle->setPosition({140.f, 135.f});
        m_mainLayer->addChild(subtitle);

        auto info = CCLabelBMFont::create(
            "Describe the design you want.\n"
            "DECO AI will teach you how to build it!",
            "goldFont.fnt"
        );

        info->setScale(0.48f);
        info->setAlignment(kCCTextAlignmentCenter);
        info->setPosition({140.f, 85.f});
        m_mainLayer->addChild(info);

        return true;
    }

public:
    static DecoAIPopup* create() {
        auto ret = new DecoAIPopup();

        if (ret->init()) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }
};
