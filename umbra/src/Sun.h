// The living sun: the same heat map that skin.js paints, run again for every frame with its rays swaying, flames licking outward and the surface churning.
// Movement fades to nothing at `reach`, where the picture meets the still background exactly. Plain C++, no JUCE.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
namespace umbra {
class Sun {
public:
    static constexpr int left = 260, top = 0, width = 400, height = 350, cx = 460, cy = 150, reach = 198;   // in panel pixels; the picture is drawn at double size
    Sun() {
        uint32_t s = 4242; auto R = [&s] { s = uint32_t(uint64_t(s) * 16807 % 2147483647); return float(double(s) / 2147483647.0); };   // the same dice as skin.js, so the rays start in the same places
        for (auto& q : rays) { q.angle = R() * 6.283f; q.width = .02f + R() * .05f; q.heat = (R() - .35f) * .15f; }
        for (auto& q : rays) { q.p1 = R() * tau; q.p2 = R() * tau; q.p3 = R() * tau; q.f1 = .8f + R() * 1.5f; q.f2 = 2.1f + R() * 2.6f; }
        for (size_t i = 0; i < beams.size(); ++i) { beams[i].p1 = R() * tau; beams[i].p2 = R() * tau; }
        for (size_t i = 0; i < base.size(); ++i) { const float e = float(i) * .25f; base[i] = e < 112 ? .93f - .33f * std::pow(std::max(0.0f, e - 46) / 66, .8f) : .6f * std::pow(std::max(0.0f, 1 - (e - 112) / 330), 1.25f); }
        for (size_t i = 0; i < edge.size(); ++i) edge[i] = 1 - smooth(43, 58, float(i) * .25f);
        for (size_t i = 0; i < colours.size(); ++i) colours[i] = ramp(float(i) / float(colours.size() - 1));
        grain.resize(size_t(width * height * 4)); for (auto& g : grain) g = R() + R() - 1;
        spots.resize(size_t(width * height)); field.resize(spots.size()); polar.resize(size_t((angles + 1) * rings));
        for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
            const float dx = float(x + left - cx), dy = float(y + top - cy), r = std::hypot(dx, dy); auto& q = spots[size_t(y * width + x)]; q.r = r; if (r > reach + 2) continue;
            float a = std::atan2(dy, dx); if (a < 0) a += tau; const float ai = a / tau * angles, ri = std::min(r / ringStep, float(rings) - 1.001f);
            q.a = uint16_t(std::min(int(ai), angles - 1)); q.af = ai - float(q.a); q.k = uint16_t(ri); q.kf = ri - float(q.k); q.e = std::hypot(dx / 1.2f, dy); q.live = 1 - smooth(125, float(reach) - 4, r);
        }
    }
    // `power` runs from 0 (nothing played) to 1 (notes held a long time): bigger, brighter, and beating slowly.
    // Fills a picture of width*2 x height*2 pixels, 0xAARRGGBB with the colours already multiplied by the alpha
    void draw(double seconds, float power, uint32_t* out, int stride) {
        const float t = float(std::fmod(seconds, 3600.0));
        std::fill(polar.begin(), polar.end(), 0.0f);
        for (int k = int(50 / ringStep); k < rings; ++k) {
            const float r = float(k) * ringStep, live = 1 - smooth(125, float(reach) - 4, r), in = smooth(50, 110, r), lit = smooth(45, 150, r); float* row = &polar[size_t(k * (angles + 1))];
            for (auto& q : rays) {   // each ray sways, flares and dims at its own pace, with ripples running out along it
                const float sway = live * (.075f * std::sin(t * q.f1 * .7f + q.p1 - r * .012f) + .03f * std::sin(t * q.f2 + q.p2 - r * .03f));
                const float flare = 1 + live * (.65f * std::sin(t * q.f1 + q.p2) + .45f * std::sin(r * .055f - t * q.f2 * 1.3f + q.p3));
                add(row, q.angle + sway, q.width * (1 + live * .25f * std::sin(t * q.f2 * .8f + q.p3)), (q.heat * flare + live * .035f * std::max(0.0f, std::sin(t * q.f1 * .9f + q.p3))) * in * std::exp(-r / 190));
            }
            for (auto& q : beams) add(row, q.angle + live * (.05f * std::sin(t * .8f + q.p1 - r * .01f) + .022f * std::sin(t * 2.3f + q.p2 - r * .035f)), q.width * 300 / std::max(1.0f, r), q.heat * (1 + live * (.3f * std::sin(t * 1.1f + q.p2) + .2f * std::sin(r * .05f - t * 3.2f + q.p1))) * lit * std::max(0.0f, 1 - r / q.length));
            row[angles] = row[0];
        }
        power = std::clamp(power, 0.0f, 1.0f); const float beat = .5f + .5f * std::sin(t * 3.4f), strong = power * (.72f + .28f * beat), breath = .035f * std::sin(t * .9f) + .2f * strong;
        for (size_t i = 0; i < shine.size(); ++i) { const float r = float(i); shine[i] = strong * (.62f * std::exp(-r * r / (75 * 75)) + .2f * std::exp(-r * r / (120 * 120))) * (1 - smooth(140, float(reach) - 14, r)); }
        for (int i = 0; i <= angles; ++i) { const float a = float(i) * tau / angles; flame[size_t(i)] = breath + .045f * std::sin(3 * a + t * .7f) + .035f * std::sin(5 * a - t * 1.3f + 1) + .03f * std::sin(9 * a + t * 2.1f + 2) + .018f * std::sin(16 * a - t * 3.1f); rim[size_t(i)] = 1.2f * std::sin(6 * a + t * 1.6f) + .9f * std::sin(11 * a - t * 2.4f + 1); }
        for (size_t i = 0; i < spots.size(); ++i) {
            const auto& q = spots[i]; if (q.r > reach + 2) continue;
            const float* p = &polar[size_t(q.k * (angles + 1) + q.a)]; const float* n = p + (angles + 1); const float ray = (p[0] + (p[1] - p[0]) * q.af) * (1 - q.kf) + (n[0] + (n[1] - n[0]) * q.af) * q.kf;
            const float grow = flame[q.a] + (flame[q.a + 1] - flame[q.a]) * q.af, wob = rim[q.a] + (rim[q.a + 1] - rim[q.a]) * q.af;
            float h = std::min(.93f, look(base, q.e * (1 - q.live * grow)) + ray); const float disc = look(edge, q.r + wob); h += (1 - h) * disc;
            if (q.r < 62) { const float x = float(int(i) % width) * .1f, y = float(int(i) / width) * .1f; const float churn = std::sin(x * 1.3f + t * .8f + 1.6f * std::sin(y * 1.1f - t * .6f)) + std::sin(y * 1.7f - t * .9f + 1.4f * std::sin(x * .9f + t * .5f)); h -= disc * .013f * std::max(0.0f, churn + .5f); }   // hot and cooler patches rolling over the surface
            field[i] = h;
        }
        for (int y = 0; y < height * 2; ++y) {
            uint32_t* o = out + y * stride; const int fy = y / 2, gy = std::min(height - 1, fy + (y & 1));
            for (int x = 0; x < width * 2; ++x) {
                const int fx = x / 2, gx = std::min(width - 1, fx + (x & 1)); const size_t i = size_t(fy * width + fx); const float r = spots[i].r; if (r > reach) { o[x] = 0; continue; }
                const float h = r > reach - 2 ? field[i] : (field[i] + field[size_t(fy * width + gx)] + field[size_t(gy * width + fx)] + field[size_t(gy * width + gx)]) * .25f;
                const float v = std::clamp(h + grain[size_t(y * width * 2 + x)] * (h < .6f ? .12f : .03f), 0.0f, 1.0f); uint32_t c = colours[size_t(v * float(colours.size() - 1) + .5f)];
                if (power > .002f && r < reach - 12) { const uint32_t k = uint32_t(256 * shine[size_t(r)]); auto mix = [&](int s, uint32_t to) { const uint32_t f = (c >> s) & 255; return ((f * (256 - k) + to * k) >> 8) << s; }; c = 0xff000000u | mix(16, 255) | mix(8, 240) | mix(0, 96); }
                if (r < reach - 12) { o[x] = c; continue; }
                const uint32_t a = uint32_t(255 * (float(reach) - r) / 12); auto part = [&](int s) { return (((c >> s) & 255) * a / 255) << s; }; o[x] = (a << 24) | part(16) | part(8) | part(0);
            }
        }
    }
private:
    static constexpr float tau = 6.2831853f, ringStep = 2; static constexpr int angles = 1024, rings = 102;
    struct Ray { float angle, width, heat, p1, p2, p3, f1, f2; }; struct Beam { float angle, width, heat, length, p1, p2; }; struct Place { float r = 9999, e = 0, af = 0, kf = 0, live = 0; uint16_t a = 0, k = 0; };
    static float smooth(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
    template <size_t N> static float look(const std::array<float, N>& t, float x) { x = std::clamp(x * 4, 0.0f, float(N) - 1.01f); const size_t i = size_t(x); return t[i] + (t[i + 1] - t[i]) * (x - float(i)); }
    static void add(float* row, float centre, float w, float heat) {
        const float step = tau / angles; const int from = int(std::floor((centre - 3 * w) / step)), to = from + std::min(angles - 1, int(6 * w / step) + 1);
        for (int i = from; i <= to; ++i) { const float e = (float(i) * step - centre) / w; row[size_t(((i % angles) + angles) % angles)] += heat * std::exp(-e * e); }
    }
    static uint32_t ramp(float t) {
        static constexpr float s[9][4] = { { 0, 255, 255, 255 }, { .16f, 238, 241, 255 }, { .42f, 150, 167, 244 }, { .6f, 112, 134, 230 }, { .7f, 130, 180, 150 }, { .78f, 170, 240, 30 }, { .88f, 246, 255, 20 }, { .95f, 255, 190, 0 }, { 1, 255, 45, 0 } };
        int i = 1; while (i < 8 && s[i][0] < t) ++i; const float q = (t - s[i - 1][0]) / (s[i][0] - s[i - 1][0]); uint32_t c = 255; for (int k = 1; k < 4; ++k) c = (c << 8) | uint32_t(std::clamp(s[i - 1][k] + (s[i][k] - s[i - 1][k]) * q + .5f, 0.0f, 255.0f)); return c;
    }
    std::array<Ray, 34> rays {}; std::array<Beam, 5> beams { { { -.4f, .035f, .3f, 300, 0, 0 }, { -.25f, .028f, .18f, 470, 0, 0 }, { 2.78f, .022f, .2f, 470, 0, 0 }, { -2.62f, .026f, .18f, 520, 0, 0 }, { 2.6f, .03f, .15f, 470, 0, 0 } } };
    std::array<float, 1800> base {}; std::array<float, 1000> edge {}; std::array<uint32_t, 2048> colours {}; std::array<float, angles + 1> flame {}, rim {}; std::array<float, size_t(reach) + 4> shine {};
    std::vector<float> grain, field, polar; std::vector<Place> spots;
};
}
