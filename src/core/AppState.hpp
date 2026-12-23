#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdio>
#include <deque>
#include <string>
#include "Logic.hpp"

// Status tombol untuk Input Tester. Hanya di memori, tidak pernah disimpan.
struct InputState {
    bool keyDown[256]{}, mouseDown[kButtons]{};
    ULONGLONG keyHit[256]{}, mouseHit[kButtons]{};
};

// Semua diakses dari satu thread (hook dilayani message loop yang sama), jadi tanpa mutex.
// Asal input terakhir, hanya untuk tampilan (remap tetap memakai fromTarget).
enum class Source { Internal, Paired, Other };

struct AppState {
    Source mouseSource = Source::Internal, kbSource = Source::Internal;
    std::string mouseId, kbId;  // perangkat eksternal terakhir yang dipakai
    Config cfg;
    InputState input;
    int active = 0;
    bool suspended = false;      // Game Mode / kill switch
    bool excludedActive = false; // Safe Mode: aplikasi aktif ada di exclusion list anti-cheat
    std::string excludedExe;
    bool enginePaused() const { return suspended || excludedActive; }
    bool connected = false;      // perangkat target terpasang
    bool fromTarget = false;     // gerakan mouse terakhir berasal dari target
    bool kbConnected = false;
    std::string kbStatus;        // hasil pengenalan tombol remap terakhir
    bool recording = false;
    bool detecting = false;      // menunggu tombol untuk pairing
    bool deviceChanged = false;  // UI perlu menyimpan hasil pairing
    int fileRequest = 0;         // 1 = ekspor, 2 = impor (dijalankan di luar frame UI)
    // Telemetri hook ringan (hanya di memori)
    double lastHookUs = 0.0;
    double hookPeakUs = 0.0;
    double hookPeakAccumUs = 0.0;
    int eventsInWindow = 0;
    int eventsPerSec = 0;
    ULONGLONG telemetryTick = 0;
    std::deque<std::string> eventLog;  // log ringan di memori (maks 60 baris)
    std::vector<Step> recorded;
    std::string error;
    Profile& profile() { return cfg.profiles[active]; }
    void logEvent(const std::string& msg) {
        SYSTEMTIME st{};
        GetLocalTime(&st);
        char prefix[16];
        std::snprintf(prefix, sizeof(prefix), "[%02d:%02d:%02d] ", st.wHour, st.wMinute, st.wSecond);
        eventLog.push_back(std::string(prefix) + msg);
        if (eventLog.size() > 60) eventLog.pop_front();
    }
};
inline AppState g_app;
void postAction(const std::string& action);  // run/profile dijalankan di luar hook
void notify(const std::string& text);  // tampilkan OSD (didefinisikan di main.cpp)
