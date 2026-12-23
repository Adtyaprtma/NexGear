#include "InputTester.hpp"
#include "Theme.hpp"
#include "MouseShape.hpp"
#include <iterator>
#include "../core/AppState.hpp"

namespace ui {
struct Key { const char* label; int id; float x, y, w = 1, h = 1; };

// Satuan = lebar satu tombol huruf. id = virtual key code; 0x0E = Enter numpad.
static const Key kKeys[] = {
    {"Esc",0x1B,0,0},{"F1",0x70,2,0},{"F2",0x71,3,0},{"F3",0x72,4,0},{"F4",0x73,5,0},{"F5",0x74,6.5f,0},
    {"F6",0x75,7.5f,0},{"F7",0x76,8.5f,0},{"F8",0x77,9.5f,0},{"F9",0x78,11,0},{"F10",0x79,12,0},{"F11",0x7A,13,0},
    {"F12",0x7B,14,0},{"PrtSc",0x2C,15.25f,0},{"ScrLk",0x91,16.25f,0},{"Pause",0x13,17.25f,0},

    {"`",0xC0,0,1.25f},{"1",'1',1,1.25f},{"2",'2',2,1.25f},{"3",'3',3,1.25f},{"4",'4',4,1.25f},{"5",'5',5,1.25f},
    {"6",'6',6,1.25f},{"7",'7',7,1.25f},{"8",'8',8,1.25f},{"9",'9',9,1.25f},{"0",'0',10,1.25f},{"-",0xBD,11,1.25f},
    {"=",0xBB,12,1.25f},{"Back",0x08,13,1.25f,2},
    {"Ins",0x2D,15.25f,1.25f},{"Home",0x24,16.25f,1.25f},{"PgUp",0x21,17.25f,1.25f},
    {"Num",0x90,18.5f,1.25f},{"/",0x6F,19.5f,1.25f},{"*",0x6A,20.5f,1.25f},{"-",0x6D,21.5f,1.25f},

    {"Tab",0x09,0,2.25f,1.5f},{"Q",'Q',1.5f,2.25f},{"W",'W',2.5f,2.25f},{"E",'E',3.5f,2.25f},{"R",'R',4.5f,2.25f},
    {"T",'T',5.5f,2.25f},{"Y",'Y',6.5f,2.25f},{"U",'U',7.5f,2.25f},{"I",'I',8.5f,2.25f},{"O",'O',9.5f,2.25f},
    {"P",'P',10.5f,2.25f},{"[",0xDB,11.5f,2.25f},{"]",0xDD,12.5f,2.25f},{"\\",0xDC,13.5f,2.25f,1.5f},
    {"Del",0x2E,15.25f,2.25f},{"End",0x23,16.25f,2.25f},{"PgDn",0x22,17.25f,2.25f},
    {"7",0x67,18.5f,2.25f},{"8",0x68,19.5f,2.25f},{"9",0x69,20.5f,2.25f},{"+",0x6B,21.5f,2.25f,1,2},

    {"Caps",0x14,0,3.25f,1.75f},{"A",'A',1.75f,3.25f},{"S",'S',2.75f,3.25f},{"D",'D',3.75f,3.25f},{"F",'F',4.75f,3.25f},
    {"G",'G',5.75f,3.25f},{"H",'H',6.75f,3.25f},{"J",'J',7.75f,3.25f},{"K",'K',8.75f,3.25f},{"L",'L',9.75f,3.25f},
    {";",0xBA,10.75f,3.25f},{"'",0xDE,11.75f,3.25f},{"Enter",0x0D,12.75f,3.25f,2.25f},
    {"4",0x64,18.5f,3.25f},{"5",0x65,19.5f,3.25f},{"6",0x66,20.5f,3.25f},

    {"Shift",0xA0,0,4.25f,2.25f},{"Z",'Z',2.25f,4.25f},{"X",'X',3.25f,4.25f},{"C",'C',4.25f,4.25f},{"V",'V',5.25f,4.25f},
    {"B",'B',6.25f,4.25f},{"N",'N',7.25f,4.25f},{"M",'M',8.25f,4.25f},{",",0xBC,9.25f,4.25f},{".",0xBE,10.25f,4.25f},
    {"/",0xBF,11.25f,4.25f},{"Shift",0xA1,12.25f,4.25f,2.75f},{"Up",0x26,16.25f,4.25f},
    {"1",0x61,18.5f,4.25f},{"2",0x62,19.5f,4.25f},{"3",0x63,20.5f,4.25f},{"Ent",0x0E,21.5f,4.25f,1,2},

    {"Ctrl",0xA2,0,5.25f,1.25f},{"Win",0x5B,1.25f,5.25f,1.25f},{"Alt",0xA4,2.5f,5.25f,1.25f},
    {"Space",0x20,3.75f,5.25f,6.25f},{"Alt",0xA5,10,5.25f,1.25f},{"Win",0x5C,11.25f,5.25f,1.25f},
    {"Menu",0x5D,12.5f,5.25f,1.25f},{"Ctrl",0xA3,13.75f,5.25f,1.25f},
    {"Left",0x25,15.25f,5.25f},{"Down",0x28,16.25f,5.25f},{"Right",0x27,17.25f,5.25f},
    {"0",0x60,18.5f,5.25f,2},{".",0x6E,20.5f,5.25f},
};
constexpr float kWidth = 22.5f, kHeight = 6.25f, kMouseWidth = 3.5f;

// Hijau hanya selama ditekan (minimal 150 ms supaya tap cepat dan scroll terlihat).
static ImU32 color(bool down, ULONGLONG hit) {
    bool on = down || (hit && GetTickCount64() - hit < 150);
    return ImGui::GetColorU32(on ? theme::green : theme::hover);
}

void drawKeyboard(float width, float S) {
    const InputState& in = g_app.input;
    float u = width / kWidth;
    ImVec2 o = ImGui::GetCursorScreenPos();
    auto* d = ImGui::GetWindowDrawList();
    for (const Key& k : kKeys) {
        ImVec2 a{o.x + k.x * u + 1, o.y + k.y * u + 1}, b{o.x + (k.x + k.w) * u - 1, o.y + (k.y + k.h) * u - 1};
        d->AddRectFilled(a, b, color(in.keyDown[k.id], in.keyHit[k.id]), 4 * S);
        d->AddRect(a, b, ImGui::GetColorU32(theme::muted), 4 * S);
        float size = std::min(ImGui::GetFontSize(), u * 0.36f);
        ImVec2 t = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0, k.label);
        d->AddText(nullptr, size, {(a.x + b.x - t.x) / 2, (a.y + b.y - t.y) / 2}, ImGui::GetColorU32(theme::text), k.label);
    }
    ImGui::Dummy({width, kHeight * u});
}

