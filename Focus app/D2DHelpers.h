#pragma once
#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <string>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")

using Microsoft::WRL::ComPtr;

namespace D2DUI {

// Modern Minimalist Dark Palette
inline constexpr D2D1_COLOR_F HexColor(uint32_t rgb, float a = 1.0f) {
    return D2D1_COLOR_F{
        ((rgb >> 16) & 0xFF) / 255.0f,
        ((rgb >> 8) & 0xFF) / 255.0f,
        (rgb & 0xFF) / 255.0f,
        a
    };
}

// Calm Minimalist Dark Palette (high contrast >= 4.5:1)
constexpr D2D1_COLOR_F COL_BG            = HexColor(0x0E1016);
constexpr D2D1_COLOR_F COL_SURFACE       = HexColor(0x161922);
constexpr D2D1_COLOR_F COL_SURFACE_LIGHT = HexColor(0x1F2433);
constexpr D2D1_COLOR_F COL_BORDER        = HexColor(0x282F42);
constexpr D2D1_COLOR_F COL_TEXT          = HexColor(0xF4F6FA);
constexpr D2D1_COLOR_F COL_TEXT_MUTED    = HexColor(0x94A0B8);
constexpr D2D1_COLOR_F COL_ACCENT        = HexColor(0x4F8BFF);
constexpr D2D1_COLOR_F COL_GREEN         = HexColor(0x18B87E);
constexpr D2D1_COLOR_F COL_AMBER         = HexColor(0xF0A429);
constexpr D2D1_COLOR_F COL_RED           = HexColor(0xE84C5C);
constexpr D2D1_COLOR_F COL_TEAL          = HexColor(0x1CB5A8);

inline float EaseOutCubic(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

inline float EaseInOutSine(float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return 0.5f * (1.0f - cosf(3.14159265f * t));
}

// Critically/smoothly damped spring solver (sub-stepped for rock-solid 144Hz+ stability)
struct SpringFloat {
    float value = 0.0f;
    float velocity = 0.0f;

    void Snap(float v) {
        value = v;
        velocity = 0.0f;
    }

    bool Step(float target, float stiffness, float damping, float dt) {
        int steps = (dt > 0.0035f) ? (int)ceilf(dt / 0.0035f) : 1;
        float subDt = dt / (float)steps;
        for (int i = 0; i < steps; ++i) {
            float force = (target - value) * stiffness;
            velocity += (force - velocity * damping) * subDt;
            value += velocity * subDt;
        }
        if (fabsf(target - value) < 0.001f && fabsf(velocity) < 0.005f) {
            value = target;
            velocity = 0.0f;
            return false;
        }
        return true;
    }
};

inline D2D1_COLOR_F LerpColor(D2D1_COLOR_F a, D2D1_COLOR_F b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return D2D1_COLOR_F{
        a.r + (b.r - a.r) * t,
        a.g + (b.g - a.g) * t,
        a.b + (b.b - a.b) * t,
        a.a + (b.a - a.a) * t
    };
}

inline D2D1_COLOR_F WithAlpha(D2D1_COLOR_F c, float alpha) {
    c.a *= std::clamp(alpha, 0.0f, 1.0f);
    return c;
}

inline bool PtInRectF(const D2D1_RECT_F& r, float x, float y) {
    return x >= r.left && x <= r.right && y >= r.top && y <= r.bottom;
}

inline void DrawRoundCard(
    ID2D1RenderTarget* rt,
    ID2D1SolidColorBrush* brush,
    const D2D1_RECT_F& rc,
    float radius,
    D2D1_COLOR_F fill,
    D2D1_COLOR_F border,
    float strokeWidth = 1.0f)
{
    D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(rc, radius, radius);
    if (fill.a > 0.001f) {
        brush->SetColor(fill);
        rt->FillRoundedRectangle(rr, brush);
    }
    if (border.a > 0.001f && strokeWidth > 0.0f) {
        brush->SetColor(border);
        rt->DrawRoundedRectangle(rr, brush, strokeWidth);
    }
}

inline void DrawSubtleGlowRing(
    ID2D1RenderTarget* rt,
    ID2D1SolidColorBrush* brush,
    float cx, float cy, float radius,
    D2D1_COLOR_F color,
    float alpha = 1.0f)
{
    brush->SetColor(WithAlpha(color, 0.08f * alpha));
    rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), radius, radius), brush, 20.0f);
    brush->SetColor(WithAlpha(color, 0.14f * alpha));
    rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), radius, radius), brush, 12.0f);
}

