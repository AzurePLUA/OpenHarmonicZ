#pragma once

#include <windows.h>
#include <gdiplus.h>
#include <vector>

namespace oh {

using namespace Gdiplus;
constexpr int editorWidth = 1060, editorHeight = 696;
constexpr DWORD white = 0xfff3f3ff, muted = 0xffa3a8c1, mint = 0xff70ebde, line = 0xff323448;
constexpr DWORD colors[] = {0xff7ccfff, 0xff8ca6ff, 0xffb395fc, 0xffe089ef, 0xffff8bc2, 0xffff878f,
                            0xffffab6e, 0xffffd45e, 0xffc3e781, 0xff56e6c0, 0xff6be6eb, 0xff9cdaff};

inline DWORD alpha(DWORD color, int a) {
    return (color & 0xffffff) | (DWORD(a) << 24);
}

struct Canvas {
    Graphics& graphics;
    FontFamily family{L"Segoe UI"};
    StringFormat alignment;

    explicit Canvas(Graphics& target) : graphics(target) {
        alignment.SetAlignment(StringAlignmentCenter);
        alignment.SetLineAlignment(StringAlignmentCenter);
    }

    void fill(float x, float y, float w, float h, DWORD color) {
        SolidBrush brush(color);
        graphics.FillRectangle(&brush, x, y, w, h);
    }

    void dot(float x, float y, float r, DWORD color) {
        SolidBrush brush(color);
        graphics.FillEllipse(&brush, x - r, y - r, 2 * r, 2 * r);
    }

    void stroke(float x, float y, float x2, float y2, DWORD color, float width = 1) {
        Pen pen(color, width);
        graphics.DrawLine(&pen, x, y, x2, y2);
    }

    void text(const wchar_t* textValue, float x, float y, float size, DWORD color = white,
              bool bold = false) {
        Font font(&family, size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
        SolidBrush brush(color);
        graphics.DrawString(textValue, -1, &font, PointF(x, y), &alignment, &brush);
    }

    void haze(float x, float y, float r, DWORD color) {
        GraphicsPath shape;
        shape.AddEllipse(x - r, y - r, 2 * r, 2 * r);
        PathGradientBrush brush(&shape);
        brush.SetCenterColor(color);
        Color edge(alpha(color, 0));
        int n = 1;
        brush.SetSurroundColors(&edge, &n);
        graphics.FillEllipse(&brush, x - r, y - r, 2 * r, 2 * r);
    }

    void button(float x, float y, float w, const wchar_t* textValue, bool on = false) {
        GraphicsPath outline;
        outline.AddArc(x, y, 12.f, 12.f, 180, 90);
        outline.AddArc(x + w - 12, y, 12.f, 12.f, 270, 90);
        outline.AddArc(x + w - 12, y + 20, 12.f, 12.f, 0, 90);
        outline.AddArc(x, y + 20, 12.f, 12.f, 90, 90);
        outline.CloseFigure();
        SolidBrush brush(on ? 0xff244347 : 0xff232438);
        graphics.FillPath(&brush, &outline);
        text(textValue, x + w / 2, y + 15, 13, on ? mint : white, true);
    }
};

// Keep one opaque frame per attached view. Moving a host window often exposes
// the same pixels many times between animation ticks.
struct Frame {
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP dib = nullptr;
    HGDIOBJ previousBitmap = nullptr;
    void* bits = nullptr;
    std::vector<DWORD> backdrop;
    DWORD tint = 0;
    Frame(const Frame&) = delete;
    Frame& operator=(const Frame&) = delete;

    Frame() {
        BITMAPINFO info{};
        auto& h = info.bmiHeader;
        h.biSize = sizeof h;
        h.biWidth = editorWidth;
        h.biHeight = -editorHeight;
        h.biPlanes = 1;
        h.biBitCount = 32;
        if (dc) {
            dib = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        }
        if (dib) {
            previousBitmap = SelectObject(dc, dib);
        }
    }

    ~Frame() {
        if (previousBitmap) {
            SelectObject(dc, previousBitmap);
        }
        if (dib) {
            DeleteObject(dib);
        }
        if (dc) {
            DeleteDC(dc);
        }
    }

    void background(DWORD accent) {
        // The two soft lights have no fine detail. Rasterize them at 1/8
        // resolution only when the chord color changes.
        if (tint != accent) {
            constexpr int height = 573;
            backdrop.resize(editorWidth * height);
            Bitmap lights((editorWidth + 7) / 8, (height + 7) / 8, PixelFormat32bppPARGB);
            {
                Graphics graphics(&lights);
                graphics.Clear(Color(0xff12121f));
                graphics.ScaleTransform(.125f, .125f);
                Canvas canvas(graphics);
                canvas.haze(418, 308, 448, alpha(accent, 35));
                canvas.haze(835, 373, 410, 0x1aab62eb);
            }
            Bitmap full(editorWidth, height, editorWidth * 4, PixelFormat32bppPARGB,
                        (BYTE*)backdrop.data());
            Graphics graphics(&full);
            graphics.Clear(Color(0xff12121f));
            graphics.DrawImage(&lights, 0, 0, int(lights.GetWidth() * 8), int(lights.GetHeight() * 8));
            Canvas canvas(graphics);
            for (int i = 0; i < 85; i++) {
                canvas.dot(float(25 + (i * 193) % 1000), float(142 + (i * 179) % 302),
                           i % 4 ? .6f : 1.f, 0x33bfc4e8);
            }
            tint = accent;
        }
        memcpy(bits, backdrop.data(), backdrop.size() * sizeof(DWORD));
    }
};

} // namespace oh
