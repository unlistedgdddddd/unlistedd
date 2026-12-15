#include "UnlistedMenu.hpp"
#include "AutoDeco.hpp"
#include "ClaudeGen.hpp"
#include "Theme.hpp"
#include <fmt/format.h>

using namespace geode::prelude;

namespace {
    CCMenuItemSpriteExtra* makeButton(char const* text, float width, CCObject* target, SEL_MenuHandler handler) {
        auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
        bg->setContentSize({width, 28.f});
        bg->setColor(ul::ORANGE);
        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setScale(.5f);
        label->setPosition({width / 2.f, 14.f});
        bg->addChild(label);
        return CCMenuItemSpriteExtra::create(bg, target, handler);
    }

    CCLabelBMFont* makeLabel(char const* text, float scale, ccColor3B color) {
        auto l = CCLabelBMFont::create(text, "bigFont.fnt");
        l->setScale(scale);
        l->setColor(color);
        return l;
    }
}

UnlistedMenu* UnlistedMenu::create() {
    auto ret = new UnlistedMenu();
    if (ret->initAnchored(380.f, 270.f)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

CCMenuItemSpriteExtra* UnlistedMenu::makeLauncher(CCObject* target, SEL_MenuHandler handler) {
    auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
    bg->setContentSize({34.f, 34.f});
    bg->setColor(ul::ORANGE);
    auto label = CCLabelBMFont::create("u", "bigFont.fnt");
    label->setScale(.7f);
    label->setColor(ul::GRAY);
    label->setPosition({17.f, 17.f});
    bg->addChild(label);
    auto btn = CCMenuItemSpriteExtra::create(bg, target, handler);
    btn->setID("unlistedd-launcher"_spr);
    return btn;
}

bool UnlistedMenu::setup() {
    this->setTitle("unlistedd");
    m_title->setColor(ul::ORANGE);
    m_bgSprite->setColor(ul::GRAY);

    auto add = [&](CCNode* n, CCPoint offset, CCPoint anchor = {.5f, .5f}) {
        n->setAnchorPoint(anchor);
        m_buttonMenu->addChildAtPosition(n, Anchor::Center, offset);
    };

    // ---- Frame Count ----
    add(makeLabel("Frame Count", .55f, ul::LIGHT_GRAY), {-165.f, 82.f}, {0.f, .5f});
    auto toggle = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(UnlistedMenu::onToggleFrames), .65f);
    toggle->toggle(Mod::get()->getSettingValue<bool>("frame-count"));
    add(toggle, {155.f, 82.f});

    // ---- Auto Deco ----
    add(makeLabel("Auto Deco", .55f, ul::LIGHT_GRAY), {-165.f, 50.f}, {0.f, .5f});
    auto slider = Slider::create(this, menu_selector(UnlistedMenu::onDensity), .55f);
    slider->setValue(static_cast<float>(Mod::get()->getSettingValue<double>("deco-density")));
    add(slider, {35.f, 50.f});
    add(makeButton("Decorate", 110.f, this, menu_selector(UnlistedMenu::onAutoDeco)), {110.f, 20.f});

    // ---- Claude Gen ----
    add(makeLabel("Claude Gen", .55f, ul::ORANGE), {-165.f, -10.f}, {0.f, .5f});
    m_input = TextInput::create(330.f, "Describe the look: dark neon city, spiky grass...", "bigFont.fnt");
    m_input->setMaxCharCount(200);
    add(m_input, {0.f, -40.f});
    m_genBtn = makeButton("Generate", 130.f, this, menu_selector(UnlistedMenu::onClaudeGen));
    add(m_genBtn, {0.f, -78.f});

    m_status = makeLabel("Open the editor to use Auto Deco and Claude Gen.", .3f, ul::LIGHT_GRAY);
    add(m_status, {0.f, -108.f});
    return true;
}

void UnlistedMenu::setStatus(std::string const& msg, bool good) {
    m_status->setString(msg.c_str());
    m_status->setColor(good ? ul::ORANGE : ul::LIGHT_GRAY);
    m_status->limitLabelWidth(340.f, .3f, .1f);
}

void UnlistedMenu::onToggleFrames(CCObject* sender) {
    // GD toggles after the callback, so the current state is the old one
    bool wasOn = static_cast<CCMenuItemToggler*>(sender)->isToggled();
    Mod::get()->setSettingValue<bool>("frame-count", !wasOn);
}

void UnlistedMenu::onDensity(CCObject* sender) {
    float v = static_cast<SliderThumb*>(sender)->getValue();
    Mod::get()->setSettingValue<double>("deco-density", std::max(0.05f, v));
}

void UnlistedMenu::onAutoDeco(CCObject*) {
    auto editor = LevelEditorLayer::get();
    if (!editor) return this->setStatus("Auto Deco only works inside the editor.");
    int n = ul::deco::apply(editor, ul::deco::styleFromSettings());
    this->setStatus(n ? fmt::format("Auto Deco placed {} objects. Undo works as usual.", n)
                      : "No exposed block faces found to decorate.", n > 0);
}

void UnlistedMenu::onClaudeGen(CCObject*) {
    auto editor = LevelEditorLayer::get();
    if (!editor) return this->setStatus("Claude Gen only works inside the editor.");
    if (m_busy) return;

    int solids = 0;
    float maxX = 0.f;
    for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!obj) continue;
        maxX = std::max(maxX, obj->getPositionX());
        if (obj->m_objectType == GameObjectType::Solid && !obj->m_isNoTouch) solids++;
    }

    m_busy = true;
    this->setStatus("Asking Claude...");
    Ref<UnlistedMenu> self = this;
    ul::gen::generate(m_input->getString(), solids, maxX, [self, editor](bool ok, ul::deco::Style style, std::string msg) {
        self->m_busy = false;
        if (!ok) return self->setStatus(msg);
        auto live = LevelEditorLayer::get();
        if (!live || live != editor) return self->setStatus("Editor was closed before Claude finished.");
        int n = ul::deco::apply(live, style);
        std::string out = fmt::format("Placed {} objects. {}", n, msg);
        if (!style.palette.empty()) {
            out += " Palette:";
            for (auto const& c : style.palette) out += " " + c;
        }
        self->setStatus(out, true);
    });
}
