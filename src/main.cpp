#include <Geode/Geode.hpp>
#include <Geode/modify/UILayer.hpp>

using namespace geode::prelude;

class $modify(FakeCheatIndicator, UILayer) {
    bool init(GJBaseGameLayer* gameLayer) {
        if (!UILayer::init(gameLayer)) {
            return false;
        }

        if (!Mod::get()->getSettingValue<bool>("enabled")) {
            return true;
        }

        auto label = CCLabelBMFont::create("Cheats Disabled", "bigFont.fnt");
        if (!label) {
            return true;
        }

        // Зелёный цвет
        label->setColor(ccColor3B(0, 255, 0));

        // Прозрачность (0-100% -> 0-255)
        int opacityPercent = Mod::get()->getSettingValue<int64_t>("opacity");
        label->setOpacity(static_cast<GLubyte>(opacityPercent * 255 / 100));

        // Размер
        float scale = Mod::get()->getSettingValue<double>("size");
        label->setScale(scale);

        // Позиция в правом верхнем углу
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        label->setPosition(CCPointMake(winSize.width - 10.f, winSize.height - 30.f));
        label->setAnchorPoint(CCPointMake(1.f, 1.f));

        // Высокий z-order, чтобы был поверх всего
        this->addChild(label, 100);

        return true;
    }
};
