#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <chrono>
#include <thread>

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;

class $modify(FpsLimitedScheduler, CCScheduler) {
    void update(float dt) {
        static Clock::time_point lastUpdate{};
        
        // Если мод выключен, работаем нормально
        if (!Mod::get()->getSettingValue<bool>("enabled")) {
            lastUpdate = {};
            CCScheduler::update(dt);
            return;
        }

        const auto fps = Mod::get()->getSettingValue<int64_t>("fps");
        if (fps <= 0) {
            lastUpdate = {};
            CCScheduler::update(dt);
            return;
        }

        const auto now = Clock::now();
        const auto interval = std::chrono::duration_cast<Clock::duration>(
            std::chrono::duration<double>(1.0 / static_cast<double>(fps))
        );

        // Инициализация при первом вызове
        if (lastUpdate == Clock::time_point{}) {
            lastUpdate = now;
        }

        // Проверяем, достаточно ли времени прошло
        if (now < lastUpdate + interval) {
            // Слишком рано - пропускаем этот кадр обновления
            // Поток продолжает работать, но игра не обновляется
            std::this_thread::yield();
            return;
        }

        // Время обновлять игру
        CCScheduler::update(dt);
        
        // Обновляем время последнего обновления
        lastUpdate = now;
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
