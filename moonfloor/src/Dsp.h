// Building blocks shared by both sides of the plugin. Plain C++, no JUCE, so it can be tested on its own.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
namespace moon {
constexpr float twoPi = 6.283185307f;
struct Random { uint32_t s = 0x9d2c5681; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(int32_t(s)) / 2147483648.0f; } float unit() { return next() * .5f + .5f; } };
inline float soft(float x) { x = std::clamp(x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }
inline float blep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1; }
    if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
    return 0;
}
inline float saw(float p, float dt) { return 2 * p - 1 - blep(p, dt); }
inline float pulse(float p, float dt, float w) { float h = p + 1 - w; if (h >= 1) h -= 1; return saw(p, dt) - saw(h, dt); }   // two saws make a pulse of any width, already centred
inline float tri(float p) { return p < .5f ? 4 * p - 1 : 3 - 4 * p; }
inline float sine(float p) {   // fast and clean enough to stack dozens of them
    p -= .25f; p -= std::floor(p); const float x = p < .5f ? p * 4 - 1 : 3 - p * 4, x2 = x * x;
    return -(x * (1.5707903f + x2 * (-.6458856f + x2 * (.0794344f - x2 * .0043330f))));
}
inline float hz(float note) { return 440 * std::exp2((note - 69) / 12); }
inline float fall(float seconds, float rate) { return std::exp(-1 / (std::max(seconds, 1e-4f) * rate)); }

// State-variable filter: low, band and high at once, stays stable while it moves
struct Svf {
    float a = 0, b = 0, g = .1f, k = 1, a1 = 1, a2 = 0, a3 = 0, low = 0, band = 0, high = 0;
    void tune(float f, float q, float rate) { g = std::tan(3.14159265f * std::clamp(f / rate, .0001f, .47f)); k = 1 / q; a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    void run(float x) { const float v3 = x - b, v1 = a1 * a + a2 * v3, v2 = b + a2 * a + a3 * v3; a = 2 * v1 - a; b = 2 * v2 - b; low = v2; band = v1; high = x - k * v1 - v2; }
    float runLow(float x) { run(x); return low; }
    float runBand(float x) { run(x); return band * k; }
    float runHigh(float x) { run(x); return high; }
    float runPeak(float x, float gain) { run(x); return x + band * k * gain; }
};
// Four-stage transistor ladder. Every stage saturates a little, which is where the warmth comes from
struct Ladder {
    float z[4] {};
    float run(float x, float g, float k) {
        const float G = g / (1 + g), i = 1 / (1 + g), S = ((z[0] * G + z[1]) * G + z[2]) * G * i + z[3] * i, G4 = G * G * G * G;
        const float in = x * (1 + .5f * k), y = (G4 * in + S) / (1 + k * G4);
        float u = soft(in - k * y);
        for (float& s : z) { const float v = (soft(u * 1.1f) * .909f - s) * G; u = v + s; s = u + v; }
        return u;
    }
};
// Halves the sample rate cleanly after everything that adds harmonics
struct Half {
    std::array<float, 48> h {}; int at = 0;
    static const std::array<float, 48>& taps() {
        static const auto t = [] { std::array<float, 48> c {}; float sum = 0;
            for (int i = 0; i < 47; ++i) { const float n = float(i - 23), w = .42f - .5f * std::cos(twoPi * i / 46) + .08f * std::cos(2 * twoPi * i / 46); c[size_t(i)] = (n == 0 ? .5f : std::sin(1.5707963f * n) / (3.14159265f * n)) * w; sum += c[size_t(i)]; }
            for (auto& v : c) v /= sum; return c; }();
        return t;
    }
    float run(float a, float b) {
        push(a); push(b); const auto& t = taps(); float y = t[23] * h[size_t((at + 48 - 24) % 48)];
        for (int i = 0; i < 47; i += 2) y += t[size_t(i)] * h[size_t((at + 47 - i) % 48)];
        return y;
    }
    void push(float x) { h[size_t(at)] = x; at = (at + 1) % 48; }
};
struct Delay {
    std::vector<float> b; int at = 0;
    void size(float seconds, float rate) { b.assign(size_t(seconds * rate) + 8, 0.0f); at = 0; }
    void write(float x) { b[size_t(at)] = x; if (++at >= int(b.size())) at = 0; }
    float read(float d) const {
        const int n = int(b.size()); d = std::clamp(d, 1.0f, float(n - 3)); const int i = int(d); const float f = d - float(i);
        int p = at - i; if (p < 0) p += n; int q = p - 1; if (q < 0) q += n; return b[size_t(p)] * (1 - f) + b[size_t(q)] * f;
    }
};
// A studio plate: eight crossed delay lines behind four smearing filters
struct Plate {
    Delay pre, line[8], ap[4]; float damp[8] {}, lowCut[8] {}, lfo = 0, rate = 48000;
    void prepare(float r) {
        rate = r; pre.size(.12f, r);
        const float L[8] = { .0307f, .0349f, .0391f, .0437f, .0493f, .0561f, .0631f, .0709f }, A[4] = { .0047f, .0036f, .0127f, .0093f };
        for (int i = 0; i < 8; ++i) { len[i] = L[i]; line[i].size(L[i] + .004f, r); damp[i] = lowCut[i] = 0; } for (int i = 0; i < 4; ++i) { alen[i] = A[i]; ap[i].size(A[i], r); }
    }
    void run(float in, float seconds, float bright, float preMs, float& L, float& R) {
        pre.write(in); float x = pre.read(1 + preMs * .001f * rate);
        for (int i = 0; i < 4; ++i) { const float d = ap[i].read(alen[i] * rate), y = d - .62f * x; ap[i].write(x + .62f * y); x = y; }
        lfo += .7f / rate; if (lfo > 1) lfo -= 1;
        float v[8], sum = 0; if (seconds != last) { last = seconds; for (int i = 0; i < 8; ++i) g[i] = std::pow(10.0f, -3 * len[i] / seconds); }
        const float c = std::clamp(bright, .05f, 1.0f);
        for (int i = 0; i < 8; ++i) { const float w = i < 2 ? sine(lfo + i * .25f) * .0006f * rate : 0; damp[i] += (line[i].read(len[i] * rate + w) - damp[i]) * c; lowCut[i] += (damp[i] - lowCut[i]) * .012f; v[i] = (damp[i] - lowCut[i]) * g[i]; sum += v[i]; }
        for (int i = 0; i < 8; ++i) line[i].write((i & 1 ? -x : x) * .35f + v[i] - sum * .25f);
        L = v[0] - v[3] + v[4] - v[7]; R = v[1] - v[2] + v[5] - v[6];
    }
    float len[8] {}, alen[4] {}, g[8] {}, last = 0;
};
}
