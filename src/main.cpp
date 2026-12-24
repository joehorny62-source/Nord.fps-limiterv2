#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <chrono>
#include <thread>

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;

class $modify(cocos2d::CCDirector) {
    void drawScene() {
        static auto next = Clock::now();

        if (Mod::get()->getSettingValue<bool>("enabled")) {
            auto fps = Mod::get()->getSettingValue<int64_t>("fps");
            auto frame = std::chrono::nanoseconds(1'000'000'000 / fps);

            // спим почти до нужного момента, последнюю 1 мс добираем точно
            auto coarse = next - std::chrono::milliseconds(1);
            if (Clock::now() < coarse) std::this_thread::sleep_until(coarse);
            while (Clock::now() < next) std::this_thread::yield();

            auto now = Clock::now();
            // после лага не пытаемся "догонять" пропущенные кадры
            next = (now - next > frame) ? now + frame : next + frame;
        } else {
            next = Clock::now();
        }

        CCDirector::drawScene();
    }
};

class $modify(FpsPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("FPS"), this,
            menu_selector(FpsPauseLayer::onFps)
        );
        button->setScale(0.6f);

        auto menu = CCMenu::create();
        menu->addChild(button);
        auto size = CCDirector::get()->getWinSize();
        menu->setPosition({ size.width - 40.f, 25.f });
        this->addChild(menu, 100);
    }

    void onFps(CCObject*) {
        openSettingsPopup(Mod::get());
    }
};
