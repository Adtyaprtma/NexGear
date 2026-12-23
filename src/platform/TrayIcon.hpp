#pragma once
#include <windows.h>

constexpr UINT WM_TRAY = WM_APP + 1;

namespace tray {
void add(HWND hwnd, HICON icon = nullptr);
void remove();
void onMessage(HWND hwnd, LPARAM lp);  // klik = tampilkan, klik kanan = menu
void restore(HWND hwnd);
}
