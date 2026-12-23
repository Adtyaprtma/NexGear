#pragma once
#include "AppState.hpp"

namespace engine {
bool start();               // pasang hook
void stop();                // lepas hook, hentikan makro, kembalikan kecepatan pointer
void applySensitivity();    // panggil setelah state berubah
void restoreSpeed();        // dipakai crash handler
void kill();
void stopActiveMacro();     // dipakai saat masuk exclusion list anti-cheat
void onOwnKey(const RAWKEYBOARD& key);  // saat jendela NexGear aktif, hook keyboard dilewati Windows                // emergency: semua kembali normal
}
