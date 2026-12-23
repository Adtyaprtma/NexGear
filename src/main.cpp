#include "core/AppState.hpp"
#include "core/DeviceManager.hpp"
#include "core/InputEngine.hpp"
#include "core/ProfileManager.hpp"
#include "platform/TrayIcon.hpp"
#include "ui/MainWindow.hpp"
#include "ui/OsdOverlay.hpp"
#include "ui/Textures.hpp"
#include "ui/Theme.hpp"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include <d3d11.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static ID3D11Device* device;
static ID3D11DeviceContext* context;
static IDXGISwapChain* swapchain;
static ID3D11RenderTargetView* target;
static UINT taskbarCreated;

static HWND mainWindow;
constexpr UINT WM_ACTION = WM_APP + 3;

void notify(const std::string& text) { osd::show(text); }
void postAction(const std::string& action) {
    PostMessageW(mainWindow, WM_ACTION, 0, (LPARAM) new std::string(action));
}

static LONG WINAPI onCrash(EXCEPTION_POINTERS*) {
    engine::restoreSpeed();
    return EXCEPTION_CONTINUE_SEARCH;
}

static void createTarget() {
    ID3D11Texture2D* back = nullptr;
    if (SUCCEEDED(swapchain->GetBuffer(0, IID_PPV_ARGS(&back)))) {
        device->CreateRenderTargetView(back, nullptr, &target);
        back->Release();
    }
}

static bool createDevice(HWND hwnd) {
    DXGI_SWAP_CHAIN_DESC d{};
    d.BufferCount = 2;
    d.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.OutputWindow = hwnd;
    d.SampleDesc.Count = 1;
    d.Windowed = TRUE;
    HRESULT hr = E_FAIL;
    for (auto driver : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP}) {
        hr = D3D11CreateDeviceAndSwapChain(nullptr, driver, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &d,
                                           &swapchain, &device, nullptr, &context);
        if (SUCCEEDED(hr)) break;
    }
    if (FAILED(hr)) return false;
    createTarget();
    return true;
}

static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp)) return 1;
    if (taskbarCreated && msg == taskbarCreated) tray::add(hwnd, textures::appIcon());  // Explorer restart
    switch (msg) {
        case WM_SIZE:
            if (wp == SIZE_MINIMIZED) ShowWindow(hwnd, SW_HIDE);  // ke tray, render berhenti
            else if (swapchain) {
                if (target) { target->Release(); target = nullptr; }
                swapchain->ResizeBuffers(0, LOWORD(lp), HIWORD(lp), DXGI_FORMAT_UNKNOWN, 0);
                createTarget();
            }
            return 0;
        case WM_INPUT: devices::onInput((HRAWINPUT)lp, GET_RAWINPUT_CODE_WPARAM(wp) == RIM_INPUT); break;
        case WM_SYSCOMMAND:  // Alt / F10 jangan membuka menu window saat mengetes keyboard
            if ((wp & 0xFFF0) == SC_KEYMENU) return 0;
            break;
        case WM_INPUT_DEVICE_CHANGE: devices::refresh(); engine::applySensitivity(); return 0;
        case WM_ACTION: {
            auto* action = reinterpret_cast<std::string*>(lp);
            profiles::runAction(*action);
            delete action;
            return 0;
        }
        case WM_TRAY: tray::onMessage(hwnd, lp); return 0;
        case WM_APP + 2: tray::restore(hwnd); return 0;       // instance kedua dibuka
        case WM_ENDSESSION: if (wp) engine::stop(); return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR args, int) {
    CreateMutexW(nullptr, TRUE, L"NexGearSingleInstance");  // dua instance = hook ganda
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND other = FindWindowW(L"NexGear", nullptr)) PostMessageW(other, WM_APP + 2, 0, 0);
        return 0;
    }
    SetUnhandledExceptionFilter(onCrash);
    SetProcessDPIAware();
    HDC screen = GetDC(nullptr);
    float scale = GetDeviceCaps(screen, LOGPIXELSX) / 96.0f;
    ReleaseDC(nullptr, screen);

    WNDCLASSW wc{};
    wc.lpfnWndProc = wndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW);
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(101));
    if (!wc.hIcon) wc.hIcon = LoadIconW(nullptr, (LPCWSTR)IDI_APPLICATION);
    wc.lpszClassName = L"NexGear";
    RegisterClassW(&wc);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"NexGear", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                              (int)(1100 * scale), (int)(720 * scale), nullptr, nullptr, instance, nullptr);
    mainWindow = hwnd;
    if (!hwnd || !createDevice(hwnd)) {
        MessageBoxW(nullptr, L"Gagal membuat window / DirectX 11", L"NexGear", MB_ICONERROR);
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    theme::apply(scale);
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(device, context);
    textures::init(device);
    if (HICON icon = textures::appIcon()) {
        SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)icon);
        SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)icon);
    }

    profiles::load();
    osd::create(instance);
    taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    tray::add(hwnd, textures::appIcon());
    devices::start(hwnd);
    if (!engine::start()) g_app.error = "Hook input gagal dipasang";
    engine::applySensitivity();
    profiles::startWatching();
    if (!wcsstr(args, L"--tray")) ShowWindow(hwnd, SW_SHOW);

    ULONGLONG nextFrame = 0;
    for (MSG msg{};;) {
        // Jangan pernah tidur di Sleep/vsync: hook dilayani oleh antrean pesan ini.
        DWORD wait = IsWindowVisible(hwnd) ? 33 : INFINITE;
        MsgWaitForMultipleObjects(0, nullptr, FALSE, wait, QS_ALLINPUT);
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) goto done;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        devices::updateKeyboardRaw();
        if (!IsWindowVisible(hwnd) || !target || GetTickCount64() < nextFrame) continue;
        nextFrame = GetTickCount64() + 30;
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        ui::draw(scale);
        ImGui::Render();
        context->OMSetRenderTargets(1, &target, nullptr);
        context->ClearRenderTargetView(target, &theme::bg.x);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        swapchain->Present(0, 0);
        if (int request = g_app.fileRequest) {
            g_app.fileRequest = 0;
            request == 1 ? profiles::exportFile(hwnd) : profiles::importFile(hwnd);
        }
    }
done:
    engine::stop();
    profiles::save();
    tray::remove();
    textures::shutdown();
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    return 0;
}
