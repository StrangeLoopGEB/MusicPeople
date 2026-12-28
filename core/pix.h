// A small software canvas: rectangles, washes, a triangle and an ellipse on an RGBA picture. The names follow JUCE, where the drawing code began,
// but nothing here needs JUCE, so the plug-in and the web page draw the same house from the same code.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>
namespace pix
{
using uint32 = uint32_t; 
inline int roundToInt (double v) { return (int) std::nearbyint (v); } inline int roundToInt (float v) { return (int) std::nearbyintf (v); }
template <typename T> T jlimit (T a, T b, T v) { return v < a ? a : b < v ? b : v; } template <typename T> T jmin (T a, T b) { return b < a ? b : a; } template <typename T> T jmax (T a, T b) { return a < b ? b : a; }
template <typename... T> void ignoreUnused (T&&...) {}
struct String { std::string s; String() {} String (const char* c) : s (c ? c : "") {} String (std::string x) : s (std::move (x)) {} explicit String (int v) : s (std::to_string (v)) {} static String fromUTF8 (const char* c) { return String (c); } const char* c_str() const { return s.c_str(); } bool isEmpty() const { return s.empty(); } };
inline String operator+ (const String& a, const String& b) { return String (a.s + b.s); } inline String operator+ (const String& a, const char* b) { return String (a.s + b); } inline String operator+ (const char* a, const String& b) { return String (a + b.s); } inline String& operator+= (String& a, const String& b) { a.s += b.s; return a; }
struct Colour
{
    uint32 c = 0; Colour() {} constexpr explicit Colour (uint32 v) : c (v) {} Colour (int r, int g, int b) : c (0xff000000u | (uint32) r << 16 | (uint32) g << 8 | (uint32) b) {}
    uint32 getARGB() const { return c; } int ch (int s) const { return (int) (c >> s & 255); }
    template <typename F> Colour map (F f) const { uint32 o = c & 0xff000000u; for (int s : { 16, 8, 0 }) o |= (uint32) std::clamp ((int) std::lround (f ((float) ch (s))), 0, 255) << s; return Colour (o); }
    Colour withAlpha (float a) const { return Colour ((c & 0xffffffu) | (uint32) std::clamp (roundToInt (a * 255.0f), 0, 255) << 24); }
    Colour brighter (float a) const { a = 1 / (1 + a); return map ([a] (float x) { return 255 - a * (255 - x); }); } Colour darker (float a) const { a = 1 / (1 + a); return map ([a] (float x) { return a * x; }); } Colour withMultipliedBrightness (float d) const { return map ([d] (float x) { return d * x; }); }
    Colour interpolatedWith (Colour o, float t) const { uint32 r = 0xff000000u; for (int s : { 16, 8, 0 }) r |= (uint32) roundToInt ((float) ch (s) + t * (float) (o.ch (s) - ch (s))) << s; return Colour (r); }
};
namespace Colours { inline const Colour white { 0xffffffffu }, black { 0xff000000u }; }
template <typename T> struct Rectangle { T x {}, y {}, w {}, h {}; Rectangle (T a, T b, T c, T d) : x (a), y (b), w (c), h (d) {} T getX() const { return x; } T getY() const { return y; } T getWidth() const { return w; } T getHeight() const { return h; } Rectangle<int> toNearestInt() const { return { roundToInt (x), roundToInt (y), roundToInt (w), roundToInt (h) }; } };
struct Image { int w, h; std::vector<uint8_t> d; Image (int a, int b) : w (a), h (b), d ((size_t) (a * b * 4), 0) {} };
struct Path { std::vector<std::array<float, 6>> t; void addTriangle (float a, float b, float c, float d, float e, float f) { t.push_back ({ a, b, c, d, e, f }); } };
class Graphics
{
    Image& m; Colour c; int x0 = 0, y0 = 0, x1, y1;
    void dot (int x, int y, float cover) { uint8_t* q = &m.d[(size_t) ((y * m.w + x) * 4)]; const float a = cover * (float) c.ch (24) / 255; const int v[3] = { c.ch (16), c.ch (8), c.ch (0) }; for (int i = 0; i < 3; ++i) q[i] = (uint8_t) std::lround (q[i] + a * (float) (v[i] - q[i])); q[3] = 255; }
    template <typename F> void cover (float a, float b, float x, float y, F in) { for (int j = std::max (y0, (int) b); j < std::min (y1, (int) y + 1); ++j) for (int i = std::max (x0, (int) a); i < std::min (x1, (int) x + 1); ++i) { int n = 0; for (int k = 0; k < 9; ++k) n += in ((float) i + (float) (k % 3) / 3 + 0.1667f, (float) j + (float) (k / 3) / 3 + 0.1667f); if (n) dot (i, j, (float) n / 9); } }
public:
    explicit Graphics (Image& i) : m (i), x1 (i.w), y1 (i.h) {}
    void setColour (Colour v) { c = v; } void saveState() {} void restoreState() { x0 = y0 = 0; x1 = m.w; y1 = m.h; } void reduceClipRegion (int x, int y, int w, int h) { x0 = x; y0 = y; x1 = x + w; y1 = y + h; }
    void fillRect (int x, int y, int w, int h)
    {
        const int a = std::max (x, x0), b = std::min (x + w, x1), t = std::max (y, y0), e = std::min (y + h, y1); if (a >= b || t >= e) return; const bool solid = c.ch (24) == 255; const uint8_t r = (uint8_t) c.ch (16), g = (uint8_t) c.ch (8), u = (uint8_t) c.ch (0);
        for (int j = t; j < e; ++j) for (int i = a; i < b; ++i) if (solid) { uint8_t* q = &m.d[(size_t) ((j * m.w + i) * 4)]; q[0] = r; q[1] = g; q[2] = u; q[3] = 255; } else dot (i, j, 1);
    }
    void fillPath (const Path& p) { for (auto& t : p.t) { auto side = [] (float ax, float ay, float bx, float by, float x, float y) { return (bx - ax) * (y - ay) - (by - ay) * (x - ax); }; cover (std::max (0.0f, std::min ({ t[0], t[2], t[4] })), std::max (0.0f, std::min ({ t[1], t[3], t[5] })), std::max ({ t[0], t[2], t[4] }), std::max ({ t[1], t[3], t[5] }), [&] (float x, float y) { const bool a = side (t[0], t[1], t[2], t[3], x, y) > 0, b = side (t[2], t[3], t[4], t[5], x, y) > 0, d = side (t[4], t[5], t[0], t[1], x, y) > 0; return a == b && b == d; }); } }
    void fillEllipse (float x, float y, float w, float h) { const float cx = x + w / 2, cy = y + h / 2; cover (std::max (0.0f, x), std::max (0.0f, y), x + w, y + h, [&] (float a, float b) { const float u = (a - cx) / (w / 2), v = (b - cy) / (h / 2); return u * u + v * v <= 1; }); }
    void drawImageAt (const Image& i, int, int) { m.d = i.d; }
    void drawImage (const Image& s, int dx, int dy, int dw, int dh, int sx, int sy, int, int) { for (int j = 0; j < dh; ++j) for (int i = 0; i < dw; ++i) for (int k = 0; k < 4; ++k) m.d[(size_t) (((dy + j) * m.w + dx + i) * 4 + k)] = s.d[(size_t) (((sy + j) * s.w + sx + i) * 4 + k)]; }
};
}