inline void DrawArcProgress(
    ID2D1Factory* factory,
    ID2D1RenderTarget* rt,
    ID2D1SolidColorBrush* brush,
    ID2D1StrokeStyle* roundCapStyle,
    float cx, float cy, float radius,
    float strokeWidth,
    float progress,
    D2D1_COLOR_F color)
{
    progress = std::clamp(progress, 0.0f, 1.0f);
    if (progress <= 0.001f) return;

    brush->SetColor(color);
    if (progress >= 0.999f) {
        rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), radius, radius), brush, strokeWidth);
        return;
    }

    constexpr float PI = 3.1415926535f;
    float startAngle = -PI * 0.5f;
    float sweepAngle = progress * 2.0f * PI;
    float endAngle = startAngle + sweepAngle;

    D2D1_POINT_2F startPt = D2D1::Point2F(cx + cosf(startAngle) * radius, cy + sinf(startAngle) * radius);
    D2D1_POINT_2F endPt   = D2D1::Point2F(cx + cosf(endAngle) * radius,   cy + sinf(endAngle) * radius);

    ComPtr<ID2D1PathGeometry> geo;
    if (SUCCEEDED(factory->CreatePathGeometry(&geo))) {
        ComPtr<ID2D1GeometrySink> sink;
        if (SUCCEEDED(geo->Open(&sink))) {
            sink->BeginFigure(startPt, D2D1_FIGURE_BEGIN_HOLLOW);
            sink->AddArc(D2D1::ArcSegment(
                endPt,
                D2D1::SizeF(radius, radius),
                0.0f,
                D2D1_SWEEP_DIRECTION_CLOCKWISE,
                (progress > 0.5f) ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL
            ));
            sink->EndFigure(D2D1_FIGURE_END_OPEN);
            sink->Close();
            rt->DrawGeometry(geo.Get(), brush, strokeWidth, roundCapStyle);
        }
    }
}

inline void DrawToggleSwitch(
    ID2D1RenderTarget* rt,
    ID2D1SolidColorBrush* brush,
    float x, float y,
    float knobPos, // 0.0f = OFF, 1.0f = ON (animated!)
    float alpha = 1.0f)
{
    const float w = 42.0f;
    const float h = 22.0f;
    D2D1_RECT_F track = D2D1::RectF(x, y, x + w, y + h);
    D2D1_COLOR_F offCol = COL_SURFACE_LIGHT;
    D2D1_COLOR_F onCol  = COL_ACCENT;
    D2D1_COLOR_F trackCol = WithAlpha(LerpColor(offCol, onCol, knobPos), alpha);
    D2D1_COLOR_F borderCol = WithAlpha(LerpColor(COL_BORDER, COL_ACCENT, knobPos), alpha);

    DrawRoundCard(rt, brush, track, h * 0.5f, trackCol, borderCol, 1.0f);

    float r = 7.5f;
    float kx = x + 11.0f + knobPos * (w - 22.0f);
    float ky = y + h * 0.5f;
    brush->SetColor(WithAlpha(COL_TEXT, alpha));
    rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(kx, ky), r, r), brush);
}

inline void DrawTextBox(
    ID2D1RenderTarget* rt,
    IDWriteTextFormat* fmt,
    ID2D1SolidColorBrush* brush,
    const std::wstring& text,
    const D2D1_RECT_F& rc,
    D2D1_COLOR_F color)
{
    if (!fmt || text.empty()) return;
    brush->SetColor(color);
    rt->DrawTextW(
        text.c_str(),
        static_cast<UINT32>(text.size()),
        fmt,
        rc,
        brush,
        D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT | D2D1_DRAW_TEXT_OPTIONS_CLIP
    );
}

} // namespace D2DUI
