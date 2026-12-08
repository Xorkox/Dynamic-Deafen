#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "RunState.hpp"
#include <Windows.h>
#include <Geode/utils/Keyboard.hpp>
#include <vector>
using namespace geode::prelude;
namespace {
struct Hotkey {
    WORD key = 0;
    bool ctrl = false, shift = false, alt = false, super = false; bool extended = false;
    static Hotkey current() {
        auto binds = Mod::get()->getSettingValue<std::vector<geode::Keybind>>("discord-hotkey");
        if (binds.empty()) return {};
        auto const& bind = binds.front();
        int code = static_cast<int>(bind.key);
        bool extended = false;
        switch (bind.key) {
            case cocos2d::KEY_ArrowUp: code = VK_UP; break;
            case cocos2d::KEY_ArrowDown: code = VK_DOWN; break;
            case cocos2d::KEY_ArrowLeft: code = VK_LEFT; break;
            case cocos2d::KEY_ArrowRight: code = VK_RIGHT; break;
            case cocos2d::KEY_NumEnter: code = VK_RETURN; extended = true; break;
            default: break;
        }
        if (code <= 0 || code > 0xFE) return {};
        extended = extended || (code >= VK_PRIOR && code <= VK_DOWN) || code == VK_INSERT || code == VK_DELETE || code == VK_DIVIDE || code == VK_RCONTROL || code == VK_RMENU;
        auto mods = bind.modifiers.value;
        return {static_cast<WORD>(code), bool(mods & geode::KeyboardModifier::Control), bool(mods & geode::KeyboardModifier::Shift), bool(mods & geode::KeyboardModifier::Alt), bool(mods & geode::KeyboardModifier::Super), extended};
    }
    bool tap() const {
        if (!key) return false;
        std::vector<INPUT> events;
        std::vector<WORD> modifiers;
        auto append = [&](WORD k, bool up) { INPUT e{}; e.type = INPUT_KEYBOARD; e.ki.wVk = k; e.ki.dwFlags = (up ? KEYEVENTF_KEYUP : 0) | (((k == key && extended) || k == VK_LWIN || k == VK_RWIN) ? KEYEVENTF_EXTENDEDKEY : 0); events.push_back(e); };
        auto mod = [&](WORD k, bool enabled) { if (enabled && !(GetAsyncKeyState(k) & 0x8000)) { modifiers.push_back(k); append(k,false); } };
        mod(VK_CONTROL,ctrl); mod(VK_SHIFT,shift); mod(VK_MENU,alt); mod(VK_LWIN,super);
        append(key,false); append(key,true);
        for (auto it=modifiers.rbegin();it!=modifiers.rend();++it) append(*it,true);
        auto sent = SendInput(static_cast<UINT>(events.size()),events.data(),sizeof(INPUT));
        if (sent != events.size()) { log::warn("Discord hotkey injection incomplete: {} / {}",sent,events.size()); return false; }
        return true;
    }
};
}
class $modify(DynamicDeafenLayer, PlayLayer) {
    struct Fields { RunState run; bool owned = false; bool pending = true; Hotkey key; };
    void releaseDeafen() {
        if (m_fields->owned && m_fields->key.tap()) m_fields->owned = false;
    }
    void stopRun() {
        m_fields->run.stop(); m_fields->pending = false; releaseDeafen();
    }
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level,dontCreateObjects)) return false;
        m_fields->pending = true;
        return true;
    }
    void resetLevel() {
        stopRun();
        PlayLayer::resetLevel();
        m_fields->pending = true;
    }
    void postUpdate(float dt) {
        // Sample before advancing this frame, including after a StartPos switch/reset.
        auto m = Mod::get();
        if (m_fields->pending && m_player1) {
            float start = getCurrentPercent();
            m_fields->run.begin(start, m_startPosObject != nullptr || (m_isPracticeMode && start > 0.01f), m->getSettingValue<double>("normal"), m->getSettingValue<double>("offset"));
            m_fields->pending = false;
        }
        PlayLayer::postUpdate(dt);
        if (!m->getSettingValue<bool>("enabled") || (m_isPracticeMode && !m->getSettingValue<bool>("practice")) || m_levelSettings->m_platformerMode) {
            releaseDeafen(); return;
        }
        if (m_player1 && !m_player1->m_isDead && !m_fields->owned && m_fields->run.reached(getCurrentPercent())) {
            m_fields->key = Hotkey::current();
            if (m_fields->key.tap()) { m_fields->owned = true; m_fields->run.stop(); }
        }
    }
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player,object);
        if ((m_player1 && m_player1->m_isDead) || (m_player2 && m_player2->m_isDead)) stopRun();
    }
    void levelComplete() { stopRun(); PlayLayer::levelComplete(); }
    void onQuit() { stopRun(); PlayLayer::onQuit(); }
    void togglePracticeMode(bool practice) { stopRun(); PlayLayer::togglePracticeMode(practice); m_fields->pending = true; }
};
