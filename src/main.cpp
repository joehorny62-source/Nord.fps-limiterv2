#include <Geode/Geode.hpp>
#include <Geode/modify/CCEGLView.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <chrono>
#include <thread>

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;

class $modify(FpsLimitedEGLView, CCEGLView) {
    void swapBuffers() {
        static Clock::time_point nextPresent{};

        // Если мод выключен, работаем в штатном режиме
        if (!Mod::get()->getSettingValue<bool>("enabled")) {
            nextPresent = {};
            CCEGLView::swapBuffers();
            return;
        }

        const auto fps = Mod::get()->getSettingValue<int64_t>("fps");
        if (fps <= 0) {
            nextPresent = {};
            CCEGLView::swapBuffers();
            return;
        }

        const auto now = Clock::now();
        const auto interval = std::chrono::duration_cast<Clock::duration>(
            std::chrono::duration<double>(1.0 / static_cast<double>(fps))
        );

        if (nextPresent == Clock::time_point{}) {
            nextPresent = now;
        }

        // Если время следующего кадра ещё не пришло
        if (now < nextPresent) {
            // ИСПРАВЛЕНИЕ: вместо простого return, который вызывает busy-wait,
            // мы отдаём управление планировщику потоков. Это предотвращает 100% 
            // загрузку CPU и позволяет системе обработать ввод, не нарушая 
            // синхронизацию, необходимую для работы Click Between Frames.
            std::this_thread::yield();
            
            // Опционально: если телефон всё равно греется, можно раскомментировать строку ниже.
            // Короткий сон в 1 мс на Android обычно не блокирует ввод критично, но резко снижает нагрузку.
            // std::this_thread::sleep_for(std::chrono::milliseconds(1));
            
            return;
        }

        CCEGLView::swapBuffers();

        // Корректировка времени для следующего кадра, чтобы избежать накопления ошибки рассинхронизации
        nextPresent += interval;
        if (nextPresent <= now) {
            nextPresent = now + interval;
        }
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
