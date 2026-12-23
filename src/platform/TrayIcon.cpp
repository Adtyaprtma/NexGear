#include "TrayIcon.hpp"
#include <shellapi.h>

namespace tray {
static NOTIFYICONDATAW data{};

void add(HWND hwnd, HICON icon) {
    data.cbSize = sizeof data;
    data.hWnd = hwnd;
    data.uID = 1;
    data.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    data.uCallbackMessage = WM_TRAY;
    data.hIcon = icon ? icon : LoadIconW(nullptr, (LPCWSTR)IDI_APPLICATION);
    lstrcpyW(data.szTip, L"NexGear");
    Shell_NotifyIconW(NIM_ADD, &data);
}

void remove() { Shell_NotifyIconW(NIM_DELETE, &data); }

void restore(HWND hwnd) {
    ShowWindow(hwnd, SW_SHOW);
    ShowWindow(hwnd, SW_RESTORE);
    SetForegroundWindow(hwnd);
}

void onMessage(HWND hwnd, LPARAM lp) {
    if (lp == WM_LBUTTONUP) restore(hwnd);
    if (lp != WM_RBUTTONUP) return;
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, 1, L"Buka NexGear");
    AppendMenuW(menu, MF_STRING, 2, L"Keluar");
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(hwnd);
    int choice = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY, p.x, p.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (choice == 1) restore(hwnd);
    if (choice == 2) DestroyWindow(hwnd);
}
}
