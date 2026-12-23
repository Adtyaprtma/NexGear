#include "InputEngine.hpp"
#include "DeviceManager.hpp"
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <set>
#include <thread>

namespace engine {
static HHOOK mouseHook, keyHook;
static int baseSpeed = 10, currentSpeed = 10;
// id sumber: 0..kButtons-1 = mouse, kKey + vk = keyboard
constexpr int kKey = 1000;
static std::set<int> swallowed;  // "down" yang ditelan, "up"-nya juga harus ditelan
static DWORD lastUp[kButtons];
static int layerSource = -1, sniperSource = -1, holdSource = -1;
static std::jthread macro;
static std::string toggled;
static LARGE_INTEGER qpcFreq{};

struct HookTimer {
    LARGE_INTEGER start{};
    HookTimer() {
        if (!qpcFreq.QuadPart) QueryPerformanceFrequency(&qpcFreq);
        QueryPerformanceCounter(&start);
    }
    ~HookTimer() {
        LARGE_INTEGER end{};
        QueryPerformanceCounter(&end);
        if (!qpcFreq.QuadPart) return;
        double us = (double)(end.QuadPart - start.QuadPart) * 1'000'000.0 / (double)qpcFreq.QuadPart;
        g_app.lastHookUs = us;
        if (us > g_app.hookPeakAccumUs) g_app.hookPeakAccumUs = us;
        g_app.eventsInWindow++;
        ULONGLONG now = GetTickCount64();
        if (!g_app.telemetryTick) g_app.telemetryTick = now;
        if (now - g_app.telemetryTick >= 1000) {
            g_app.eventsPerSec = g_app.eventsInWindow;
            g_app.hookPeakUs = g_app.hookPeakAccumUs;
            g_app.eventsInWindow = 0;
            g_app.hookPeakAccumUs = 0.0;
            g_app.telemetryTick = now;
        }
    }
};

static void key(int vk, bool down) {
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = (WORD)vk;
    in.ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    bool extended = (vk >= 0x21 && vk <= 0x2E) || vk == VK_LWIN || (vk >= 0xAD && vk <= 0xB3);
    in.ki.dwFlags = (down ? 0 : KEYEVENTF_KEYUP) | (extended ? KEYEVENTF_EXTENDEDKEY : 0);
    SendInput(1, &in, sizeof in);
}

// detach, bukan join: thread makro bisa sedang menunggu hook kita di dalam SendInput.
static void stopMacro() {
    if (macro.joinable()) { macro.request_stop(); macro.detach(); }
    holdSource = -1;
    toggled.clear();
}

static void playMacro(std::vector<Step> steps, bool repeat) {
    macro = std::jthread([steps = std::move(steps), repeat](std::stop_token stop) {
        std::mutex m;
        std::condition_variable_any cv;
        std::unique_lock lock(m);
        auto pause = [&](int ms) { cv.wait_for(lock, stop, std::chrono::milliseconds(ms), [] { return false; }); };
        bool held[256]{};
        do {
            for (auto& s : steps) {
                pause(s.delayMs);
                if (stop.stop_requested()) break;
                key(s.vk, s.down);
                held[s.vk & 0xFF] = s.down;
            }
            if (repeat) pause(30);  // cegah loop tanpa jeda
        } while (repeat && !stop.stop_requested());
        for (int vk = 0; vk < 256; vk++)
            if (held[vk]) key(vk, false);  // jangan tinggalkan tombol tertekan
    });
}

void stopActiveMacro() { stopMacro(); }

void restoreSpeed() {
    if (currentSpeed != baseSpeed)
        SystemParametersInfoW(SPI_SETMOUSESPEED, 0, (PVOID)(INT_PTR)baseSpeed, 0);
}

void applySensitivity() {
    float mult = 1.0f;
    if (!g_app.enginePaused() && g_app.connected)
        mult = sniperSource >= 0 ? g_app.profile().sniper : g_app.profile().sens;
    int speed = std::clamp((int)std::lround(baseSpeed * mult), 1, 20);
    if (speed == currentSpeed) return;
    // shortcut: kecepatan pointer Windows (1..20) berlaku untuk semua mouse; DPI per perangkat butuh driver.
    SystemParametersInfoW(SPI_SETMOUSESPEED, 0, (PVOID)(INT_PTR)speed, 0);  // flag 0 = tidak disimpan permanen
    currentSpeed = speed;
}

void kill() {
    stopMacro();
    g_app.suspended = true;
    g_app.recording = g_app.detecting = false;
    layerSource = sniperSource = -1;
    applySensitivity();
    g_app.logEvent("KILL SWITCH ditekan - engine dihentikan");
    notify("KILL SWITCH - engine dihentikan");
}

static void run(const std::string& action, int source) {
    auto [kind, arg] = splitAction(action);
    bool canHold = source >= kKey || source < kWheelUp;
    if (action == "layer") { if (canHold) { layerSource = source; notify("Layer aktif"); } }
    else if (action == "sniper") {
        if (canHold) { sniperSource = source; applySensitivity(); notify("Sniper mode"); }
    } else if (kind == "profile" || kind == "run") postAction(action);
    else if (kind == "toggle" && toggled == arg) stopMacro();
    else if (!kind.empty()) {
        stopMacro();
        bool repeat = kind == "toggle" || (kind == "hold" && canHold);
        if (kind == "toggle") toggled = arg;
        if (kind == "hold" && canHold) holdSource = source;
        playMacro(g_app.cfg.macros[arg], repeat);
    } else if (auto keys = parseCombo(action)) {
        for (int vk : *keys) key(vk, true);
        for (auto it = keys->rbegin(); it != keys->rend(); ++it) key(*it, false);
    }
}

static void release(int source) {
    if (source == layerSource) { layerSource = -1; notify("Layer nonaktif"); }
    if (source == sniperSource) { sniperSource = -1; applySensitivity(); }
    if (source == holdSource) stopMacro();
}

static bool ownWindowActive() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}

