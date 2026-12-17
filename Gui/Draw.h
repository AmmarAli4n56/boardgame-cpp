#pragma once
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <string>
using std::min;
using std::max;
#include <objidl.h>
#include <gdiplus.h>

struct Theme { Gdiplus::Color main, gold; };
Gdiplus::Color Fade(Gdiplus::Color c, int alpha); // same color, new transparency
void Text(Gdiplus::Graphics& g, const std::wstring& s, float x, float y, float w, float h,
          float size, Gdiplus::Color color, bool center = true, const wchar_t* font = L"Segoe UI");
// Rounded glass card: gradient fill, border and a light line on the top edge
void Panel(Gdiplus::Graphics& g, float x, float y, float w, float h, Gdiplus::Color border, int fillAlpha = 190);
void Background(Gdiplus::Graphics& g, Theme t, float time);
void Embers(Gdiplus::Graphics& g, Theme t, float time);
void Eyes(Gdiplus::Graphics& g, float cx, float cy, float scale, float mouseX, float mouseY, Theme t);
void Guardian(Gdiplus::Graphics& g, Theme t, float alpha, float time);
void Preview(Gdiplus::Graphics& g, int gameId, float x, float y, float w, float h, Theme t);
