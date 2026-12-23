#include "MainWindow.hpp"
#include <cstdio>
#include "InputTester.hpp"
#include "Textures.hpp"
#include "Theme.hpp"
#include "imgui_stdlib.h"
#include "../core/DeviceManager.hpp"
#include "../core/InputEngine.hpp"
#include "../core/ProfileManager.hpp"

namespace ui {
static int tab = 0;
static float S = 1;
static bool dirty = false;

static void cardBegin(const char* title, float width, float height) {
    ImGui::BeginChild(title, {width, height * S}, ImGuiChildFlags_Border);
    ImGui::TextDisabled("%s", title);
}

static bool toggle(const char* label, bool* v) {
    float h = ImGui::GetFrameHeight() * 0.78f, w = h * 1.85f;
    ImVec2 p = ImGui::GetCursorScreenPos();
    bool changed = ImGui::InvisibleButton(label, {w, h});
    if (changed) *v = !*v;
    auto* d = ImGui::GetWindowDrawList();
    d->AddRectFilled(p, {p.x + w, p.y + h}, ImGui::GetColorU32(*v ? theme::red : theme::hover), h / 2);
    d->AddRect(p, {p.x + w, p.y + h}, ImGui::GetColorU32(*v ? theme::red : theme::border), h / 2);
    float r = h * 0.5f - 2.5f * S;
    d->AddCircleFilled({p.x + (*v ? w - h / 2 : h / 2), p.y + h / 2}, r, ImGui::GetColorU32(theme::text));
    if (ImGui::IsItemFocused()) d->AddRect(p, {p.x + w, p.y + h}, ImGui::GetColorU32(theme::redHover), h / 2);
    ImGui::SameLine(0, 8 * S);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (h - ImGui::GetTextLineHeight()) * 0.5f);
    ImGui::TextUnformatted(label);
    return changed;
}

static void drawMiniMouseIcon(ImDrawList* d, ImVec2 c, float sz, ImU32 col) {
    float w = sz * 0.66f, h = sz * 0.92f;
    d->AddRectFilled({c.x - w * 0.5f, c.y - h * 0.5f}, {c.x + w * 0.5f, c.y + h * 0.5f}, col, w * 0.48f);
    d->AddLine({c.x, c.y - h * 0.36f}, {c.x, c.y - h * 0.08f}, ImGui::GetColorU32(theme::card), 1.8f * S);
}

static void drawMiniKeyboardIcon(ImDrawList* d, ImVec2 c, float sz, ImU32 col) {
    float w = sz * 1.15f, h = sz * 0.72f;
    ImVec2 a{c.x - w * 0.5f, c.y - h * 0.5f}, b{c.x + w * 0.5f, c.y + h * 0.5f};
    d->AddRectFilled(a, b, col, 3.0f * S);
    ImU32 hole = ImGui::GetColorU32(theme::card);
    for (int r = 0; r < 2; r++)
        for (int k = 0; k < 4; k++) {
            float kx = a.x + (0.14f + k * 0.20f) * w;
            float ky = a.y + (0.20f + r * 0.26f) * h;
            d->AddRectFilled({kx, ky}, {kx + 0.13f * w, ky + 0.16f * h}, hole, 1.0f);
        }
    d->AddRectFilled({a.x + 0.26f * w, a.y + 0.72f * h}, {a.x + 0.74f * w, a.y + 0.84f * h}, hole, 1.0f);
}

static void topBar() {
    float barH = 34 * S;
    float yStart = ImGui::GetCursorPosY();
    ImVec2 logoP = ImGui::GetCursorScreenPos();
    ImVec4 stateVec = g_app.excludedActive ? theme::red : g_app.suspended ? theme::muted : theme::green;
    const char* stateTxt = g_app.excludedActive ? "SAFE MODE" : g_app.suspended ? "PAUSED" : "ACTIVE";
    const auto& logo = textures::logo();
    if (logo.srv) {
        ImGui::Image((ImTextureID)(uintptr_t)logo.srv, {barH, barH});
        ImGui::GetWindowDrawList()->AddRect({logoP.x - 1, logoP.y - 1},
                                            {logoP.x + barH + 1, logoP.y + barH + 1},
                                            ImGui::GetColorU32(stateVec), 4 * S, 0, 2.0f * S);
        ImGui::SameLine(0, 6 * S);
        ImGui::SetCursorPosY(yStart + (barH - ImGui::GetTextLineHeight()) * 0.5f);
        ImGui::TextUnformatted("EXGEAR");
    } else {
        ImGui::SetCursorPosY(yStart + (barH - ImGui::GetTextLineHeight()) * 0.5f);
        ImGui::TextColored(theme::red, "[N]");
        ImGui::SameLine(0, 6 * S);
        ImGui::TextUnformatted("EXGEAR");
    }

    const char* names[] = {"Home", "Device", "Profiles", "Macros"};
    ImGui::PushStyleColor(ImGuiCol_Button, {0, 0, 0, 0});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, theme::hover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, theme::ember);
    for (int i = 0; i < 4; i++) {
        ImGui::SameLine(0, i ? 12 * S : 70 * S);
        ImGui::SetCursorPosY(yStart + (barH - ImGui::GetFrameHeight()) * 0.5f);
        if (tab == i) ImGui::PushStyleColor(ImGuiCol_Text, theme::text);
        else ImGui::PushStyleColor(ImGuiCol_Text, theme::muted);
        if (ImGui::Button(names[i])) tab = i;
        ImGui::PopStyleColor();
        if (tab == i) {
            ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddRectFilled({a.x + 2 * S, b.y + 2 * S}, {b.x - 2 * S, b.y + 4.5f * S},
                                                      ImGui::GetColorU32(theme::red), 2 * S);
        }
    }
    ImGui::PopStyleColor(3);

    // Badge status maskot (kanan atas)
    float pillW = (g_app.excludedActive ? 104.0f : 86.0f) * S;
    float pillH = 24 * S;
    ImGui::SameLine(ImGui::GetWindowWidth() - pillW - 18 * S);
    ImGui::SetCursorPosY(yStart + (barH - pillH) * 0.5f);
    ImVec2 pp = ImGui::GetCursorScreenPos();
    auto* dl = ImGui::GetWindowDrawList();
    ImVec4 bgTint{stateVec.x * 0.22f, stateVec.y * 0.22f, stateVec.z * 0.22f, 1.0f};
    dl->AddRectFilled(pp, {pp.x + pillW, pp.y + pillH}, ImGui::GetColorU32(bgTint), pillH * 0.5f);
    dl->AddRect(pp, {pp.x + pillW, pp.y + pillH}, ImGui::GetColorU32(stateVec), pillH * 0.5f, 0, 1.2f * S);
    dl->AddCircleFilled({pp.x + 12 * S, pp.y + pillH * 0.5f}, 4 * S, ImGui::GetColorU32(stateVec));
    ImVec2 tsz = ImGui::CalcTextSize(stateTxt);
    dl->AddText({pp.x + 22 * S, pp.y + (pillH - tsz.y) * 0.5f}, ImGui::GetColorU32(stateVec), stateTxt);
    ImGui::Dummy({pillW, pillH});

    ImGui::SetCursorPosY(yStart + barH + 6 * S);
    ImGui::Separator();
}

