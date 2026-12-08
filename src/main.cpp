#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "RunState.hpp"
#include <Windows.h>
#include <vector>
using namespace geode::prelude;
namespace {
struct Hotkey {
    WORD key = VK_F10;
    bool ctrl = true, shift = true, alt = false;
    static Hotkey current() {
        auto m = Mod::get();
        return {static_cast<WORD>(VK_F1 + m->getSettingValue<int64_t>("key") - 1), m->getSettingValue<bool>("ctrl"), m->getSettingValue<bool>("shift"), m->getSettingValue<bool>("alt")};
    }
    bool tap() const {
        std::vector<INPUT> events;
        std::vector<WORD> modifiers;
        auto append = [&](WORD k, bool up) { INPUT e{}; e.type = INPUT_KEYBOARD; e.ki.wVk = k; e.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0; events.push_back(e); };
        auto mod = [&](WORD k, bool enabled) { if (enabled && !(GetAsyncKeyState(k) & 0x8000)) { modifiers.push_back(k); append(k,false); } };
        mod(VK_CONTROL,ctrl); mod(VK_SHIFT,shift); mod(VK_MENU,alt);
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
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level,useReplay,dontCreateObjects)) return false;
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
