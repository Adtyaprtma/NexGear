#include "OsdOverlay.hpp"

// GDI biasa: tidak perlu swapchain D3D kedua hanya untuk satu baris teks.
namespace osd {
static HWND window;
static wchar_t text[256];
static BYTE alpha;

static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_TIMER) {
        if (wp == 1) { KillTimer(hwnd, 1); SetTimer(hwnd, 2, 30, nullptr); }  // mulai fade
        else if (alpha <= 16) { KillTimer(hwnd, 2); ShowWindow(hwnd, SW_HIDE); }
        else SetLayeredWindowAttributes(hwnd, 0, alpha -= 16, LWA_ALPHA);
        return 0;
    }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT r;
        GetClientRect(hwnd, &r);
        HBRUSH bg = CreateSolidBrush(RGB(13, 14, 17)), red = CreateSolidBrush(RGB(237, 28, 36));
        FillRect(dc, &r, bg);
        RECT bar{0, 0, 3, r.bottom};
        FillRect(dc, &bar, red);
        DeleteObject(bg);
        DeleteObject(red);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(243, 244, 246));
        SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
        r.left = 16;
        DrawTextW(dc, text, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void create(HINSTANCE instance) {
    WNDCLASSW wc{};
    wc.lpfnWndProc = proc;
    wc.hInstance = instance;
    wc.lpszClassName = L"NexGearOsd";
    RegisterClassW(&wc);
    window = CreateWindowExW(WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                             wc.lpszClassName, L"", WS_POPUP, 0, 0, 320, 48, nullptr, nullptr, instance, nullptr);
}

void show(const std::string& utf8) {
    if (!window) return;
    if (!MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, text, 256)) text[0] = 0;
    KillTimer(window, 2);
    alpha = 224;  // 88%
    SetLayeredWindowAttributes(window, 0, alpha, LWA_ALPHA);
    SetWindowPos(window, HWND_TOPMOST, GetSystemMetrics(SM_CXSCREEN) - 336, 16, 320, 48,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(window, nullptr, TRUE);
    SetTimer(window, 1, 1700, nullptr);
}
}
