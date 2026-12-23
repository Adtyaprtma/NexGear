#include "Theme.hpp"
#include <filesystem>

namespace theme {
ImFont* mono = nullptr;

static ImFont* load(const char* path, float size) {
    ImGuiIO& io = ImGui::GetIO();
    if (std::filesystem::exists(path)) return io.Fonts->AddFontFromFileTTF(path, size);
    return io.Fonts->AddFontDefault();
}

void apply(float scale) {
    load("C:\\Windows\\Fonts\\segoeui.ttf", 17.0f * scale);  // font bawaan Windows
    mono = load("C:\\Windows\\Fonts\\consola.ttf", 15.0f * scale);

    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = s.ChildRounding = 6;
    s.FrameRounding = s.GrabRounding = 4;
    s.WindowBorderSize = 1;
    s.FrameBorderSize = 0;
    s.ItemSpacing = {10, 8};
    s.WindowPadding = {16, 16};
    s.ScaleAllSizes(scale);
    static const float accent[3] = {0.93f, 0.11f, 0.14f};
    setLook(false, accent);
}

void setLook(bool light, const float* accent) {
    ImVec4 a{accent[0], accent[1], accent[2], 1};
    auto mix = [](ImVec4 x, ImVec4 y, float t) {
        return ImVec4{x.x + (y.x - x.x) * t, x.y + (y.y - x.y) * t, x.z + (y.z - x.z) * t, 1};
    };
    bg     = light ? ImVec4{0.95f,0.96f,0.97f,1} : ImVec4{0.05f,0.05f,0.07f,1};
    card   = light ? ImVec4{1.00f,1.00f,1.00f,1} : ImVec4{0.08f,0.09f,0.11f,1};
    hover  = light ? ImVec4{0.89f,0.90f,0.92f,1} : ImVec4{0.12f,0.13f,0.16f,1};
    border = light ? ImVec4{0.80f,0.82f,0.85f,1} : ImVec4{0.16f,0.18f,0.22f,1};
    text   = light ? ImVec4{0.08f,0.09f,0.11f,1} : ImVec4{0.95f,0.96f,0.96f,1};
    muted  = light ? ImVec4{0.36f,0.39f,0.45f,1} : ImVec4{0.61f,0.64f,0.69f,1};
    green  = light ? ImVec4{0.45f,0.85f,0.55f,1} : ImVec4{0.13f,0.77f,0.37f,1};
    red = a;
    redHover = mix(a, {1,1,1,1}, 0.2f);
    ember = mix(card, a, 0.2f);
    auto* c = ImGui::GetStyle().Colors;
    c[ImGuiCol_WindowBg] = bg;
    c[ImGuiCol_ChildBg] = card;
    c[ImGuiCol_PopupBg] = card;
    c[ImGuiCol_Border] = c[ImGuiCol_Separator] = border;
    c[ImGuiCol_Text] = text;
    c[ImGuiCol_TextDisabled] = muted;
    c[ImGuiCol_FrameBg] = c[ImGuiCol_Button] = hover;
    c[ImGuiCol_FrameBgHovered] = c[ImGuiCol_Header] = c[ImGuiCol_HeaderActive] = ember;
    c[ImGuiCol_FrameBgActive] = c[ImGuiCol_HeaderHovered] = ember;
    c[ImGuiCol_ButtonHovered] = redHover;
    c[ImGuiCol_ButtonActive] = c[ImGuiCol_SliderGrab] = c[ImGuiCol_CheckMark] = red;
    c[ImGuiCol_SliderGrabActive] = redHover;
    c[ImGuiCol_NavHighlight] = red;
}
}
