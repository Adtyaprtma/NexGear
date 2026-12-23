#pragma once
#include <d3d11.h>
#include <windows.h>
#include <vector>

namespace textures {
struct Image {
    ID3D11ShaderResourceView* srv = nullptr;
    int width = 0;
    int height = 0;
    float aspect() const { return (height > 0) ? (float)width / (float)height : 1.0f; }
};

void init(ID3D11Device* device);
void shutdown();
const std::vector<Image>& banners();
const Image& logo();
HICON appIcon();
}
