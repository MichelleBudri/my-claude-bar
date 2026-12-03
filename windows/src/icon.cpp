// ClaudeBar for Windows · (c) 2026 Emilly Budri · MIT License · https://github.com/MichelleBudri/my-claude-bar
#include "app.h"

#include <d2d1.h>
#include <dwrite_1.h>
#include <wincodec.h>

#include <algorithm>
#include <cmath>

namespace {

ID2D1Factory* g_d2d = nullptr;
IDWriteFactory* g_dwrite = nullptr;
IWICImagingFactory* g_wic = nullptr;

template <typename T>
void Release(T*& p) {
    if (p) p->Release();
    p = nullptr;
}

D2D1_COLOR_F Rgb(uint32_t rgb, float alpha = 1.0f) {
    return D2D1::ColorF(((rgb >> 16) & 0xFF) / 255.0f, ((rgb >> 8) & 0xFF) / 255.0f, (rgb & 0xFF) / 255.0f, alpha);
}

constexpr uint32_t kOrange = 0xD97757;

uint32_t LevelColor(Level level, bool lightTaskbar) {
    switch (level) {
    case Level::Normal: return lightTaskbar ? 0x1C1C1E : 0xFFFFFF;
    case Level::Warning: return lightTaskbar ? 0xB45309 : 0xFFD60A;
    case Level::Critical: return lightTaskbar ? 0xDC2626 : 0xFF453A;
    }
    return 0xFFFFFF;
}

// Same starburst geometry as the macOS ClaudeIcon.swift.
void DrawStarburst(ID2D1RenderTarget* target, ID2D1Brush* brush, float size) {
    static const float kRays[] = {1.0f, 0.78f, 0.93f, 0.7f, 0.97f, 0.82f, 0.74f, 0.99f, 0.8f, 0.9f, 0.72f, 0.86f};
    const float cx = size / 2, cy = size / 2;
    const float base = size * 0.04f, tipWidth = size * 0.13f;
    const float maxRadius = size / 2 - size / 32;
    for (int i = 0; i < 12; i++) {
        float angle = 0.2f + 2 * 3.14159265f * i / 12;
        float dx = std::cos(angle), dy = -std::sin(angle);
        float nx = -dy, ny = dx;
        float reach = maxRadius * kRays[i] - tipWidth / 2;
        float tx = cx + dx * reach, ty = cy + dy * reach;

        ID2D1PathGeometry* path = nullptr;
        ID2D1GeometrySink* sink = nullptr;
        if (FAILED(g_d2d->CreatePathGeometry(&path)) || FAILED(path->Open(&sink))) {
            Release(path);
            continue;
        }
        sink->BeginFigure(D2D1::Point2F(cx + nx * base / 2, cy + ny * base / 2), D2D1_FIGURE_BEGIN_FILLED);
        sink->AddLine(D2D1::Point2F(tx + nx * tipWidth / 2, ty + ny * tipWidth / 2));
        sink->AddLine(D2D1::Point2F(tx - nx * tipWidth / 2, ty - ny * tipWidth / 2));
        sink->AddLine(D2D1::Point2F(cx - nx * base / 2, cy - ny * base / 2));
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        sink->Close();
        target->FillGeometry(path, brush);
        target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(tx, ty), tipWidth / 2, tipWidth / 2), brush);
        Release(sink);
        Release(path);
    }
}

