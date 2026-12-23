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
        static Clock::time_point nextDraw{};

        // Если мод выключен, работаем нормально
        if (!Mod::get()->getSettingValue<bool>("enabled")) {
            nextDraw = {};
            CCEGLView::swapBuffers();
            return;
        }

        const auto fps = Mod::get()->getSettingValue<int64_t>("fps");
        if (fps <= 0) {
            nextDraw = {};
            CCEGLView::swapBuffers();
            return;
        }

        const auto now = Clock::now();
        const auto interval = std::chrono::duration_cast<Clock::duration>(
            std::chrono::duration<double>(1.0 / static_cast<double>(fps))
        );

        // Инициализация при первом вызове
        if (nextDraw == Clock::time_point{}) {
            nextDraw = now;
        }

        // Если ещё не время рисовать следующий кадр
        if (now < nextDraw) {
            // КРИТИЧЕСКИ ВАЖНО: мы НЕ блокируем поток!
            // Мы просто пропускаем отрисовку и возвращаемся в игровой цикл.
            // Поток продолжит обрабатывать физику, ввод, обновления на полной частоте.
            // Только экран останется с предыдущим кадром.
            
            // Опционально: yield() чтобы не жечь CPU на 100% при холостом ходе
            // Если телефон мощный и не греется, можно убрать эту строку
            std::this_thread::yield();
            
            return;
        }

        // Время рисовать - вызываем реальный swapBuffers
        CCEGLView::swapBuffers();

        // Вычисляем время следующего кадра
        nextDraw += interval;
        
        // Если мы отстали от графика (произошёл лаг), сбрасываем таймер
        // чтобы избежать накопления задержек
        if (nextDraw <= now) {
            nextDraw = now + interval;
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