static void heroBanner() {
    float w = ImGui::GetContentRegionAvail().x;
    float h = std::clamp(w * 0.19f, 130 * S, 195 * S);
    ImVec2 p = ImGui::GetCursorScreenPos();
    auto* d = ImGui::GetWindowDrawList();
    float rnd = 10 * S;
    const auto& list = textures::banners();
    int count = (int)list.size();

    static int slide = 0;
    static ULONGLONG lastSwitch = 0;
    constexpr ULONGLONG kIntervalMs = 5000;
    ULONGLONG now = GetTickCount64();
    if (!lastSwitch) lastSwitch = now;

    if (count > 1) {
        if (slide >= count) slide = 0;
        if (now - lastSwitch >= kIntervalMs) {
            slide = (slide + 1) % count;
            lastSwitch = now;
        }
    } else {
        slide = 0;
    }

    if (count > 0 && list[slide].srv) {
        const auto& ban = list[slide];
        // Cover-crop supaya rasio banner tetap tajam tanpa gepeng
        float boxAspect = w / h;
        float imgAspect = ban.aspect();
        ImVec2 uv0{0, 0}, uv1{1, 1};
        if (imgAspect > boxAspect) {
            float frac = boxAspect / imgAspect;
            float pad = (1.0f - frac) * 0.5f;
            uv0.x = pad;
            uv1.x = 1.0f - pad;
        } else {
            float frac = imgAspect / boxAspect;
            float pad = (1.0f - frac) * 0.5f;
            uv0.y = pad;
            uv1.y = 1.0f - pad;
        }
        d->AddImageRounded((ImTextureID)(uintptr_t)ban.srv, p, {p.x + w, p.y + h}, uv0, uv1,
                           IM_COL32(255, 255, 255, 255), rnd);
    } else {
        d->AddRectFilledMultiColor(p, {p.x + w, p.y + h},
                                   IM_COL32(180, 14, 22, 255), IM_COL32(55, 4, 7, 255),
                                   IM_COL32(45, 3, 6, 255), IM_COL32(150, 10, 18, 255));
        d->AddText(nullptr, ImGui::GetFontSize() * 1.8f, {p.x + 64 * S, p.y + h * 0.34f},
                   ImGui::GetColorU32(theme::text), "NEXGEAR");
        d->AddText(nullptr, ImGui::GetFontSize() * 1.0f, {p.x + 64 * S, p.y + h * 0.58f},
                   ImGui::GetColorU32(theme::text), "Your Gear, Rewired.");
    }
    d->AddRect(p, {p.x + w, p.y + h}, IM_COL32(255, 255, 255, 24), rnd, 0, 1.0f * S);

    // Panah kiri/kanan bisa diklik untuk ganti banner manual
    float cy = p.y + h * 0.5f;
    float aw = 6 * S, ah = 8 * S;
    float btnW = 34 * S, btnH = 44 * S;

    ImGui::SetCursorScreenPos({p.x + 6 * S, cy - btnH * 0.5f});
    bool prevHover = false;
    if (count > 1 && ImGui::InvisibleButton("##bannerPrev", {btnW, btnH})) {
        slide = (slide - 1 + count) % count;
        lastSwitch = now;
    }
    prevHover = ImGui::IsItemHovered();
    ImU32 leftCol = prevHover ? IM_COL32(255, 255, 255, 240) : IM_COL32(255, 255, 255, 160);
    d->AddLine({p.x + 18 * S + aw, cy - ah}, {p.x + 18 * S, cy}, leftCol, 2.0f * S);
    d->AddLine({p.x + 18 * S, cy}, {p.x + 18 * S + aw, cy + ah}, leftCol, 2.0f * S);

    ImGui::SetCursorScreenPos({p.x + w - btnW - 6 * S, cy - btnH * 0.5f});
    bool nextHover = false;
    if (count > 1 && ImGui::InvisibleButton("##bannerNext", {btnW, btnH})) {
        slide = (slide + 1) % count;
        lastSwitch = now;
    }
    nextHover = ImGui::IsItemHovered();
    ImU32 rightCol = nextHover ? IM_COL32(255, 255, 255, 240) : IM_COL32(255, 255, 255, 160);
    d->AddLine({p.x + w - 18 * S - aw, cy - ah}, {p.x + w - 18 * S, cy}, rightCol, 2.0f * S);
    d->AddLine({p.x + w - 18 * S, cy}, {p.x + w - 18 * S - aw, cy + ah}, rightCol, 2.0f * S);

    // Indikator titik (dots) di bawah tengah banner
    if (count > 1) {
        float dotR = 3.8f * S;
        float dotGap = 12 * S;
        float totalW = (count - 1) * dotGap;
        float startX = p.x + w * 0.5f - totalW * 0.5f;
        float dotY = p.y + h - 13 * S;
        for (int i = 0; i < count; i++) {
            float dx = startX + i * dotGap;
            ImGui::SetCursorScreenPos({dx - 6 * S, dotY - 6 * S});
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("##dot", {12 * S, 12 * S})) {
                slide = i;
                lastSwitch = now;
            }
            ImGui::PopID();
            ImU32 c = (i == slide) ? ImGui::GetColorU32(theme::red) : IM_COL32(255, 255, 255, 140);
            d->AddCircleFilled({dx, dotY}, (i == slide) ? dotR * 1.2f : dotR, c);
        }
    }

    ImGui::SetCursorScreenPos(p);
    ImGui::Dummy({w, h});
}