// A ring that fills clockwise from 12 o'clock as usage grows, over a faint full track,
// with the starburst in the middle.
void DrawRing(ID2D1RenderTarget* target, int percent, float size, bool lightTaskbar) {
    const float stroke = std::max(1.5f, size * 0.12f);
    const float radius = size / 2 - stroke / 2 - size / 64;
    const D2D1_POINT_2F center = D2D1::Point2F(size / 2, size / 2);
    const float fraction = std::clamp(percent, 0, 100) / 100.0f;

    ID2D1SolidColorBrush* track = nullptr;
    target->CreateSolidColorBrush(lightTaskbar ? Rgb(0x000000, 0.16f) : Rgb(0xFFFFFF, 0.24f), &track);
    if (track) target->DrawEllipse(D2D1::Ellipse(center, radius, radius), track, stroke);
    Release(track);

    ID2D1SolidColorBrush* fill = nullptr;
    target->CreateSolidColorBrush(Rgb(LevelColor(LevelFor(percent), lightTaskbar)), &fill);
    if (fill && fraction >= 1.0f) {
        target->DrawEllipse(D2D1::Ellipse(center, radius, radius), fill, stroke);
    } else if (fill && fraction > 0.0f) {
        ID2D1StrokeStyle* round = nullptr;
        g_d2d->CreateStrokeStyle(D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND), nullptr, 0, &round);
        ID2D1PathGeometry* path = nullptr;
        ID2D1GeometrySink* sink = nullptr;
        if (SUCCEEDED(g_d2d->CreatePathGeometry(&path)) && SUCCEEDED(path->Open(&sink))) {
            const float angle = 2 * 3.14159265f * fraction;
            sink->BeginFigure(D2D1::Point2F(center.x, center.y - radius), D2D1_FIGURE_BEGIN_HOLLOW);
            sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(center.x + radius * std::sin(angle), center.y - radius * std::cos(angle)),
                                          D2D1::SizeF(radius, radius), 0, D2D1_SWEEP_DIRECTION_CLOCKWISE,
                                          fraction > 0.5f ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL));
            sink->EndFigure(D2D1_FIGURE_END_OPEN);
            sink->Close();
            target->DrawGeometry(path, fill, stroke, round);
        }
        Release(sink);
        Release(path);
        Release(round);
    }
    Release(fill);

    // The starburst, scaled down to sit inside the ring.
    ID2D1SolidColorBrush* orange = nullptr;
    target->CreateSolidColorBrush(Rgb(kOrange), &orange);
    if (orange) {
        const float inner = size - 2 * stroke - size * 0.2f;
        const float scale = inner / size;
        target->SetTransform(D2D1::Matrix3x2F::Scale(scale, scale, center));
        DrawStarburst(target, orange, size);
        target->SetTransform(D2D1::Matrix3x2F::Identity());
    }
    Release(orange);
}

template <typename Draw>
std::vector<uint32_t> Render(int size, Draw draw) {
    std::vector<uint32_t> pixels(static_cast<size_t>(size) * size, 0);
    IWICBitmap* bitmap = nullptr;
    ID2D1RenderTarget* target = nullptr;
    if (!g_wic || FAILED(g_wic->CreateBitmap(size, size, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bitmap)))
        return pixels;
    D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
    if (SUCCEEDED(g_d2d->CreateWicBitmapRenderTarget(bitmap, props, &target))) {
        target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        target->BeginDraw();
        target->Clear(D2D1::ColorF(0, 0, 0, 0));
        draw(target, static_cast<float>(size));
        target->EndDraw();
        Release(target);
        WICRect rect{0, 0, size, size};
        bitmap->CopyPixels(&rect, size * 4, static_cast<UINT>(pixels.size() * 4), reinterpret_cast<BYTE*>(pixels.data()));
    }
    Release(bitmap);
    return pixels;
}

HBITMAP MakeDib(const std::vector<uint32_t>& pixels, int size, bool premultiplied) {
    BITMAPV5HEADER header{};
    header.bV5Size = sizeof(header);
    header.bV5Width = size;
    header.bV5Height = -size;
    header.bV5Planes = 1;
    header.bV5BitCount = 32;
    header.bV5Compression = BI_BITFIELDS;
    header.bV5RedMask = 0x00FF0000;
    header.bV5GreenMask = 0x0000FF00;
    header.bV5BlueMask = 0x000000FF;
    header.bV5AlphaMask = 0xFF000000;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    HBITMAP bitmap = CreateDIBSection(screen, reinterpret_cast<BITMAPINFO*>(&header), DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, screen);
    if (!bitmap || !bits) return bitmap;
    uint32_t* out = static_cast<uint32_t*>(bits);
    for (size_t i = 0; i < pixels.size(); i++) {
        uint32_t p = pixels[i];
        uint32_t a = p >> 24;
        if (premultiplied || a == 0 || a == 255) {
            out[i] = a == 0 ? 0 : p;
            continue;
        }
        uint32_t r = ((p >> 16) & 0xFF) * 255 / a, g = ((p >> 8) & 0xFF) * 255 / a, b = (p & 0xFF) * 255 / a;
        out[i] = (a << 24) | (std::min(r, 255u) << 16) | (std::min(g, 255u) << 8) | std::min(b, 255u);
    }
    return bitmap;
}

}  // namespace