void drawMouse(float height, float S) {
    using namespace mouseShape;
    const InputState& in = g_app.input;
    ImVec2 o = ImGui::GetCursorScreenPos();
    auto* d = ImGui::GetWindowDrawList();
    ImVec2 pts[256];
    auto part = [&](const auto& shape, ImU32 fill) {
        int n = (int)std::size(shape);
        for (int i = 0; i < n; i++) pts[i] = {o.x + shape[i].x * height, o.y + shape[i].y * height};
        d->AddConcavePolyFilled(pts, n, fill);
        d->AddPolyline(pts, n, ImGui::GetColorU32(theme::muted), ImDrawFlags_Closed, 1.3f * S);
    };
    auto state = [&](int b) { return color(in.mouseDown[b], in.mouseHit[b]); };  // indeks = kButtonNames

    part(kBody, ImGui::GetColorU32(theme::card));
    part(kLeft, state(0));
    part(kRight, state(1));
    part(kWheel, state(2));
    // Scroll atas / bawah: nyalakan separuh roda.
    float top = 1, bottom = 0;
    for (const ImVec2& p : kWheel) { top = std::min(top, p.y); bottom = std::max(bottom, p.y); }
    float mid = o.y + (top + bottom) / 2 * height;
    for (int b : {5, 6})
        if (in.mouseHit[b] && GetTickCount64() - in.mouseHit[b] < 150) {
            d->PushClipRect({o.x, b == 5 ? o.y : mid}, {o.x + kAspect * height, b == 5 ? mid : o.y + height}, true);
            part(kWheel, state(b));
            d->PopClipRect();
        }
    bool wheelLit = in.mouseDown[2] || GetTickCount64() - std::max({in.mouseHit[2], in.mouseHit[5], in.mouseHit[6]}) < 150;
    if (!wheelLit) part(kWheelGrip, ImGui::GetColorU32(theme::border));  // alur karet roda
    part(kDpi, ImGui::GetColorU32(theme::red));  // warna aksen; tombol DPI ditangani hardware
    part(kForward, state(4));
    part(kBack, state(3));
    // Logo: hanya garis luar, karena bentuknya berlubang.
    for (const auto& shape : kLogo) {
        int n = 0;
        for (const ImVec2& p : shape) pts[n++] = {o.x + p.x * height, o.y + p.y * height};
        d->AddPolyline(pts, n, ImGui::GetColorU32(theme::text), ImDrawFlags_Closed, 1.0f * S);
    }
    ImGui::Dummy({kAspect * height, height});
}

void inputTester(float S) {
    float avail = ImGui::GetContentRegionAvail().x - 32 * S;
    constexpr float kMouseUnits = kHeight * mouseShape::kAspect;
    float u = std::min(avail / (kWidth + kMouseUnits + 0.75f), 42 * S);

    ImGui::BeginChild("tester", {0, kHeight * u + 80 * S}, ImGuiChildFlags_Border);
    ImGui::TextDisabled("INPUT TESTER  -  hijau saat ditekan");
    ImVec2 top = ImGui::GetCursorPos();
    drawKeyboard(kWidth * u, S);
    ImGui::SetCursorPos({top.x + (kWidth + 0.75f) * u, top.y});
    drawMouse(kHeight * u, S);
    ImGui::EndChild();
}
}
