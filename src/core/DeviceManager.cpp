#include "DeviceManager.hpp"
#include "InputEngine.hpp"
#include <cwchar>
#include <deque>

namespace devices {
struct KeyEvent { int vk; bool down, target; DWORD time; };
static std::vector<Device> all;
static std::deque<KeyEvent> keys;
static HANDLE last = nullptr;
static HWND window;
static bool keyboardRaw = true;

static int hexAfter(const wchar_t* name, const wchar_t* tag) {
    const wchar_t* p = wcsstr(name, tag);
    return p ? (int)wcstol(p + wcslen(tag), nullptr, 16) : 0;
}

bool isPaired(const Device& d) {
    const Config& c = g_app.cfg;
    int vid = d.keyboard ? c.kbVid : c.vid, pid = d.keyboard ? c.kbPid : c.pid;
    return vid && d.vid == vid && d.pid == pid;
}

void updateKeyboardRaw() {
    bool need = GetForegroundWindow() == window || g_app.detecting ||
                (g_app.kbConnected && !g_app.profile().keys.empty());
    if (need == keyboardRaw) return;
    RAWINPUTDEVICE rid{0x01, 0x06, need ? (DWORD)(RIDEV_INPUTSINK | RIDEV_DEVNOTIFY) : (DWORD)RIDEV_REMOVE,
                       need ? window : nullptr};
    if (RegisterRawInputDevices(&rid, 1, sizeof rid)) keyboardRaw = need;
}

static std::string toUtf8(const wchar_t* wstr) {
    if (!wstr || !*wstr) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, wstr, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 1) return {};
    std::string out(len - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr, -1, out.data(), len, nullptr, nullptr);
    return out;
}

static std::string detectInterface(const wchar_t* name) {
    if (wcsstr(name, L"BTH") || wcsstr(name, L"bth") || wcsstr(name, L"Bluetooth")) return "Bluetooth";
    if (wcsstr(name, L"ACPI")) return "Internal (PS/2 / I2C)";
    if (wcsstr(name, L"USB") || wcsstr(name, L"usb")) return "USB / 2.4GHz Receiver";
    return "HID";
}

void refresh() {
    all.clear();
    UINT n = 0;
    GetRawInputDeviceList(nullptr, &n, sizeof(RAWINPUTDEVICELIST));
    std::vector<RAWINPUTDEVICELIST> raw(n);
    UINT got = n ? GetRawInputDeviceList(raw.data(), &n, sizeof(RAWINPUTDEVICELIST)) : 0;
    if (got == (UINT)-1) got = 0;
    for (UINT i = 0; i < got; i++) {
        if (raw[i].dwType != RIM_TYPEMOUSE && raw[i].dwType != RIM_TYPEKEYBOARD) continue;
        wchar_t name[512]{};
        UINT len = 511;
        if (GetRawInputDeviceInfoW(raw[i].hDevice, RIDI_DEVICENAME, name, &len) == (UINT)-1) continue;
        int vid = hexAfter(name, L"VID_"), pid = hexAfter(name, L"PID_");
        if (!vid) continue;

        Device d;
        d.handle = raw[i].hDevice;
        d.vid = vid;
        d.pid = pid;
        d.keyboard = raw[i].dwType == RIM_TYPEKEYBOARD;
        d.interfaceType = detectInterface(name);
        d.instancePath = toUtf8(name);

        RID_DEVICE_INFO info{};
        info.cbSize = sizeof(info);
        UINT infoSize = sizeof(info);
        if (GetRawInputDeviceInfoW(raw[i].hDevice, RIDI_DEVICEINFO, &info, &infoSize) != (UINT)-1) {
            if (!d.keyboard && info.dwType == RIM_TYPEMOUSE) {
                d.buttons = info.mouse.dwNumberOfButtons;
                d.sampleRate = info.mouse.dwSampleRate;
                d.hasHorizWheel = info.mouse.fHasHorizontalWheel != FALSE;
            } else if (d.keyboard && info.dwType == RIM_TYPEKEYBOARD) {
                d.kbType = info.keyboard.dwType;
                d.kbSubType = info.keyboard.dwSubType;
                d.kbMode = info.keyboard.dwKeyboardMode;
                d.functionKeys = info.keyboard.dwNumberOfFunctionKeys;
                d.indicators = info.keyboard.dwNumberOfIndicators;
                d.totalKeys = info.keyboard.dwNumberOfKeysTotal;
            }
        }
        all.push_back(std::move(d));
    }
    bool prevMouse = g_app.connected, prevKb = g_app.kbConnected;
    g_app.connected = g_app.kbConnected = false;
    for (auto& d : all)
        if (isPaired(d)) (d.keyboard ? g_app.kbConnected : g_app.connected) = true;
    if (prevMouse != g_app.connected) g_app.mouseId = deviceId(false, g_app.cfg.vid, g_app.cfg.pid);
    if (prevKb != g_app.kbConnected) g_app.kbId = deviceId(true, g_app.cfg.kbVid, g_app.cfg.kbPid);
    if (prevMouse != g_app.connected) g_app.mouseSource = g_app.connected ? Source::Paired : Source::Internal;
    if (prevKb != g_app.kbConnected) g_app.kbSource = g_app.kbConnected ? Source::Paired : Source::Internal;
    if (prevMouse != g_app.connected)
        g_app.logEvent(g_app.connected ? "Mouse terhubung" : "Mouse terputus");
    if (prevKb != g_app.kbConnected)
        g_app.logEvent(g_app.kbConnected ? "Keyboard terhubung" : "Keyboard terputus");
    if (!g_app.connected) g_app.fromTarget = false;
}

