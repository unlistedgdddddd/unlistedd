#include "FrameCount.hpp"
#include "Theme.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <fmt/format.h>

using namespace geode::prelude;

namespace ul::frames {
    State& state() {
        static State s;
        return s;
    }

    void reset() { state() = State{}; }

    void tick() { state().frame++; }

    void onButton(bool down) {
        auto& s = state();
        if (down) {
            if (s.down) return;
            s.down = true;
            s.pressStart = s.frame;
            if (s.hasPress) {
                s.lastGap = static_cast<int>(s.frame - s.lastPress);
                s.avgGap = (s.avgGap * s.clicks + s.lastGap) / (s.clicks + 1);
                s.clicks++;
            }
            s.hasPress = true;
            s.lastPress = s.frame;
        } else if (s.down) {
            s.down = false;
            s.lastHold = static_cast<int>(s.frame - s.pressStart);
        }
    }
}

class $modify(ULBaseLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (isPlayer1 && button == 1) ul::frames::onButton(down);
    }
};

class $modify(ULPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* label = nullptr;
    };

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        ul::frames::reset();

        auto label = CCLabelBMFont::create("", "bigFont.fnt");
        label->setScale(.38f);
        label->setAnchorPoint({0.f, 1.f});
        label->setPosition({8.f, CCDirector::get()->getWinSize().height - 8.f});
        label->setColor(ul::LIGHT_GRAY);
        label->setOpacity(210);
        label->setID("frame-count"_spr);
        m_uiLayer->addChild(label, 200);
        m_fields->label = label;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        ul::frames::tick();

        auto label = m_fields->label;
        if (!label) return;
        bool show = Mod::get()->getSettingValue<bool>("frame-count");
        label->setVisible(show);
        if (!show) return;

        auto& s = ul::frames::state();
        int window = static_cast<int>(Mod::get()->getSettingValue<int64_t>("target-window"));
        label->setString(fmt::format(
            "Gap {}f  Hold {}f\nAvg {:.1f}f  Clicks {}", s.lastGap, s.lastHold, s.avgGap, s.clicks
        ).c_str());
        label->setColor(s.hasPress && s.lastGap > 0 && s.lastGap <= window ? ul::ORANGE : ul::LIGHT_GRAY);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        ul::frames::reset();
    }
};
