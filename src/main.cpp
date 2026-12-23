#include <Geode/Geode.hpp>
#include <Geode/modify/CCEGLView.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <chrono>

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;

// Limit only buffer presentation. The game loop, scheduler, physics and input
// continue to run at the rate supplied by Android / the display.
class $modify(FpsLimitedEGLView, CCEGLView) {
    void swapBuffers() {
        static Clock::time_point nextPresent{};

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

        // Do not sleep or yield here. Skipping the swap leaves the game thread
        // free to process the next input/update cycle and lets CBF sample it.
        if (now < nextPresent) {
            return;
        }

        CCEGLView::swapBuffers();

        // Keep a stable cadence without trying to catch up after a long frame.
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
