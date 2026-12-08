#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "RunState.hpp"
#include <Windows.h>
#include <Geode/utils/Keyboard.hpp>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
using namespace geode::prelude;
namespace {
struct Hotkey {
    WORD key = 0;
    bool ctrl = false, shift = false, alt = false, super = false; bool extended = false; WORD scan = 0;
    static Hotkey current() {
        // Pause and Ctrl+Break are distinct Windows virtual keys. Explicit overrides bypass Geode capture.
        if (Mod::get()->getSettingValue<bool>("force-break")) return {VK_CANCEL, false, false, false, false, true, 0};
        if (Mod::get()->getSettingValue<bool>("force-pause")) return {VK_PAUSE, false, false, false, false, false, 0};
        auto binds = Mod::get()->getSettingValue<std::vector<geode::Keybind>>("discord-hotkey");
        if (binds.empty()) return {};
        auto const& bind = binds.front();
        int code = static_cast<int>(bind.key);
        // Geode uses US positional key labels. Preserve the physical key.
        WORD scan = 0;
        constexpr char rows[] = "QWERTYUIOPASDFGHJKLZXCVBNM";
        constexpr WORD scans[] = {0x10,0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,0x1e,0x1f,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x2c,0x2d,0x2e,0x2f,0x30,0x31,0x32};
        for (size_t i = 0; i < sizeof(rows)-1; ++i) if (code == rows[i]) scan = scans[i];
        if (code >= '1' && code <= '9') scan = static_cast<WORD>(code - '1' + 2);
        if (code == '0') scan = 0x0b;
        switch (bind.key) {
            case cocos2d::KEY_Semicolon: scan = 0x27; code = VK_OEM_1; break;
            case cocos2d::KEY_Apostrophe: scan = 0x28; code = VK_OEM_7; break;
            case cocos2d::KEY_GraveAccent: scan = 0x29; code = VK_OEM_3; break;
            case cocos2d::KEY_LeftBracket: scan = 0x1a; code = VK_OEM_4; break;
            case cocos2d::KEY_RightBracket: scan = 0x1b; code = VK_OEM_6; break;
            case cocos2d::KEY_Backslash: scan = 0x2b; code = VK_OEM_5; break;
            case cocos2d::KEY_Slash: scan = 0x35; code = VK_OEM_2; break;
            case cocos2d::KEY_OEMEqual: scan = 0x0d; code = VK_OEM_PLUS; break;
            case cocos2d::KEY_World1: scan = 0x56; code = VK_OEM_102; break;
            default: break;
        }
        if (code == VK_OEM_COMMA) scan = 0x33;
        if (code == VK_OEM_PERIOD) scan = 0x34;
        if (code == VK_OEM_MINUS) scan = 0x0c;
        if (code == VK_OEM_PLUS) scan = 0x0d;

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
        return {static_cast<WORD>(code), bool(mods & geode::KeyboardModifier::Control), bool(mods & geode::KeyboardModifier::Shift), bool(mods & geode::KeyboardModifier::Alt), bool(mods & geode::KeyboardModifier::Super), extended, scan};
    }
    bool tapNow(bool legacy) const {
        if (!key) { log::warn("Dynamic Deafen: no valid hotkey"); return false; }
        // Pause has an E1 scan sequence that ordinary scan-code injection cannot represent.
        // Try virtual-key-only injection, or the legacy keyboard API if selected.
        if (key == VK_PAUSE || key == VK_CANCEL) {
            bool addCtrl = key == VK_CANCEL && !(GetAsyncKeyState(VK_CONTROL) & 0x8000);
            auto send = [&](WORD vk, DWORD flags) {
                if (legacy) { keybd_event(static_cast<BYTE>(vk), 0, flags, 0); return true; }
                INPUT input{}; input.type = INPUT_KEYBOARD; input.ki.wVk = vk; input.ki.dwFlags = flags;
                auto count = SendInput(1, &input, sizeof(input));
                if (!count) log::warn("Pause/Break injection failed: {}", GetLastError());
                return count == 1;
            };
            if (addCtrl && !send(VK_LCONTROL, 0)) return false;
            DWORD flags = key == VK_CANCEL ? KEYEVENTF_EXTENDEDKEY : 0;
            bool down = send(key, flags);
            // Give Discord time to observe the special key before releasing it.
            if (down) Sleep(15);
            bool up = send(key, flags | KEYEVENTF_KEYUP);
            bool released = !addCtrl || send(VK_LCONTROL, KEYEVENTF_KEYUP);
            log::info("Pause/Break test: VK={} legacy={} down={} up={}", key, legacy, down, up);
            return down && up && released;
        }
        std::vector<INPUT> events;
        std::vector<WORD> modifiers;
        auto append = [&](WORD k, bool up) { INPUT e{}; e.type = INPUT_KEYBOARD; e.ki.wVk = k; if (k == VK_PAUSE) e.ki.wScan = 0x45; if (k == VK_CANCEL) e.ki.wScan = 0x46; e.ki.dwFlags = (up ? KEYEVENTF_KEYUP : 0) | (((k == key && extended) || k == VK_LWIN || k == VK_RWIN) ? KEYEVENTF_EXTENDEDKEY : 0); if (k == key && scan) { e.ki.wVk = 0; e.ki.wScan = scan; e.ki.dwFlags |= KEYEVENTF_SCANCODE; } events.push_back(e); };
        auto mod = [&](WORD k, bool enabled) { if (enabled && !(GetAsyncKeyState(k) & 0x8000)) { modifiers.push_back(k); append(k,false); } };
        mod(VK_CONTROL,ctrl); mod(VK_SHIFT,shift); mod(VK_MENU,alt); mod(VK_LWIN,super);
        append(key,false); append(key,true);
        for (auto it=modifiers.rbegin();it!=modifiers.rend();++it) append(*it,true);
        log::info("Dynamic Deafen: sending VK={} scan={} events={}",key,scan,events.size());
        auto sent = SendInput(static_cast<UINT>(events.size()),events.data(),sizeof(INPUT));
        if (sent != events.size()) { log::warn("Discord hotkey injection incomplete: {} / {}",sent,events.size()); log::warn("SendInput error: {}",GetLastError()); return false; }
        log::info("Dynamic Deafen: SendInput accepted {} events",sent);
        return true;
    }
};
// One persistent FIFO worker, never touching game objects or settings.
// Drain queued key presses before joining on shutdown.
class HotkeyWorker {
    struct Job { Hotkey key; bool legacy; bool test; bool desired; };
    std::mutex mutex;
    std::condition_variable cv;
    std::deque<Job> queue;
    bool stopping = false;
    bool applied = false;
    Hotkey appliedKey;
    bool appliedLegacy = false;
    std::thread worker;
    void loop() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        for (;;) {
            Job job;
            {
                std::unique_lock lock(mutex);
                cv.wait(lock, [&]{ return stopping || !queue.empty(); });
                if (queue.empty() && stopping) break;
                job = queue.front(); queue.pop_front();
            }
            if (job.test) { job.key.tapNow(job.legacy); continue; }
            if (job.desired == applied) continue;
            if (job.desired) {
                if (job.key.tapNow(job.legacy)) {
                    applied = true; appliedKey = job.key; appliedLegacy = job.legacy;
                }
            } else if (appliedKey.tapNow(appliedLegacy)) applied = false;
        }
        if (applied) appliedKey.tapNow(appliedLegacy);
    }
public:
    HotkeyWorker() : worker([this]{ loop(); }) {}
    ~HotkeyWorker() {
        { std::lock_guard lock(mutex); stopping = true; }
        cv.notify_one();
        if (worker.joinable()) worker.join();
    }
    void submit(Hotkey key, bool legacy, bool desired, bool test = false) {
        { std::lock_guard lock(mutex); queue.push_back({key, legacy, test, desired}); }
        cv.notify_one();
    }
};
HotkeyWorker& hotkeyWorker() { static HotkeyWorker worker; return worker; }
}
class $modify(DynamicDeafenLayer, PlayLayer) {
    struct Fields { RunState run; bool owned = false; bool pending = true; Hotkey key; };
    void releaseDeafen() {
        if (m_fields->owned) {
            hotkeyWorker().submit({}, false, false);
            m_fields->owned = false;
        }
    }
    void stopRun() {
        m_fields->run.stop(); m_fields->pending = false; releaseDeafen();
    }
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level,dontCreateObjects)) return false;
        m_fields->pending = true;
        if (Mod::get()->getSettingValue<bool>("test-hotkey")) {
            log::info("Dynamic Deafen: entry hotkey test");
            hotkeyWorker().submit(Hotkey::current(), Mod::get()->getSettingValue<bool>("legacy-pause"), false, true);
        }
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
            log::info("Dynamic Deafen: start={} target={} enabled={} practice={} startpos={}", start, m_fields->run.target, m->getSettingValue<bool>("enabled"), m_isPracticeMode, m_startPosObject != nullptr);
            m_fields->pending = false;
        }
        PlayLayer::postUpdate(dt);
        if (!m->getSettingValue<bool>("enabled") || (m_isPracticeMode && !m->getSettingValue<bool>("practice")) || m_levelSettings->m_platformerMode) {
            releaseDeafen(); return;
        }
        if (m_player1 && !m_player1->m_isDead && !m_fields->owned && m_fields->run.reached(getCurrentPercent())) {
            log::info("Dynamic Deafen: threshold reached at {}",getCurrentPercent());
            m_fields->key = Hotkey::current();
            m_fields->run.stop();
            if (m_fields->key.key) {
                hotkeyWorker().submit(m_fields->key, m->getSettingValue<bool>("legacy-pause"), true);
                m_fields->owned = true;
            }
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

#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>

class $modify(DynamicDeafenPause, PauseLayer) {
    void onDynamicDeafenSettings(CCObject*) {
        geode::openSettingsPopup(Mod::get());
    }
    void customSetup() {
        PauseLayer::customSetup();
        if (this->getChildByID("dynamic-deafen-pause-menu"_spr)) return;
        auto logo = geode::createModLogo(Mod::get());
        if (!logo) return;
        auto size = logo->getContentSize();
        if (size.width <= 0 || size.height <= 0) return;
        logo->setScale(32.f / (size.width > size.height ? size.width : size.height));
        auto button = CCMenuItemSpriteExtra::create(logo, this, menu_selector(DynamicDeafenPause::onDynamicDeafenSettings));
        button->setID("dynamic-deafen-settings-button"_spr);
        auto menu = CCMenu::create();
        menu->setID("dynamic-deafen-pause-menu"_spr);
        auto win = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({win.width - 25.f, 25.f});
        button->setPosition({0.f, 0.f});
        menu->addChild(button);
        this->addChild(menu, 100);
    }
};