// Dipanggil sebelum remap, jadi tombol yang di-remap / diblokir tetap terlihat di tester.
static void trackKey(const KBDLLHOOKSTRUCT& e, bool down) {
    int id = e.vkCode & 0xFF;
    bool extended = e.flags & LLKHF_EXTENDED;
    if (id == VK_RETURN && extended) id = 0x0E;
    else if (!extended) {  // numpad saat NumLock mati mengirim kode navigasi tanpa flag extended
        switch (id) {
            case VK_INSERT: id = 0x60; break;  case VK_END: id = 0x61; break;
            case VK_DOWN: id = 0x62; break;    case VK_NEXT: id = 0x63; break;
            case VK_LEFT: id = 0x64; break;    case VK_CLEAR: id = 0x65; break;
            case VK_RIGHT: id = 0x66; break;   case VK_HOME: id = 0x67; break;
            case VK_UP: id = 0x68; break;      case VK_PRIOR: id = 0x69; break;
            case VK_DELETE: id = 0x6E; break;
        }
    }
    g_app.input.keyDown[id] = down;
    g_app.input.keyTested[id] = true;
    if (down) g_app.input.keyHit[id] = GetTickCount64();
}

static LRESULT CALLBACK onMouse(int code, WPARAM msg, LPARAM lp) {
    HookTimer timer;
    auto* e = reinterpret_cast<MSLLHOOKSTRUCT*>(lp);
    int b = -1;
    bool down = false;
    if (code == HC_ACTION && !(e->flags & LLMHF_INJECTED)) {
        switch (msg) {
            case WM_LBUTTONDOWN: down = true; [[fallthrough]];
            case WM_LBUTTONUP:   b = 0; break;
            case WM_RBUTTONDOWN: down = true; [[fallthrough]];
            case WM_RBUTTONUP:   b = 1; break;
            case WM_MBUTTONDOWN: down = true; [[fallthrough]];
            case WM_MBUTTONUP:   b = 2; break;
            case WM_XBUTTONDOWN: down = true; [[fallthrough]];
            case WM_XBUTTONUP:   b = HIWORD(e->mouseData) == XBUTTON1 ? 3 : 4; break;
            case WM_MOUSEWHEEL:  down = true; b = (short)HIWORD(e->mouseData) > 0 ? kWheelUp : kWheelUp + 1; break;
        }
    }
    if (b < 0) return CallNextHookEx(nullptr, code, msg, lp);
    g_app.input.mouseDown[b] = down && b < kWheelUp;
    g_app.input.mouseTested[b] = true;
    if (down) g_app.input.mouseHit[b] = GetTickCount64();

    if (!down) {
        lastUp[b] = e->time;
        release(b);
        if (swallowed.erase(b)) return 1;
        return CallNextHookEx(nullptr, code, msg, lp);
    }
    // shortcut: isolasi memakai "mouse yang terakhir bergerak"; isolasi pasti butuh driver (mis. Interception).
    if (!g_app.enginePaused() && !g_app.detecting && g_app.connected && g_app.fromTarget) {
        if (g_app.cfg.clickGuard && b < kWheelUp && isBounce(e->time, lastUp[b], g_app.cfg.guardMs)) {
            swallowed.insert(b);
            return 1;
        }
        const Profile& p = g_app.profile();
        const std::string& action = layerSource >= 0 && !p.layer[b].empty() ? p.layer[b] : p.map[b];
        // Klik kiri/kanan selalu normal di jendela NexGear, supaya salah mapping bisa diperbaiki.
        if (validAction(action, g_app.cfg) && !(b < 2 && ownWindowActive())) {
            if (b < kWheelUp) swallowed.insert(b);
            run(action, b);
            return 1;
        }
    }
    return CallNextHookEx(nullptr, code, msg, lp);
}