bool InitGraphics() {
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &g_d2d))) return false;
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&g_dwrite))))
        return false;
    return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&g_wic)));
}

void ShutdownGraphics() {
    Release(g_wic);
    Release(g_dwrite);
    Release(g_d2d);
}

bool TaskbarIsLight() {
    DWORD value = 0, size = sizeof(value);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     L"SystemUsesLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &size) != ERROR_SUCCESS)
        return false;
    return value != 0;
}

std::vector<uint32_t> RenderIcon(const IconState& state, int size, bool lightTaskbar) {
    return Render(size, [&](ID2D1RenderTarget* target, float s) {
        ID2D1SolidColorBrush* brush = nullptr;
        if (state.kind == IconState::Value) {
            DrawRing(target, state.percent, s, lightTaskbar);
        } else {
            target->CreateSolidColorBrush(Rgb(kOrange), &brush);
            if (brush) DrawStarburst(target, brush, s);
            if (brush && state.kind == IconState::Error) {
                float r = s * 0.21f;
                ID2D1SolidColorBrush* red = nullptr;
                target->CreateSolidColorBrush(Rgb(LevelColor(Level::Critical, lightTaskbar)), &red);
                if (red) target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(s - r, s - r), r, r), red);
                Release(red);
            }
        }
        Release(brush);
    });
}

std::vector<uint32_t> RenderDot(Level level, int size) {
    return Render(size, [&](ID2D1RenderTarget* target, float s) {
        ID2D1SolidColorBrush* brush = nullptr;
        target->CreateSolidColorBrush(Rgb(LevelColor(level, false)), &brush);
        if (brush) target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(s / 2, s / 2), s * 0.3f, s * 0.3f), brush);
        Release(brush);
    });
}

HICON MakeIcon(const std::vector<uint32_t>& pixels, int size) {
    HBITMAP color = MakeDib(pixels, size, false);
    HBITMAP mask = CreateBitmap(size, size, 1, 1, nullptr);
    ICONINFO info{TRUE, 0, 0, mask, color};
    HICON icon = color && mask ? CreateIconIndirect(&info) : nullptr;
    if (color) DeleteObject(color);
    if (mask) DeleteObject(mask);
    return icon;
}

HBITMAP MakeMenuBitmap(const std::vector<uint32_t>& pixels, int size) { return MakeDib(pixels, size, true); }

bool SavePng(const std::vector<uint32_t>& pixels, int size, const std::wstring& path) {
    // PNG stores straight alpha: undo the premultiplication first.
    std::vector<uint32_t> straight(pixels.size());
    for (size_t i = 0; i < pixels.size(); i++) {
        uint32_t p = pixels[i], a = p >> 24;
        if (a == 0 || a == 255) {
            straight[i] = a == 0 ? 0 : p;
            continue;
        }
        uint32_t r = std::min(((p >> 16) & 0xFF) * 255 / a, 255u), g = std::min(((p >> 8) & 0xFF) * 255 / a, 255u),
                 b = std::min((p & 0xFF) * 255 / a, 255u);
        straight[i] = (a << 24) | (r << 16) | (g << 8) | b;
    }
    IWICStream* stream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    bool ok = g_wic && SUCCEEDED(g_wic->CreateStream(&stream)) &&
              SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
              SUCCEEDED(g_wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
              SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
              SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) &&
              SUCCEEDED(frame->SetSize(size, size)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
              IsEqualGUID(format, GUID_WICPixelFormat32bppBGRA) &&
              SUCCEEDED(frame->WritePixels(size, size * 4, static_cast<UINT>(straight.size() * 4),
                                           reinterpret_cast<BYTE*>(straight.data()))) &&
              SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
    Release(frame);
    Release(encoder);
    Release(stream);
    return ok;
}
