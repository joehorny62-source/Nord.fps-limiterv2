#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <chrono>

using namespace geode::prelude;

class $modify(FpsLimiter, CCDirector) {
    struct Fields {
        std::chrono::steady_clock::time_point lastDraw = {};
    };

    void mainLoop() {
        auto fields = m_fields.self();
        
        if (!Mod::get()->getSettingValue<bool>("enabled")) {
            fields->lastDraw = {};
            CCDirector::mainLoop();
            return;
        }

        const auto fps = Mod::get()->getSettingValue<int64_t>("fps");
        if (fps <= 0) {
            fields->lastDraw = {};
            CCDirector::mainLoop();
            return;
        }

        const auto now = std::chrono::steady_clock::now();
        const auto interval = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
            std::chrono::duration<double>(1.0 / static_cast<double>(fps))
        );

        if (fields->lastDraw == std::chrono::steady_clock::time_point{}) {
            fields->lastDraw = now;
        }

        if (now < fields->lastDraw + interval) {
            // Пропускаем кадр - не рисуем, но продолжаем обрабатывать
            // Просто выходим из mainLoop раньше времени
            return;
        }

        // Рисуем кадр
        CCDirector::mainLoop();
        fields->lastDraw = now;
    }
};

class $modify(PauseLayerMod, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("FPS"), this,
            menu_selector(PauseLayerMod::onFps)
        );
        button->setScale(0.6f);

        auto menu = CCMenu::create();
        menu->addChild(button);
        auto size = CCDirector::get()->getWinSize();
        menu->setPosition({size.width - 40.f, 25.f});
        this->addChild(menu, 100);
    }

    void onFps(CCObject*) {
        openSettingsPopup(Mod::get());
    }
};
