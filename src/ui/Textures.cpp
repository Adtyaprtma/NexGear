#include "Textures.hpp"
#include <wincodec.h>
#include <objbase.h>
#include <algorithm>
#include <cwctype>
#include <filesystem>

namespace textures {
namespace fs = std::filesystem;

static std::vector<Image> g_banners;
static Image g_logo;
static HICON g_icon = nullptr;

static fs::path findAssetsDir() {
    wchar_t exePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    auto p1 = fs::path(exePath).parent_path() / L"assets";
    if (fs::is_directory(p1)) return p1;
    auto p2 = fs::path(L"assets");
    if (fs::is_directory(p2)) return p2;
    return {};
}

static bool isImageExt(const fs::path& p) {
    std::wstring ext = p.extension().wstring();
    for (wchar_t& c : ext) c = (wchar_t)std::towlower(c);
    return ext == L".jpg" || ext == L".jpeg" || ext == L".png";
}

static bool loadPixels(IWICImagingFactory* factory, const fs::path& path,
                       std::vector<unsigned char>& pixels, UINT& outW, UINT& outH,
                       UINT maxWidth, bool bgra) {
    if (!factory || path.empty() || !fs::exists(path)) return false;

    IWICBitmapDecoder* decoder = nullptr;
    if (FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                                  WICDecodeMetadataCacheOnLoad, &decoder)) || !decoder)
        return false;

    IWICBitmapFrameDecode* frame = nullptr;
    if (FAILED(decoder->GetFrame(0, &frame)) || !frame) { decoder->Release(); return false; }

    UINT w = 0, h = 0;
    frame->GetSize(&w, &h);
    if (w == 0 || h == 0) { frame->Release(); decoder->Release(); return false; }

    IWICBitmapSource* source = frame;
    IWICBitmapScaler* scaler = nullptr;
    if (maxWidth > 0 && w > maxWidth) {
        UINT newW = maxWidth;
        UINT newH = (UINT)std::max(1.0, (double)h * (double)maxWidth / (double)w);
        if (SUCCEEDED(factory->CreateBitmapScaler(&scaler)) && scaler &&
            SUCCEEDED(scaler->Initialize(frame, newW, newH, WICBitmapInterpolationModeFant))) {
            source = scaler;
            w = newW;
            h = newH;
        }
    }

    IWICFormatConverter* converter = nullptr;
    if (FAILED(factory->CreateFormatConverter(&converter)) || !converter) {
        if (scaler) scaler->Release();
        frame->Release();
        decoder->Release();
        return false;
    }

    const WICPixelFormatGUID targetFmt = bgra ? GUID_WICPixelFormat32bppBGRA : GUID_WICPixelFormat32bppRGBA;
    HRESULT hr = converter->Initialize(source, targetFmt, WICBitmapDitherTypeNone,
                                       nullptr, 0.0f, WICBitmapPaletteTypeCustom);
    if (SUCCEEDED(hr)) {
        pixels.resize((size_t)w * (size_t)h * 4);
        hr = converter->CopyPixels(nullptr, w * 4, (UINT)pixels.size(), pixels.data());
        outW = w;
        outH = h;
    }

    converter->Release();
    if (scaler) scaler->Release();
    frame->Release();
    decoder->Release();
    return SUCCEEDED(hr);
}

static bool loadTexture(ID3D11Device* device, IWICImagingFactory* factory, const fs::path& path,
                        UINT maxWidth, Image& out) {
    std::vector<unsigned char> pixels;
    UINT w = 0, h = 0;
    if (!device || !loadPixels(factory, path, pixels, w, h, maxWidth, false)) return false;

    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = w;
    desc.Height = h;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = pixels.data();
    initData.SysMemPitch = w * 4;

    ID3D11Texture2D* tex = nullptr;
    if (FAILED(device->CreateTexture2D(&desc, &initData, &tex)) || !tex) return false;

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = desc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;

    HRESULT hr = device->CreateShaderResourceView(tex, &srvDesc, &out.srv);
    tex->Release();
    if (FAILED(hr)) return false;

    out.width = (int)w;
    out.height = (int)h;
    return true;
}

static HICON loadIconFromFile(IWICImagingFactory* factory, const fs::path& path) {
    std::vector<unsigned char> pixels;
    UINT w = 0, h = 0;
    if (!loadPixels(factory, path, pixels, w, h, 64, true)) return nullptr;

    BITMAPV5HEADER bi{};
    bi.bV5Size = sizeof(bi);
    bi.bV5Width = (LONG)w;
    bi.bV5Height = -(LONG)h;  // top-down DIB
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    void* bits = nullptr;
    HDC hdc = GetDC(nullptr);
    HBITMAP colorBmp = CreateDIBSection(hdc, reinterpret_cast<BITMAPINFO*>(&bi), DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, hdc);
    if (!colorBmp || !bits) {
        if (colorBmp) DeleteObject(colorBmp);
        return nullptr;
    }
    memcpy(bits, pixels.data(), pixels.size());

    HBITMAP maskBmp = CreateBitmap((int)w, (int)h, 1, 1, nullptr);
    ICONINFO ii{};
    ii.fIcon = TRUE;
    ii.hbmColor = colorBmp;
    ii.hbmMask = maskBmp;
    HICON icon = CreateIconIndirect(&ii);
    if (maskBmp) DeleteObject(maskBmp);
    DeleteObject(colorBmp);
    return icon;
}

void init(ID3D11Device* device) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IWICImagingFactory* factory = nullptr;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory))) || !factory)
        return;

    auto dir = findAssetsDir();
    if (!dir.empty()) {
        // Kumpulkan semua file banner*.* (.jpg/.jpeg/.png), diurutkan alfabet
        std::vector<fs::path> bannerFiles;
        std::error_code ec;
        for (const auto& entry : fs::directory_iterator(dir, ec)) {
            if (!entry.is_regular_file()) continue;
            auto p = entry.path();
            if (!isImageExt(p)) continue;
            std::wstring stem = p.stem().wstring();
            for (wchar_t& c : stem) c = (wchar_t)std::towlower(c);
            if (stem.rfind(L"banner", 0) == 0) bannerFiles.push_back(p);
        }
        std::sort(bannerFiles.begin(), bannerFiles.end());
        for (const auto& p : bannerFiles) {
            Image img;
            if (loadTexture(device, factory, p, 1920, img)) g_banners.push_back(img);
        }

        // Topbar logo
        loadTexture(device, factory, dir / L"logo.jpg", 256, g_logo);

        // App icon / favicon (prioritaskan logo-pavicon.jpg, fallback ke logo.jpg)
        fs::path favPath = dir / L"logo-pavicon.jpg";
        if (!fs::exists(favPath)) favPath = dir / L"logo.jpg";
        g_icon = loadIconFromFile(factory, favPath);
    }

    factory->Release();
}

void shutdown() {
    for (auto& img : g_banners)
        if (img.srv) { img.srv->Release(); img.srv = nullptr; }
    g_banners.clear();
    if (g_logo.srv) { g_logo.srv->Release(); g_logo.srv = nullptr; }
    if (g_icon) { DestroyIcon(g_icon); g_icon = nullptr; }
}

const std::vector<Image>& banners() { return g_banners; }
const Image& logo() { return g_logo; }
HICON appIcon() { return g_icon; }
}
