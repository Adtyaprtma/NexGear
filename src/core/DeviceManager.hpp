#pragma once
#include "AppState.hpp"

struct Device {
    HANDLE handle = nullptr;
    int vid = 0, pid = 0;
    bool keyboard = false;
    std::string interfaceType = "HID";
    std::string instancePath;
    // Mouse specs (dari RID_DEVICE_INFO_MOUSE)
    DWORD buttons = 0;
    DWORD sampleRate = 0;
    bool hasHorizWheel = false;
    // Keyboard specs (dari RID_DEVICE_INFO_KEYBOARD)
    DWORD kbType = 0;
    DWORD kbSubType = 0;
    DWORD kbMode = 0;
    DWORD functionKeys = 0;
    DWORD indicators = 0;
    DWORD totalKeys = 0;
};

namespace devices {
void start(HWND hwnd);              // daftar Raw Input
void updateKeyboardRaw();           // dipanggil tiap putaran message loop
void refresh();                     // baca ulang daftar mouse
const std::vector<Device>& list();
bool isPaired(const Device& d);
void pair(const Device& d);
bool keyFromTarget(int vk, bool down);  // dipanggil dari hook keyboard
void onInput(HRAWINPUT input, bool foreground);  // WM_INPUT
HANDLE lastUsed();
}