static std::string describe(const std::string& a) { return a.empty() ? "Default" : a; }

static void home() {
    heroBanner();
    ImGui::Spacing();

    Profile& p = g_app.profile();
    float availW = ImGui::GetContentRegionAvail().x;
    float availH = ImGui::GetContentRegionAvail().y;
    float sideW = std::clamp(availW * 0.235f, 215 * S, 270 * S);

    // Panel Kiri: Active Device (sidebar seperti mockup)
    ImGui::BeginChild("Active Device", {sideW, availH}, ImGuiChildFlags_Border);
    ImGui::TextDisabled("Active Device");
    ImGui::Spacing();

    auto* d = ImGui::GetWindowDrawList();
    // Baris Mouse
    {
        ImVec2 rowP = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##openMouse", {ImGui::GetContentRegionAvail().x, 34 * S})) tab = 1;
        if (ImGui::IsItemHovered())
            d->AddRectFilled(rowP, {rowP.x + ImGui::GetContentRegionAvail().x, rowP.y + 34 * S},
                             ImGui::GetColorU32(theme::hover), 6 * S);
        drawMiniMouseIcon(d, {rowP.x + 18 * S, rowP.y + 17 * S}, 22 * S,
                          ImGui::GetColorU32(g_app.connected ? theme::text : theme::muted));
        ImVec2 dotC{rowP.x + 36 * S, rowP.y + 17 * S};
        d->AddCircleFilled(dotC, 4 * S, ImGui::GetColorU32(g_app.connected ? theme::green : theme::red));
        const char* mName = g_app.cfg.vid ? (g_app.cfg.deviceName.empty() ? "Mouse Paired" : g_app.cfg.deviceName.c_str())
                                          : "No Mouse";
        d->AddText({rowP.x + 48 * S, rowP.y + (34 * S - ImGui::GetTextLineHeight()) * 0.5f},
                   ImGui::GetColorU32(g_app.cfg.vid ? theme::text : theme::muted), mName);
    }
    // Baris Keyboard
    {
        ImVec2 rowP = ImGui::GetCursorScreenPos();
        if (ImGui::InvisibleButton("##openKb", {ImGui::GetContentRegionAvail().x, 34 * S})) tab = 1;
        if (ImGui::IsItemHovered())
            d->AddRectFilled(rowP, {rowP.x + ImGui::GetContentRegionAvail().x, rowP.y + 34 * S},
                             ImGui::GetColorU32(theme::hover), 6 * S);
        drawMiniKeyboardIcon(d, {rowP.x + 18 * S, rowP.y + 17 * S}, 20 * S,
                             ImGui::GetColorU32(g_app.kbConnected ? theme::text : theme::muted));
        ImVec2 dotC{rowP.x + 36 * S, rowP.y + 17 * S};
        d->AddCircleFilled(dotC, 4 * S, ImGui::GetColorU32(g_app.kbConnected ? theme::green : theme::red));
        const char* kName = g_app.cfg.kbVid ? (g_app.cfg.kbName.empty() ? "Keyboard Paired" : g_app.cfg.kbName.c_str())
                                            : "No Keyboard";
        d->AddText({rowP.x + 48 * S, rowP.y + (34 * S - ImGui::GetTextLineHeight()) * 0.5f},
                   ImGui::GetColorU32(g_app.cfg.kbVid ? theme::text : theme::muted), kName);
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Toggles
    dirty |= toggle("Per-App auto profile", &g_app.cfg.autoProfile);
    dirty |= toggle("Double-click guard", &g_app.cfg.clickGuard);
    if (toggle("Game mode (pause)", &g_app.suspended)) engine::applySensitivity();
    static bool startup = profiles::startsWithWindows();
    if (toggle("Start with windows", &startup)) {
        profiles::setStartWithWindows(startup);
        startup = profiles::startsWithWindows();
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Sliders (Multiplier, Sniper, Guard)
    float slW = ImGui::GetContentRegionAvail().x;
    ImGui::TextDisabled("Multiplier");
    ImGui::SetNextItemWidth(slW);
    bool changed = ImGui::SliderFloat("##mult", &p.sens, 0.1f, 3.0f, "%.2fx", ImGuiSliderFlags_AlwaysClamp);
    ImGui::TextDisabled("Sniper");
    ImGui::SetNextItemWidth(slW);
    changed |= ImGui::SliderFloat("##sniper", &p.sniper, 0.1f, 1.0f, "%.2fx", ImGuiSliderFlags_AlwaysClamp);
    ImGui::TextDisabled("Guard (ms)");
    ImGui::SetNextItemWidth(slW);
    dirty |= ImGui::SliderInt("##guard", &g_app.cfg.guardMs, 10, 200, "%d ms", ImGuiSliderFlags_AlwaysClamp);
    if (changed) { dirty = true; engine::applySensitivity(); }

    ImGui::EndChild();

    ImGui::SameLine(0, 12 * S);

    // Panel Kanan: Input Tester (Keyboard + Mouse) + ringkasan mapping
    ImGui::BeginChild("##homeRight", {0, availH}, false);
    inputTester(S);
    ImGui::Spacing();
    if (ImGui::GetContentRegionAvail().y > 80 * S) {
        ImGui::BeginChild("BUTTON MAPPING", {0, 0}, ImGuiChildFlags_Border);
        ImGui::TextDisabled("BUTTON MAPPING");
        ImGui::Spacing();
        if (ImGui::BeginTable("##maptbl", 4, ImGuiTableFlags_SizingStretchSame)) {
            for (int i = 0; i < kButtons; i++) {
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", kButtonNames[i]);
                ImGui::SameLine(0, 4 * S);
                ImGui::TextUnformatted(describe(p.map[i]).c_str());
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();
    }
    ImGui::EndChild();
}

static const Device* findPairedDevice(bool keyboard) {
    for (const auto& d : devices::list())
        if (d.keyboard == keyboard && devices::isPaired(d)) return &d;
    return nullptr;
}

static void specRow(const char* label, const char* value) {
    ImGui::TextDisabled("%-18s", label);
    ImGui::SameLine();
    ImGui::PushFont(theme::mono);
    ImGui::TextUnformatted(value);
    ImGui::PopFont();
}

static void deviceTab() {
    float half = ImGui::GetContentRegionAvail().x / 2 - 5 * S;
    const Device* pairedMouse = findPairedDevice(false);
    const Device* pairedKb = findPairedDevice(true);

    // Kartu Spesifikasi Mouse
    cardBegin("MOUSE", half, 320);
    if (!g_app.cfg.vid) {
        ImGui::TextColored(theme::muted, "Status: Belum dipasang");
        ImGui::TextWrapped("Klik \"Detect Device\" di bawah lalu klik kanan/tengah/samping pada mouse, atau pilih Pair dari daftar perangkat.");
    } else {
        ImGui::TextColored(g_app.connected ? theme::green : theme::red,
                           g_app.connected ? "Status: Connected" : "Status: Disconnected");
        dirty |= ImGui::InputTextWithHint("Nama##mouse", "NYK Nemesis S30", &g_app.cfg.deviceName);
        char buf[128];
        std::snprintf(buf, sizeof(buf), "0x%04X / 0x%04X", g_app.cfg.vid, g_app.cfg.pid);
        specRow("VID / PID", buf);
        if (pairedMouse) {
            specRow("Koneksi", pairedMouse->interfaceType.c_str());
            std::snprintf(buf, sizeof(buf), "%lu tombol", pairedMouse->buttons);
            specRow("Jumlah Tombol", pairedMouse->buttons ? buf : "Tidak dilaporkan");
            if (pairedMouse->sampleRate) {
                std::snprintf(buf, sizeof(buf), "%lu Hz", pairedMouse->sampleRate);
                specRow("Sample Rate", buf);
            } else {
                specRow("Sample Rate", "Standar HID");
            }
            specRow("Scroll Horizontal", pairedMouse->hasHorizWheel ? "Ya" : "Tidak");
            ImGui::Separator();
            ImGui::TextWrapped("Spesifikasi & catatan: Mendukung remap 7 input (Left, Right, Middle, Back, Forward, WheelUp/Down), Double-Click Guard, Layer (G-Shift), dan Virtual Sensitivity / Sniper Mode. Tombol DPI ditangani langsung oleh firmware mouse.");
            if (!pairedMouse->instancePath.empty()) {
                ImGui::Spacing();
                ImGui::TextDisabled("Device Path:");
                ImGui::PushFont(theme::mono);
                ImGui::TextWrapped("%s", pairedMouse->instancePath.c_str());
                ImGui::PopFont();
            }
        } else {
            ImGui::TextWrapped("Mouse sedang terputus. Colokkan kembali receiver/kabel USB untuk membaca spesifikasi hardware dari Windows Raw Input.");
        }
    }
    ImGui::EndChild();

    ImGui::SameLine();

    // Kartu Spesifikasi Keyboard
    cardBegin("KEYBOARD", half, 320);
    if (!g_app.cfg.kbVid) {
        ImGui::TextColored(theme::muted, "Status: Belum dipasang");
        ImGui::TextWrapped("Klik \"Detect Device\" di bawah lalu tekan salah satu tombol pada keyboard eksternal, atau pilih Pair dari daftar perangkat.");
    } else {
        ImGui::TextColored(g_app.kbConnected ? theme::green : theme::red,
                           g_app.kbConnected ? "Status: Connected" : "Status: Disconnected");
        dirty |= ImGui::InputTextWithHint("Nama##kb", "Keyboard eksternal", &g_app.cfg.kbName);
        char buf[128];
        std::snprintf(buf, sizeof(buf), "0x%04X / 0x%04X", g_app.cfg.kbVid, g_app.cfg.kbPid);
        specRow("VID / PID", buf);
        if (pairedKb) {
            specRow("Koneksi", pairedKb->interfaceType.c_str());
            std::snprintf(buf, sizeof(buf), "%lu tombol", pairedKb->totalKeys);
            specRow("Total Tombol", pairedKb->totalKeys ? buf : "Tidak dilaporkan");
            std::snprintf(buf, sizeof(buf), "%lu tombol", pairedKb->functionKeys);
            specRow("Tombol Fungsi", pairedKb->functionKeys ? buf : "Tidak dilaporkan");
            std::snprintf(buf, sizeof(buf), "%lu LED", pairedKb->indicators);
            specRow("Indikator LED", pairedKb->indicators ? buf : "Tidak dilaporkan");
            std::snprintf(buf, sizeof(buf), "Tipe %lu / Sub %lu / Mode %lu",
                          pairedKb->kbType, pairedKb->kbSubType, pairedKb->kbMode);
            specRow("Arsitektur", buf);
            ImGui::Separator();
            ImGui::TextWrapped("Spesifikasi & catatan: Remap hanya berlaku pada keyboard USB/2.4GHz yang di-pair via Raw Input. Demi keamanan kill switch, tombol Esc, Ctrl, Alt, dan Shift tidak dapat di-remap.");
            if (!pairedKb->instancePath.empty()) {
                ImGui::Spacing();
                ImGui::TextDisabled("Device Path:");
                ImGui::PushFont(theme::mono);
                ImGui::TextWrapped("%s", pairedKb->instancePath.c_str());
                ImGui::PopFont();
            }
        } else {
            ImGui::TextWrapped("Keyboard sedang terputus. Colokkan kembali kabel/receiver USB untuk membaca spesifikasi hardware dari Windows Raw Input.");
        }
    }
    ImGui::EndChild();

    ImGui::Spacing();
    cardBegin("PERANGKAT TERDETEKSI", 0, 220);
    if (ImGui::Button(g_app.detecting ? "Batal" : "Detect Device")) g_app.detecting = !g_app.detecting;
    if (g_app.detecting) {
        ImGui::SameLine();
        ImGui::TextColored(theme::red, "Tekan tombol di keyboard, atau klik kanan/tengah/samping di mouse");
    }
    ImGui::Separator();
    ImGui::PushFont(theme::mono);
    int i = 0;
    for (auto& d : devices::list()) {
        ImGui::PushID(i++);
        bool clicked = ImGui::Button("Pair");
        ImGui::SameLine();
        if (d.keyboard) {
            ImGui::Text("%-8s VID 0x%04X  PID 0x%04X  [%lu keys, %s]%s",
                        "Keyboard", d.vid, d.pid, d.totalKeys, d.interfaceType.c_str(),
                        devices::isPaired(d) ? "  [paired]" : "");
        } else {
            ImGui::Text("%-8s VID 0x%04X  PID 0x%04X  [%lu btn, %s]%s%s",
                        "Mouse", d.vid, d.pid, d.buttons, d.interfaceType.c_str(),
                        devices::isPaired(d) ? "  [paired]" : "",
                        d.handle == devices::lastUsed() ? "  <- aktif" : "");
        }
        ImGui::PopID();
        if (clicked) { devices::pair(d); break; }  // daftar dibangun ulang
    }
    if (!i) ImGui::TextDisabled("Tidak ada perangkat USB terdeteksi.");
    ImGui::PopFont();
    ImGui::EndChild();

    ImGui::Spacing();
    cardBegin("EVENT LOG", 0, 150);
    ImGui::SameLine(ImGui::GetWindowWidth() - 72 * S);
    if (ImGui::SmallButton("Clear")) g_app.eventLog.clear();
    ImGui::Separator();
    ImGui::PushFont(theme::mono);
    for (auto it = g_app.eventLog.rbegin(); it != g_app.eventLog.rend(); ++it)
        ImGui::TextUnformatted(it->c_str());
    if (g_app.eventLog.empty()) ImGui::TextDisabled("Belum ada event perangkat.");
    ImGui::PopFont();
    ImGui::EndChild();
}

static void actionEditor(const char* label, std::string& action) {
    const char* kinds[] = {"Default", "Shortcut / media", "Layer (G-Shift)", "Sniper", "Makro: sekali",
                           "Makro: tahan", "Makro: toggle", "Ganti profil", "Jalankan aplikasi", "Blokir"};
    const char* init[] = {"", "Ctrl+C", "layer", "sniper", "macro:", "hold:", "toggle:", "profile:", "run:", "block"};
    auto [prefix, arg] = splitAction(action);
    int kind = action.empty() ? 0 : action == "layer" ? 2 : action == "sniper" ? 3 : prefix == "macro" ? 4
             : prefix == "hold" ? 5 : prefix == "toggle" ? 6 : prefix == "profile" ? 7 : prefix == "run" ? 8
             : action == "block" ? 9 : 1;
    ImGui::PushID(label);
    ImGui::SetNextItemWidth(180 * S);
    if (ImGui::Combo(label, &kind, kinds, 10)) { action = init[kind]; dirty = true; }
    else if (kind == 1 || kind == 8) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(220 * S);
        if (kind == 1) {
            dirty |= ImGui::InputText("##keys", &action);
            if (!parseCombo(action)) { ImGui::SameLine(); ImGui::TextColored(theme::red, "tidak dikenal"); }
        } else if (ImGui::InputTextWithHint("##path", "C:\\Windows\\notepad.exe", &arg)) {
            action = "run:" + arg;
            dirty = true;
        }
    } else if (kind >= 4 && kind <= 7) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(220 * S);
        if (ImGui::BeginCombo("##pick", arg.c_str())) {
            auto option = [&](const std::string& name) {
                if (ImGui::Selectable((name + "##o").c_str(), name == arg)) { action = prefix + ":" + name; dirty = true; }
            };
            if (kind == 7) for (auto& p : g_app.cfg.profiles) option(p.name);
            else for (auto& [name, steps] : g_app.cfg.macros) option(name);
            ImGui::EndCombo();
        }
    }
    ImGui::PopID();
}

static void keyboardEditor(Profile& p) {
    static std::string name;
    ImGui::TextDisabled("KEYBOARD  (hanya keyboard yang dipasang; tes di aplikasi lain, mis. Notepad)");
    if (!g_app.cfg.kbVid) ImGui::TextColored(theme::red, "Pasang keyboard dulu di tab DEVICES.");
    if (!g_app.kbStatus.empty()) ImGui::Text("Tombol remap terakhir dari: %s", g_app.kbStatus.c_str());
    ImGui::SetNextItemWidth(180 * S);
    ImGui::InputTextWithHint("##newkey", "mis. F9", &name);
    ImGui::SameLine();
    ImGui::BeginDisabled(!sourceKey(name));
    if (ImGui::Button("+ Tombol")) { p.keys.emplace(name, "block"); name.clear(); dirty = true; }
    ImGui::EndDisabled();
    for (auto it = p.keys.begin(); it != p.keys.end();) {
        ImGui::PushID(it->first.c_str());
        bool remove = ImGui::SmallButton("x");
        ImGui::SameLine();
        actionEditor(it->first.c_str(), it->second);
        ImGui::PopID();
        if (remove) { it = p.keys.erase(it); dirty = true; }
        else ++it;
    }
}

static void profileTab() {
    for (int i = 0; i < (int)g_app.cfg.profiles.size(); i++) {
        ImGui::PushID(i);
        if (ImGui::Selectable((g_app.cfg.profiles[i].name + "##p").c_str(), i == g_app.active)) profiles::select(i);
        ImGui::PopID();
    }
    if (ImGui::Button("+ Profil")) {
        g_app.cfg.profiles.push_back({"Profil " + std::to_string(g_app.cfg.profiles.size())});
        profiles::select((int)g_app.cfg.profiles.size() - 1);
        dirty = true;
    }
    if (g_app.active > 0) {
        ImGui::SameLine();
        if (ImGui::Button("Hapus profil")) {
            g_app.cfg.profiles.erase(g_app.cfg.profiles.begin() + g_app.active);
            g_app.active = 0;
            engine::applySensitivity();
            dirty = true;
        }
    }
    ImGui::Spacing();
    ImGui::TextDisabled("WORKSPACE ACTION PACKS  (preset sekali klik)");
    auto addPack = [&](const char* label, const Profile& preset) {
        if (ImGui::SmallButton(label)) {
            for (int i = 0; i < (int)g_app.cfg.profiles.size(); i++) {
                if (g_app.cfg.profiles[i].name == preset.name) {
                    profiles::select(i);
                    return;
                }
            }
            g_app.cfg.profiles.push_back(preset);
            profiles::select((int)g_app.cfg.profiles.size() - 1);
            dirty = true;
        }
    };
    {
        Profile p; p.name = "Coding"; p.exe = "Code.exe"; p.sens = 1.0f;
        p.map[2] = "Ctrl+Shift+P"; p.map[3] = "layer"; p.map[4] = "Alt+Right";
        p.layer[5] = "VolumeUp"; p.layer[6] = "VolumeDown";
        addPack("+ Coding (VS Code)", p);
    }
    ImGui::SameLine();
    {
        Profile p; p.name = "Design"; p.exe = "Figma.exe"; p.sens = 0.85f;
        p.map[3] = "layer"; p.map[4] = "Ctrl+Z";
        p.layer[5] = "Ctrl+="; p.layer[6] = "Ctrl+-";
        addPack("+ Design (Figma)", p);
    }
    ImGui::SameLine();
    {
        Profile p; p.name = "Browser"; p.exe = "msedge.exe"; p.sens = 1.05f;
        p.map[2] = "Ctrl+W"; p.map[3] = "layer"; p.map[4] = "Alt+Right";
        p.layer[5] = "Ctrl+Tab"; p.layer[6] = "Ctrl+Shift+Tab";
        addPack("+ Browser (Edge)", p);
    }
    ImGui::SameLine();
    {
        Profile p; p.name = "Media"; p.exe = "CapCut.exe"; p.sens = 0.90f;
        p.map[2] = "PlayPause"; p.map[3] = "layer"; p.map[4] = "Space";
        p.layer[5] = "VolumeUp"; p.layer[6] = "VolumeDown";
        addPack("+ Media (Editing)", p);
    }
    ImGui::Separator();
    Profile& p = g_app.profile();
    dirty |= ImGui::InputText("Nama", &p.name);
    if (g_app.active > 0) dirty |= ImGui::InputTextWithHint("Aplikasi", "Code.exe", &p.exe);
    ImGui::TextDisabled("TOMBOL  (contoh shortcut: Ctrl+Shift+T, PlayPause, VolumeUp, Alt+Tab, Win+Shift+S)");
    for (int i = 0; i < kButtons; i++) actionEditor(kButtonNames[i], p.map[i]);
    ImGui::TextDisabled("LAYER  (saat tombol G-Shift ditahan)");
    for (int i = 0; i < kButtons; i++) {
        std::string label = std::string(kButtonNames[i]) + " (layer)";
        actionEditor(label.c_str(), p.layer[i]);
    }
    keyboardEditor(p);
    ImGui::Separator();

    // Exclusion List (Anti-Cheat Safe Mode)
    static std::string exclInput;
    ImGui::TextDisabled("EXCLUSION LIST  (Anti-Cheat Safe Mode - otomatis pause remap, makro & sensitivitas)");
    if (g_app.excludedActive) {
        ImGui::TextColored(theme::red, "Safe Mode aktif pada: %s", g_app.excludedExe.c_str());
    }
    ImGui::SetNextItemWidth(240 * S);
    ImGui::InputTextWithHint("##exclExe", "mis. cs2.exe", &exclInput);
    ImGui::SameLine();
    ImGui::BeginDisabled(exclInput.empty());
    if (ImGui::Button("+ Tambah##excl")) {
        if (!isExcluded(g_app.cfg, exclInput)) {
            g_app.cfg.exclusions.push_back(exclInput);
            dirty = true;
        }
        exclInput.clear();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Isi Preset Populer")) {
        const char* presets[] = {
            "VALORANT-Win64-Shipping.exe", "cs2.exe", "r5apex.exe",
            "FortniteClient-Win64-Shipping.exe", "GTA5.exe",
            "RainbowSix.exe", "Overwatch.exe", "LeagueClient.exe", "dota2.exe"
        };
        for (const char* ex : presets) {
            if (!isExcluded(g_app.cfg, ex)) {
                g_app.cfg.exclusions.emplace_back(ex);
                dirty = true;
            }
        }
    }
    for (int i = 0; i < (int)g_app.cfg.exclusions.size(); ) {
        ImGui::PushID(i);
        bool remove = ImGui::SmallButton("x");
        ImGui::SameLine();
        ImGui::PushFont(theme::mono);
        ImGui::TextUnformatted(g_app.cfg.exclusions[i].c_str());
        ImGui::PopFont();
        ImGui::PopID();
        if (remove) { g_app.cfg.exclusions.erase(g_app.cfg.exclusions.begin() + i); dirty = true; }
        else i++;
    }
    if (g_app.cfg.exclusions.empty()) {
        ImGui::TextDisabled("Belum ada aplikasi di daftar pengecualian.");
    }
    ImGui::Separator();
    if (ImGui::Button("Ekspor...")) g_app.fileRequest = 1;
    ImGui::SameLine();
    if (ImGui::Button("Impor...")) g_app.fileRequest = 2;
}

static std::string formatVkName(int vk) {
    switch (vk) {
        case VK_LCONTROL: case VK_RCONTROL: case VK_CONTROL: return "Ctrl";
        case VK_LSHIFT:   case VK_RSHIFT:   case VK_SHIFT:   return "Shift";
        case VK_LMENU:    case VK_RMENU:    case VK_MENU:    return "Alt";
        case VK_LWIN:     case VK_RWIN:                      return "Win";
        case VK_RETURN: return "Enter";   case VK_ESCAPE: return "Esc";
        case VK_TAB:    return "Tab";     case VK_SPACE:  return "Space";
        case VK_BACK:   return "Back";    case VK_DELETE: return "Del";
        case VK_INSERT: return "Ins";     case VK_HOME:   return "Home";
        case VK_END:    return "End";     case VK_PRIOR:  return "PgUp";
        case VK_NEXT:   return "PgDn";    case VK_LEFT:   return "Left";
        case VK_UP:     return "Up";      case VK_RIGHT:  return "Right";
        case VK_DOWN:   return "Down";    case VK_CAPITAL: return "Caps";
    }
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::string(1, (char)vk);
    if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "0x%02X", vk & 0xFF);
    return buf;
}

static void macroTab() {
    static std::string name;
    static std::string selectedMacro;
    static int bulkDelayMs = 20;

    ImGui::BeginChild("REKAM MAKRO", {0, 82 * S}, ImGuiChildFlags_Border);
    ImGui::TextDisabled("REKAM MAKRO BARU");
    ImGui::SetNextItemWidth(220 * S);
    ImGui::InputTextWithHint("##mname", "Nama makro (mis. CopyPaste)", &name);
    ImGui::SameLine();
    if (!g_app.recording) {
        ImGui::BeginDisabled(name.empty());
        if (ImGui::Button("Mulai rekam")) { g_app.recorded.clear(); g_app.recording = true; }
        ImGui::EndDisabled();
    } else {
        ImGui::TextColored(theme::red, "REC  %d event - jangan ketik password", (int)g_app.recorded.size());
        ImGui::SameLine();
        if (ImGui::Button("Stop & simpan")) {
            g_app.recording = false;
            if (!g_app.recorded.empty() && !name.empty()) {
                g_app.cfg.macros[name] = g_app.recorded;
                selectedMacro = name;
                dirty = true;
            }
        }
    }
    ImGui::EndChild();

    ImGui::Spacing();
    float availW = ImGui::GetContentRegionAvail().x;
    float availH = ImGui::GetContentRegionAvail().y;
    float listW = std::clamp(availW * 0.28f, 200 * S, 260 * S);

    // Kiri: Daftar Makro
    ImGui::BeginChild("DAFTAR MAKRO", {listW, availH}, ImGuiChildFlags_Border);
    ImGui::TextDisabled("DAFTAR MAKRO");
    ImGui::Separator();
    for (auto it = g_app.cfg.macros.begin(); it != g_app.cfg.macros.end();) {
        long long totalMs = 0;
        for (const auto& st : it->second) totalMs += st.delayMs;
        ImGui::PushID(it->first.c_str());
        bool isSel = (selectedMacro == it->first);
        std::string label = it->first + "  (" + std::to_string(it->second.size()) + " | " + std::to_string(totalMs) + "ms)";
        if (ImGui::Selectable(label.c_str(), isSel, 0, {ImGui::GetContentRegionAvail().x - 28 * S, 0})) {
            selectedMacro = it->first;
        }
        ImGui::SameLine();
        bool remove = ImGui::SmallButton("x");
        ImGui::PopID();
        if (remove) {
            if (selectedMacro == it->first) selectedMacro.clear();
            it = g_app.cfg.macros.erase(it);
            dirty = true;
        } else ++it;
    }
    if (g_app.cfg.macros.empty()) ImGui::TextDisabled("Belum ada makro.");
    ImGui::EndChild();

    ImGui::SameLine(0, 10 * S);

    // Kanan: Mini Macro Timeline & Editor Delay Manual
    ImGui::BeginChild("TIMELINE MAKRO", {0, availH}, ImGuiChildFlags_Border);
    ImGui::TextDisabled("MINI MACRO TIMELINE & EDITOR DELAY MANUAL");
    auto itSel = g_app.cfg.macros.find(selectedMacro);
    if (itSel == g_app.cfg.macros.end() && !g_app.cfg.macros.empty()) {
        itSel = g_app.cfg.macros.begin();
        selectedMacro = itSel->first;
    }
    if (itSel == g_app.cfg.macros.end()) {
        ImGui::Separator();
        ImGui::TextDisabled("Pilih atau rekam makro untuk mengedit urutan dan delay (ms) secara manual.");
    } else {
        auto& steps = itSel->second;
        long long totalMs = 0;
        for (const auto& st : steps) totalMs += st.delayMs;

        ImGui::Text("Makro: %s  |  %d step  |  Total: %lld ms", itSel->first.c_str(), (int)steps.size(), totalMs);
        ImGui::Separator();

        // Bulk delay tools
        ImGui::SetNextItemWidth(95 * S);
        ImGui::InputInt("Delay (ms)##bulk", &bulkDelayMs, 5, 25);
        bulkDelayMs = std::clamp(bulkDelayMs, 0, 5000);
        ImGui::SameLine();
        if (ImGui::SmallButton("Set semua delay")) {
            for (auto& st : steps) st.delayMs = bulkDelayMs;
            dirty = true;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("+ Tambah Step")) {
            steps.push_back({'A', true, bulkDelayMs});
            dirty = true;
        }
        ImGui::Spacing();

        // Tabel timeline per-step
        if (ImGui::BeginTable("##macroTimeline", 5, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
            ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 28 * S);
            ImGui::TableSetupColumn("Tombol", ImGuiTableColumnFlags_WidthFixed, 82 * S);
            ImGui::TableSetupColumn("Aksi", ImGuiTableColumnFlags_WidthFixed, 58 * S);
            ImGui::TableSetupColumn("Delay Manual (ms)", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Urut", ImGuiTableColumnFlags_WidthFixed, 76 * S);
            ImGui::TableHeadersRow();

            int moveFrom = -1, moveTo = -1, deleteIdx = -1;
            for (int i = 0; i < (int)steps.size(); i++) {
                Step& st = steps[i];
                ImGui::PushID(i);
                ImGui::TableNextRow();

                ImGui::TableNextColumn();
                ImGui::TextDisabled("%d", i + 1);

                ImGui::TableNextColumn();
                static std::map<int, std::string> editBuf;
                if (!editBuf.count(i)) editBuf[i] = formatVkName(st.vk);
                ImGui::SetNextItemWidth(78 * S);
                if (ImGui::InputText("##vk", &editBuf[i], ImGuiInputTextFlags_EnterReturnsTrue)) {
                    auto keys = parseCombo(editBuf[i]);
                    if (keys && !keys->empty()) { st.vk = (*keys)[0]; editBuf[i] = formatVkName(st.vk); dirty = true; }
                }

                ImGui::TableNextColumn();
                ImGui::PushStyleColor(ImGuiCol_Button, st.down ? theme::ember : ImVec4{0.08f, 0.25f, 0.14f, 1.0f});
                if (ImGui::SmallButton(st.down ? "DOWN" : "UP")) {
                    st.down = !st.down;
                    dirty = true;
                }
                ImGui::PopStyleColor();

                ImGui::TableNextColumn();
                if (ImGui::SmallButton("-10")) { st.delayMs = std::max(0, st.delayMs - 10); dirty = true; }
                ImGui::SameLine(0, 4 * S);
                ImGui::SetNextItemWidth(76 * S);
                if (ImGui::InputInt("##delay", &st.delayMs, 0, 0)) {
                    st.delayMs = std::clamp(st.delayMs, 0, 5000);
                    dirty = true;
                }
                ImGui::SameLine(0, 4 * S);
                if (ImGui::SmallButton("+10")) { st.delayMs = std::min(5000, st.delayMs + 10); dirty = true; }

                // Mini visual bar untuk durasi delay
                float barFrac = std::clamp(st.delayMs / 500.0f, 0.0f, 1.0f);
                if (barFrac > 0.0f) {
                    ImGui::SameLine(0, 8 * S);
                    float maxBar = std::max(24 * S, ImGui::GetContentRegionAvail().x - 6 * S);
                    ImVec2 bp = ImGui::GetCursorScreenPos();
                    auto* dl = ImGui::GetWindowDrawList();
                    float bh = 6 * S;
                    float by = bp.y + (ImGui::GetFrameHeight() - bh) * 0.5f;
                    dl->AddRectFilled({bp.x, by}, {bp.x + maxBar, by + bh}, ImGui::GetColorU32(theme::hover), 3 * S);
                    dl->AddRectFilled({bp.x, by}, {bp.x + maxBar * barFrac, by + bh}, ImGui::GetColorU32(theme::red), 3 * S);
                    ImGui::Dummy({maxBar, bh});
                }

                ImGui::TableNextColumn();
                ImGui::BeginDisabled(i == 0);
                if (ImGui::SmallButton("^")) { moveFrom = i; moveTo = i - 1; }
                ImGui::EndDisabled();
                ImGui::SameLine(0, 2 * S);
                ImGui::BeginDisabled(i == (int)steps.size() - 1);
                if (ImGui::SmallButton("v")) { moveFrom = i; moveTo = i + 1; }
                ImGui::EndDisabled();
                ImGui::SameLine(0, 2 * S);
                if (ImGui::SmallButton("x")) deleteIdx = i;

                ImGui::PopID();
            }
            if (deleteIdx >= 0) { steps.erase(steps.begin() + deleteIdx); dirty = true; }
            else if (moveFrom >= 0 && moveTo >= 0) { std::swap(steps[moveFrom], steps[moveTo]); dirty = true; }

            ImGui::EndTable();
        }
    }
    ImGui::EndChild();
}

void draw(float scale) {
    S = scale;
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos({0, 0});
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::Begin("##main", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
    topBar();
    // Di HOME tombol keyboard dipakai untuk tes, jadi tidak boleh menggerakkan / mengklik UI.
    if (tab == 0) io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
    else io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::BeginChild("body", {0, -ImGui::GetFrameHeightWithSpacing()});
    if (tab == 0) home();
    else if (tab == 1) deviceTab();
    else if (tab == 2) profileTab();
    else macroTab();
    ImGui::EndChild();
    if (!g_app.error.empty()) {
        ImGui::TextColored(theme::red, "%s", g_app.error.c_str());
    } else {
        ULONGLONG now = GetTickCount64();
        if (g_app.telemetryTick && now - g_app.telemetryTick > 1500) {
            g_app.eventsPerSec = g_app.eventsInWindow;
            g_app.hookPeakUs = g_app.hookPeakAccumUs;
            g_app.eventsInWindow = 0;
            g_app.hookPeakAccumUs = 0.0;
            g_app.telemetryTick = now;
        }
        if (g_app.excludedActive) {
            ImGui::TextColored(theme::red, "Engine Safe Mode (%s) | Profile: %s | Kill: Ctrl+Alt+Esc",
                               g_app.excludedExe.c_str(), g_app.profile().name.c_str());
        } else {
            ImGui::TextDisabled("Engine %s | Profile: %s | Kill: Ctrl+Alt+Esc",
                                g_app.suspended ? "Paused" : "Running", g_app.profile().name.c_str());
        }
        char tel[128];
        std::snprintf(tel, sizeof(tel), "Hook: %.0f us (peak %.0f us)  |  %d ev/s",
                      g_app.lastHookUs, g_app.hookPeakUs, g_app.eventsPerSec);
        float tw = ImGui::CalcTextSize(tel).x;
        ImGui::SameLine(std::max(0.0f, ImGui::GetWindowWidth() - tw - 24 * S));
        ImVec4 tcol = (g_app.hookPeakUs > 1500.0) ? theme::red : theme::muted;
        ImGui::TextColored(tcol, "%s", tel);
    }
    // Simpan setelah slider/input dilepas, bukan tiap frame.
    if (g_app.deviceChanged) { g_app.deviceChanged = false; dirty = true; engine::applySensitivity(); }
    if (dirty && !ImGui::IsAnyItemActive()) { profiles::save(); dirty = false; }
    ImGui::End();
}
}
