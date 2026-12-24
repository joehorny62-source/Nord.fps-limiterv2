#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <atomic>
#include <chrono>
#include <thread>
#include <dlfcn.h>
#include <unistd.h>

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;
using SwapFn = unsigned int (*)(void*, void*);

static SwapFn s_swap = nullptr;
static std::atomic<int> s_gameThread = 0;
static std::atomic<bool> s_afterSwap = false;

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

static unsigned int swapDetour(void* display, void* surface) {
    auto result = s_swap(display, surface); // сначала показываем кадр
    if (gettid() == s_gameThread) {
        s_afterSwap = true;
        limitFrame(); // потом ждём
    }
    return result;
}

$on_mod(Loaded) {
    auto lib = dlopen("libEGL.so", RTLD_NOW);
    auto address = lib ? dlsym(lib, "eglSwapBuffers") : nullptr;
    if (!address) return;

    s_swap = reinterpret_cast<SwapFn>(address);
    auto result = Mod::get()->hook(
        address, &swapDetour, "eglSwapBuffers",
        tulip::hook::TulipConvention::Default
    );
    if (result.isErr()) log::error("Hook failed: {}", result.unwrapErr());
}

class $modify(cocos2d::CCDirector) {
    void drawScene() {
        s_gameThread = gettid();
        CCDirector::drawScene();
        if (!s_afterSwap) limitFrame(); // запасной вариант
    }
};

class $modify(FpsPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(s_afterSwap ? "FPS" : "FPS old"), this,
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
