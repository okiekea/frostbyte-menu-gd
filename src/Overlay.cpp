#include "Hacks.hpp"

#include <Geode/ui/OverlayManager.hpp>
#include <chrono>

using namespace geode::prelude;

// FPS counter that lives above every scene. Uses real time, so the
// speedhack doesn't distort the reading.
class FpsLabel : public CCLabelBMFont {
    using Clock = std::chrono::steady_clock;
    Clock::time_point m_lastSample = Clock::now();
    int m_frames = 0;

public:
    static FpsLabel* create() {
        auto ret = new FpsLabel();
        if (ret->initWithString("FPS: --", "bigFont.fnt")) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void tick(float) {
        ++m_frames;
        auto now = Clock::now();
        auto elapsed = std::chrono::duration<float>(now - m_lastSample).count();
        if (elapsed >= 0.5f) {
            this->setString(fmt::format("FPS: {}", static_cast<int>(m_frames / elapsed + 0.5f)).c_str());
            m_frames = 0;
            m_lastSample = now;
        }
    }
};

static FpsLabel* s_fpsLabel = nullptr;

void hacks::updateFpsLabel() {
    if (!s_fpsLabel) {
        s_fpsLabel = FpsLabel::create();
        s_fpsLabel->setID("fps-label"_spr);
        s_fpsLabel->setScale(0.4f);
        s_fpsLabel->setAnchorPoint({0.f, 1.f});
        s_fpsLabel->setOpacity(180);
        auto winSize = CCDirector::get()->getWinSize();
        s_fpsLabel->setPosition({5.f, winSize.height - 5.f});
        OverlayManager::get()->addChild(s_fpsLabel, 1000);
        CCDirector::get()->getScheduler()->scheduleSelector(
            schedule_selector(FpsLabel::tick), s_fpsLabel, 0.f, false
        );
    }
    s_fpsLabel->setVisible(hacks::showFps);
}
