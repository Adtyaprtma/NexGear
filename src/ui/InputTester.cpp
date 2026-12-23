#include "InputTester.hpp"
#include "Theme.hpp"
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

// merah = sedang ditekan (ditahan minimal 150 ms supaya tap cepat terlihat), hijau = sudah pernah berfungsi
static ImU32 color(bool down, ULONGLONG hit, bool tested) {
    if (down || (hit && GetTickCount64() - hit < 150)) return ImGui::GetColorU32(theme::red);
    return ImGui::GetColorU32(tested ? ImVec4{0.08f, 0.38f, 0.21f, 1} : theme::hover);
}

void inputTester(float S) {
    InputState& in = g_app.input;
    float avail = ImGui::GetContentRegionAvail().x - 32 * S;
    float u = std::min(avail / (kWidth + kMouseWidth + 0.75f), 42 * S);

    ImGui::BeginChild("tester", {0, kHeight * u + 58 * S}, ImGuiChildFlags_Border);
    ImGui::TextDisabled("INPUT TESTER  -  merah: ditekan, hijau: berfungsi");
    ImGui::SameLine();
    if (ImGui::SmallButton("Reset")) in = {};

    ImVec2 o = ImGui::GetCursorScreenPos();
    auto* d = ImGui::GetWindowDrawList();
    auto box = [&](float x, float y, float w, float h, ImU32 fill, const char* label) {
        ImVec2 a{o.x + x * u + 1, o.y + y * u + 1}, b{o.x + (x + w) * u - 1, o.y + (y + h) * u - 1};
        d->AddRectFilled(a, b, fill, 4 * S);
        d->AddRect(a, b, ImGui::GetColorU32(theme::muted), 4 * S);
        float size = std::min(ImGui::GetFontSize(), u * 0.36f);
        ImVec2 t = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0, label);
        d->AddText(nullptr, size, {(a.x + b.x - t.x) / 2, (a.y + b.y - t.y) / 2}, ImGui::GetColorU32(theme::text), label);
    };

    for (const Key& k : kKeys)
        box(k.x, k.y, k.w, k.h, color(in.keyDown[k.id], in.keyHit[k.id], in.keyTested[k.id]), k.label);

    // Mouse di kanan keyboard (siluet vektor sesuai desain wireframe pengguna).
    // Indeks tombol sama dengan kButtonNames: 0=L, 1=R, 2=M, 3=Back, 4=Fwd, 5=WheelUp, 6=WheelDown.
    float m = kWidth + 0.75f;
    float mx = o.x + m * u, my = o.y + 0.1f * u;
    float mw = kMouseWidth * u, mh = (kHeight - 0.2f) * u;
    float cx = mx + mw * 0.5f;
    ImU32 outline = ImGui::GetColorU32(theme::muted);
    ImU32 bodyBg = ImGui::GetColorU32(theme::card);
    auto mCol = [&](int b) { return color(in.mouseDown[b], in.mouseHit[b], in.mouseTested[b]); };

    // Badan mouse utama (siluet ergonomis simetris seperti SVG/wireframe)
    float bodyTop = my + mh * 0.04f;
    float bodyBot = my + mh * 0.96f;
    float bodyL = mx + mw * 0.14f;
    float bodyR = mx + mw * 0.86f;
    d->AddRectFilled({bodyL, bodyTop}, {bodyR, bodyBot}, bodyBg, mw * 0.34f);
    d->AddRect({bodyL, bodyTop}, {bodyR, bodyBot}, outline, mw * 0.34f, 0, 1.8f * S);

    // Area tombol kiri (L) dan kanan (R)
    float btnTop = bodyTop + mh * 0.02f;
    float btnBot = my + mh * 0.44f;
    float btnGap = 2.0f * S;
    float lX1 = bodyL + mw * 0.05f, lX2 = cx - btnGap;
    float rX1 = cx + btnGap, rX2 = bodyR - mw * 0.05f;
    d->AddRectFilled({lX1, btnTop}, {lX2, btnBot}, mCol(0), 6 * S, ImDrawFlags_RoundCornersTopLeft);
    d->AddRect({lX1, btnTop}, {lX2, btnBot}, outline, 6 * S, ImDrawFlags_RoundCornersTopLeft, 1.2f * S);
    d->AddRectFilled({rX1, btnTop}, {rX2, btnBot}, mCol(1), 6 * S, ImDrawFlags_RoundCornersTopRight);
    d->AddRect({rX1, btnTop}, {rX2, btnBot}, outline, 6 * S, ImDrawFlags_RoundCornersTopRight, 1.2f * S);

    // Label L / R
    auto drawLabel = [&](float x1, float y1, float x2, float y2, const char* txt, float sizeScale = 0.34f) {
        float size = std::min(ImGui::GetFontSize(), u * sizeScale);
        ImVec2 t = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0, txt);
        d->AddText(nullptr, size, {(x1 + x2 - t.x) * 0.5f, (y1 + y2 - t.y) * 0.5f},
                   ImGui::GetColorU32(theme::text), txt);
    };
    drawLabel(lX1, btnTop + mh * 0.10f, lX2 - mw * 0.06f, btnBot, "L", 0.38f);
    drawLabel(rX1 + mw * 0.06f, btnTop + mh * 0.10f, rX2, btnBot, "R", 0.38f);

    // Scroll wheel (atas = WheelUp, tengah = Middle, bawah = WheelDown)
    float wW = mw * 0.14f, wX1 = cx - wW * 0.5f, wX2 = cx + wW * 0.5f;
    float wTop = bodyTop + mh * 0.06f, wMid1 = wTop + mh * 0.07f, wMid2 = wMid1 + mh * 0.10f, wBot = wMid2 + mh * 0.07f;
    d->AddRectFilled({wX1, wTop}, {wX2, wMid1}, mCol(5), 4 * S, ImDrawFlags_RoundCornersTop);
    d->AddRect({wX1, wTop}, {wX2, wMid1}, outline, 4 * S, ImDrawFlags_RoundCornersTop, 1.2f * S);
    d->AddRectFilled({wX1, wMid1}, {wX2, wMid2}, mCol(2), 0);
    d->AddRect({wX1, wMid1}, {wX2, wMid2}, outline, 0, 0, 1.2f * S);
    d->AddRectFilled({wX1, wMid2}, {wX2, wBot}, mCol(6), 4 * S, ImDrawFlags_RoundCornersBottom);
    d->AddRect({wX1, wMid2}, {wX2, wBot}, outline, 4 * S, ImDrawFlags_RoundCornersBottom, 1.2f * S);
    drawLabel(wX1, wTop, wX2, wMid1, "^", 0.28f);
    drawLabel(wX1, wMid1, wX2, wMid2, "M", 0.26f);
    drawLabel(wX1, wMid2, wX2, wBot, "v", 0.28f);

    // Indikator tombol DPI (dekoratif, sesuai wireframe; ditangani hardware mouse)
    float dpiY1 = wBot + mh * 0.03f, dpiY2 = dpiY1 + mh * 0.045f;
    d->AddRectFilled({cx - wW * 0.28f, dpiY1}, {cx + wW * 0.28f, dpiY2}, ImGui::GetColorU32(theme::hover), 3 * S);
    d->AddRect({cx - wW * 0.28f, dpiY1}, {cx + wW * 0.28f, dpiY2}, outline, 3 * S, 0, 1.0f * S);

    // Dua tombol samping kiri (Forward & Back) menonjol tipis di tepi kiri bodi
    float sbX1 = bodyL - mw * 0.07f, sbX2 = bodyL + mw * 0.03f;
    float fY1 = my + mh * 0.34f, fY2 = my + mh * 0.48f;
    float bY1 = my + mh * 0.50f, bY2 = my + mh * 0.64f;
    d->AddRectFilled({sbX1, fY1}, {sbX2, fY2}, mCol(4), 3 * S);
    d->AddRect({sbX1, fY1}, {sbX2, fY2}, outline, 3 * S, 0, 1.2f * S);
    d->AddRectFilled({sbX1, bY1}, {sbX2, bY2}, mCol(3), 3 * S);
    d->AddRect({sbX1, bY1}, {sbX2, bY2}, outline, 3 * S, 0, 1.2f * S);
    drawLabel(bodyL + mw * 0.05f, fY1, bodyL + mw * 0.32f, fY2, "Fwd", 0.24f);
    drawLabel(bodyL + mw * 0.05f, bY1, bodyL + mw * 0.32f, bY2, "Back", 0.24f);

    // Garis tengah halus di area palm
    d->AddLine({cx, btnBot}, {cx, my + mh * 0.52f}, outline, 1.0f * S);

    ImGui::Dummy({(m + kMouseWidth) * u, kHeight * u});
    ImGui::EndChild();
}
}
