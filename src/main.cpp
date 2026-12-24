#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <chrono>
#include <thread>

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;

static void limitFrame() {
    static auto next = Clock::now();

    if (!Mod::get()->getSettingValue<bool>("enabled")) {
        next = Clock::now();
        return;
    }

    auto fps = Mod::get()->getSettingValue<int64_t>("fps");
    auto frame = std::chrono::nanoseconds(1'000'000'000 / fps);

    auto coarse = next - std::chrono::milliseconds(1);
    if (Clock::now() < coarse) std::this_thread::sleep_until(coarse);
    while (Clock::now() < next) std::this_thread::yield();

    auto now = Clock::now();
    next = (now - next > frame) ? now + frame : next + frame;
}

class $modify(cocos2d::CCDirector) {
    void drawScene() {
        CCDirector::drawScene();
        // ждём ПОСЛЕ расчёта кадра, чтобы нажатия успели до следующего
        limitFrame();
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
