#pragma once
#include <Geode/Geode.hpp>

class UnlistedMenu : public geode::Popup<> {
protected:
    cocos2d::CCLabelBMFont* m_status = nullptr;
    geode::TextInput* m_input = nullptr;
    CCMenuItemSpriteExtra* m_genBtn = nullptr;
    bool m_busy = false;

    bool setup() override;
    void setStatus(std::string const& msg, bool good = false);
    void onToggleFrames(cocos2d::CCObject*);
    void onDensity(cocos2d::CCObject*);
    void onAutoDeco(cocos2d::CCObject*);
    void onClaudeGen(cocos2d::CCObject*);

public:
    static UnlistedMenu* create();
    // Small launcher button used on the main menu, pause menu and editor pause menu.
    static CCMenuItemSpriteExtra* makeLauncher(cocos2d::CCObject* target, cocos2d::SEL_MenuHandler handler);
};
