#pragma once
#include "imgui.h"

namespace theme {
inline ImVec4 bg{0.05f,0.05f,0.07f,1}, card{0.08f,0.09f,0.11f,1}, hover{0.12f,0.13f,0.16f,1},
    border{0.16f,0.18f,0.22f,1}, red{0.93f,0.11f,0.14f,1}, redHover{1.0f,0.23f,0.26f,1},
    ember{0.20f,0.07f,0.08f,1}, green{0.13f,0.77f,0.37f,1}, text{0.95f,0.96f,0.96f,1},
    muted{0.61f,0.64f,0.69f,1};
extern ImFont* mono;
void apply(float scale);
void setLook(bool light, const float* accent);  // bisa dipanggil kapan saja
}
