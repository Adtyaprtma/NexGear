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
    auto* c = s.Colors;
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