static bool isKillCombo(int vk, bool down) {
    return down && vk == VK_ESCAPE && (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000);
}

static void record(int vk, bool down, DWORD time) {
    if (!g_app.recording || g_app.recorded.size() >= 500) return;
    static DWORD prev;
    int delay = g_app.recorded.empty() ? 0 : (int)std::min<DWORD>(time - prev, 5000);
    prev = time;
    g_app.recorded.push_back({vk, down, delay});
}

void onOwnKey(const RAWKEYBOARD& key) {
    bool down = !(key.Flags & RI_KEY_BREAK), extended = key.Flags & RI_KEY_E0;
    int vk = key.VKey;  // Raw Input tidak membedakan kiri/kanan
    if (vk == VK_SHIFT) vk = key.MakeCode == 0x36 ? VK_RSHIFT : VK_LSHIFT;
    if (vk == VK_CONTROL) vk = extended ? VK_RCONTROL : VK_LCONTROL;
    if (vk == VK_MENU) vk = extended ? VK_RMENU : VK_LMENU;
    KBDLLHOOKSTRUCT e{};
    e.vkCode = vk;
    e.flags = extended ? LLKHF_EXTENDED : 0;
    trackKey(e, down);
    if (isKillCombo(vk, down)) { kill(); return; }
    record(vk, down, GetTickCount());
    if (!down) {  // tombol yang ditahan bisa dilepas di jendela ini
        release(kKey + vk);
        swallowed.erase(kKey + vk);
    }
}

static LRESULT CALLBACK onKey(int code, WPARAM msg, LPARAM lp) {
    HookTimer timer;
    auto* e = reinterpret_cast<KBDLLHOOKSTRUCT*>(lp);
    if (code == HC_ACTION && !(e->flags & LLKHF_INJECTED)) {
        bool down = msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN;
        trackKey(*e, down);
        if (isKillCombo((int)e->vkCode, down)) {
            kill();
            return 1;
        }
        if (!ownWindowActive()) record((int)e->vkCode, down, e->time);
        int source = kKey + (int)e->vkCode;
        if (!down) {
            release(source);
            if (swallowed.erase(source)) return 1;
        } else if (swallowed.count(source)) {
            return 1;  // auto-repeat
        } else if (!g_app.enginePaused() && !g_app.recording && !g_app.detecting && g_app.kbConnected &&
                   !ownWindowActive()) {
            for (auto& [name, action] : g_app.profile().keys)
                if (sourceKey(name) == (int)e->vkCode && validAction(action, g_app.cfg) &&
                    devices::keyFromTarget((int)e->vkCode, true)) {
                    swallowed.insert(source);
                    run(action, source);
                    return 1;
                }
        }
    }
    return CallNextHookEx(nullptr, code, msg, lp);
}

bool start() {
    SystemParametersInfoW(SPI_GETMOUSESPEED, 0, &baseSpeed, 0);
    currentSpeed = baseSpeed;
    mouseHook = SetWindowsHookExW(WH_MOUSE_LL, onMouse, GetModuleHandleW(nullptr), 0);
    keyHook = SetWindowsHookExW(WH_KEYBOARD_LL, onKey, GetModuleHandleW(nullptr), 0);
    return mouseHook && keyHook;
}

void stop() {
    if (mouseHook) UnhookWindowsHookEx(mouseHook);
    if (keyHook) UnhookWindowsHookEx(keyHook);
    macro = {};  // hook sudah dilepas, aman ditunggu sampai tombol makro terlepas
    g_app.suspended = true;
    applySensitivity();
}
}
