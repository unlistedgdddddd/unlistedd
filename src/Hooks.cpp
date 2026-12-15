#include "UnlistedMenu.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>

using namespace geode::prelude;

namespace {
    void injectLauncher(CCLayer* layer, CCObject* target, SEL_MenuHandler handler, CCPoint pos) {
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        auto btn = UnlistedMenu::makeLauncher(target, handler);
        btn->setPosition(pos);
        menu->addChild(btn);
        layer->addChild(menu, 100);
    }
}

class $modify(ULMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        injectLauncher(this, this, menu_selector(ULMenuLayer::onUnlistedd), {30.f, 30.f});
        return true;
    }
    void onUnlistedd(CCObject*) { UnlistedMenu::create()->show(); }
};

class $modify(ULPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto win = CCDirector::get()->getWinSize();
        injectLauncher(this, this, menu_selector(ULPauseLayer::onUnlistedd), {win.width - 30.f, 30.f});
    }
    void onUnlistedd(CCObject*) { UnlistedMenu::create()->show(); }
};

class $modify(ULEditorPause, EditorPauseLayer) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorPauseLayer::init(editor)) return false;
        auto win = CCDirector::get()->getWinSize();
        injectLauncher(this, this, menu_selector(ULEditorPause::onUnlistedd), {win.width - 30.f, 30.f});
        return true;
    }
    void onUnlistedd(CCObject*) { UnlistedMenu::create()->show(); }
};