void pair(const Device& d) {
    Device copy = d;  // refresh() mengganti isi daftar
    (copy.keyboard ? g_app.cfg.kbVid : g_app.cfg.vid) = copy.vid;
    (copy.keyboard ? g_app.cfg.kbPid : g_app.cfg.pid) = copy.pid;
    g_app.detecting = false;
    g_app.deviceChanged = true;
    refresh();
    if (!copy.keyboard) g_app.fromTarget = true;
    char msg[64];
    std::snprintf(msg, sizeof(msg), "Paired %s (0x%04X:0x%04X)",
                  copy.keyboard ? "Keyboard" : "Mouse", copy.vid, copy.pid);
    g_app.logEvent(msg);
    notify(copy.keyboard ? "Keyboard terpasang" : "Mouse terpasang");
}

void start(HWND hwnd) {
    window = hwnd;
    RAWINPUTDEVICE rid[2] = {{0x01, 0x02, RIDEV_INPUTSINK | RIDEV_DEVNOTIFY, hwnd},
                             {0x01, 0x06, RIDEV_INPUTSINK | RIDEV_DEVNOTIFY, hwnd}};
    if (!RegisterRawInputDevices(rid, 2, sizeof rid[0])) g_app.error = "Raw Input gagal didaftarkan";
    refresh();
}

void onInput(HRAWINPUT input, bool foreground) {
    RAWINPUT raw;
    UINT size = sizeof raw;
    if (GetRawInputData(input, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) == (UINT)-1) return;
    const Device* device = nullptr;
    for (auto& d : all)
        if (d.handle == raw.header.hDevice && d.keyboard == (raw.header.dwType == RIM_TYPEKEYBOARD)) device = &d;

    Source source = !device ? Source::Internal : isPaired(*device) ? Source::Paired : Source::Other;

    std::string id = device ? deviceId(device->keyboard, device->vid, device->pid) : "";

    if (raw.header.dwType == RIM_TYPEKEYBOARD) {
        int vk = raw.data.keyboard.VKey;
        bool down = !(raw.data.keyboard.Flags & RI_KEY_BREAK);
        if (!raw.header.hDevice || vk >= 255) return;  // input buatan software
        g_app.kbSource = source;
        g_app.kbId = id;
        if (g_app.detecting && down && device && vk != VK_ESCAPE) { pair(*device); return; }
        if (foreground) engine::onOwnKey(raw.data.keyboard);
        keys.push_back({vk, down, device && isPaired(*device), GetTickCount()});
        if (keys.size() > 32) keys.pop_front();
        return;
    }
    const USHORT pairButtons = RI_MOUSE_BUTTON_2_DOWN | RI_MOUSE_BUTTON_3_DOWN | RI_MOUSE_BUTTON_4_DOWN |
                               RI_MOUSE_BUTTON_5_DOWN;  // klik kiri diabaikan: itu tap touchpad / tombol UI
    if (g_app.detecting && device && (raw.data.mouse.usButtonFlags & pairButtons)) { pair(*device); return; }
    // Hanya gerakan yang menentukan mouse aktif.
    if (!raw.data.mouse.lLastX && !raw.data.mouse.lLastY) return;
    if (device) last = device->handle;
    g_app.mouseSource = source;
    g_app.mouseId = id;
    g_app.fromTarget = device && isPaired(*device);
}

// Ambil WM_INPUT yang masih antre, lalu cocokkan dengan tombol yang sedang diproses hook.
// Kalau tidak ketemu, dianggap bukan target sehingga tombol berjalan normal.
bool keyFromTarget(int vk, bool down) {
    for (int attempt = 0; attempt < 2; attempt++) {
        MSG msg;
        while (PeekMessageW(&msg, window, WM_INPUT, WM_INPUT, PM_REMOVE)) DispatchMessageW(&msg);
        for (auto it = keys.begin(); it != keys.end(); ++it) {
            if (it->vk != vk || it->down != down || GetTickCount() - it->time > 100) continue;
            bool target = it->target;
            keys.erase(it);
            g_app.kbStatus = target ? "keyboard target" : "keyboard lain";
            return target;
        }
        if (!attempt) MsgWaitForMultipleObjects(0, nullptr, FALSE, 5, QS_RAWINPUT);
    }
    g_app.kbStatus = "tidak diketahui";
    return false;
}

const std::vector<Device>& list() { return all; }
HANDLE lastUsed() { return last; }
}
