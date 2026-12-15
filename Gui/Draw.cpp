#include "Draw.h"
#include <cmath>
using namespace Gdiplus;

Color Fade(Color c, int a) { return Color(static_cast<BYTE>(std::max(0, std::min(255, a))), c.GetR(), c.GetG(), c.GetB()); }

void Text(Graphics& g, const std::wstring& s, float x, float y, float w, float h,
          float size, Color color, bool center, const wchar_t* font) {
    FontFamily family(font);
    Font f(&family, size, FontStyleBold, UnitPixel);
    StringFormat fmt;
    fmt.SetAlignment(center ? StringAlignmentCenter : StringAlignmentNear);
    fmt.SetLineAlignment(StringAlignmentCenter);
    SolidBrush brush(color);
    g.DrawString(s.c_str(), -1, &f, RectF(x, y, w, h), &fmt, &brush);
}

void Panel(Graphics& g, float x, float y, float w, float h, Color border, int fillAlpha) {
    float d = std::min(24.0f, std::min(w, h) / 3);
    GraphicsPath p;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
    LinearGradientBrush fill(PointF(x, y - 1), PointF(x, y + h + 1),
        Color(static_cast<BYTE>(fillAlpha), 34, 30, 40), Color(static_cast<BYTE>(fillAlpha), 8, 8, 12));
    g.FillPath(&fill, &p);
    Pen pen(border, 1.5f), shine(Color(70, 255, 255, 255), 1);
    g.DrawPath(&pen, &p);
    g.DrawLine(&shine, x + d / 2, y + 2, x + w - d / 2, y + 2);
}

// Wide ambient glow across the entire screen without hard circle edges
// Deep obsidian black background with subtle ambient edge glow (no orange wash)
void Background(Graphics& g, Theme t, float time) {
    g.Clear(Color(255, 7, 8, 12));

    // Very subtle radial spotlight at top-center (low alpha so black stays dominant)
    GraphicsPath wide;
    wide.AddEllipse(140.0f, -220.0f, 1000.0f, 680.0f);
    PathGradientBrush aura(&wide);
    aura.SetCenterPoint(PointF(640, 110));
    aura.SetCenterColor(Fade(t.main, 32));
    Color edge = Fade(t.main, 0);
    int count = 1;
    aura.SetSurroundColors(&edge, &count);
    g.FillPath(&aura, &wide);

    // Subtle bottom rim glow
    LinearGradientBrush bottomRim(PointF(0, 560), PointF(0, 720), Fade(t.main, 0), Fade(t.main, 22));
    g.FillRectangle(&bottomRim, 0, 560, 1280, 160);

    // Faint architectural grid
    Pen grid(Color(8, 255, 255, 255), 1);
    for (int x = 0; x <= 1280; x += 64) g.DrawLine(&grid, x, 0, x, 720);
    for (int y = 0; y <= 720; y += 64) g.DrawLine(&grid, 0, y, 1280, y);
}

// 40 lightweight glowing embers floating upward
void Embers(Graphics& g, Theme t, float time) {
    for (int i = 0; i < 40; ++i) {
        float life = std::fmod(time * (0.09f + (i % 7) * 0.016f) + i * 0.173f, 1.0f);
        float x = std::fmod(i * 197.0f, 1280.0f) + 18 * std::sin(time * 1.5f + i);
        float y = 735 - life * 750, s = 2.5f + (i % 3);
        int a = static_cast<int>(210 * std::sin(life * 3.14159f));
        SolidBrush core(Fade(i % 3 ? t.main : t.gold, a));
        g.FillEllipse(&core, x, y, s, s);
    }
}

static void Glow(Graphics& g, GraphicsPath& path, Color c, float alpha) {
    const float width[3] = { 16, 7, 2.0f };
    const int strength[3] = { 22, 75, 235 };
    for (int i = 0; i < 3; ++i) {
        Pen pen(Fade(c, static_cast<int>(strength[i] * alpha)), width[i]);
        pen.SetLineJoin(LineJoinRound);
        g.DrawPath(&pen, &path);
    }
}

void Eyes(Graphics& g, float cx, float cy, float s, float mx, float my, Theme t) {
    float px = std::max(-14.0f, std::min(14.0f, (mx - cx) / 30)) * s;
    float py = std::max(-6.0f, std::min(6.0f, (my - cy) / 40)) * s;
    for (int side = -1; side <= 1; side += 2) {
        auto P = [&](float x, float y) { return PointF(cx + side * x * s, cy + y * s); };
        GraphicsPath eye;
        eye.AddBezier(P(30, 14), P(60, -22), P(110, -34), P(140, -28));
        eye.AddBezier(P(140, -28), P(120, 16), P(70, 28), P(30, 14));
        Glow(g, eye, t.main, 1);
        LinearGradientBrush iris(PointF(cx, cy - 36 * s), PointF(cx, cy + 30 * s), t.gold, t.main);
        g.FillPath(&iris, &eye);
        SolidBrush pupil(Color(255, 5, 5, 7));
        g.FillEllipse(&pupil, cx + side * 82 * s - 5 * s + px, cy - 22 * s + py, 10 * s, 40 * s);
    }
}

void Guardian(Graphics& g, Theme t, float alpha, float time) {
    float cy = 120.0f;
    float r1 = 88.0f, r2 = 104.0f;
    Pen thin(Fade(t.main, static_cast<int>(70 * alpha)), 1.2f);
    Pen accent(Fade(t.gold, static_cast<int>(130 * alpha)), 2.0f);

    g.DrawEllipse(&thin, 640 - r1, cy - r1, r1 * 2, r1 * 2);
    g.DrawEllipse(&thin, 640 - r2, cy - r2, r2 * 2, r2 * 2);

    float angle = time * 18.0f;
    g.DrawArc(&accent, 640 - r2, cy - r2, r2 * 2, r2 * 2, angle, 55.0f);
    g.DrawArc(&accent, 640 - r2, cy - r2, r2 * 2, r2 * 2, angle + 180.0f, 55.0f);
}

void Preview(Graphics& g, int id, float x, float y, float w, float h, Theme t) {
    static const int R[11] = { 3, 6, 5, 3, 3, 5, 4, 3, 3, 3, 3 };
    static const int C[11] = { 3, 7, 5, 3, 3, 5, 4, 5, 3, 3, 3 };
    static const std::string M[11] = { "S...U...S", std::string(28, '.') + "...O....OXXXX.",
        "X.....X.O...XO", "C...A...T", "O...O...O", "..X....X..XXX", "XOXO........OXOX",
        "..X...OXO.", "8...1...6", "?.?.?...?", "X.O.X.O" };
    float s = std::min(w / C[id], h / R[id]);
    float left = x + (w - s * C[id]) / 2, top = y + (h - s * R[id]) / 2;
    for (int r = 0; r < R[id]; ++r)
        for (int c = 0; c < C[id]; ++c) {
            if (id == 5 && abs(r - 2) + abs(c - 2) > 2) continue;
            if (id == 7 && abs(c - 2) > r) continue;
            float cx = left + c * s, cy = top + r * s;
            SolidBrush cell(Color(28, 255, 255, 255));
            g.FillRectangle(&cell, cx + 1, cy + 1, s - 2, s - 2);
            size_t i = r * C[id] + c;
            if (i < M[id].size() && M[id][i] != '.')
                Text(g, std::wstring(1, M[id][i]), cx - s / 2, cy - s / 2, s * 2, s * 2, s * 0.85f,
                     M[id][i] == 'O' ? t.main : t.gold);
        }
}