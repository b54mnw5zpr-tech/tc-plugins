// g++ -O2 -std=c++17 -I../src engine_test.cpp -o t && ./t [demo.wav]
#include "Engine.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
using namespace seasick;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)
struct Buf { std::vector<float> l, r; };
static void run(Engine& e, Buf& b, double sec, double sr) { size_t n = size_t(sec * sr), o = b.l.size(); b.l.resize(o + n); b.r.resize(o + n); e.render(&b.l[o], &b.r[o], int(n)); }
static float peak(const std::vector<float>& x, size_t from = 0) { float p = 0; for (size_t i = from; i < x.size(); ++i) { CHECK(std::isfinite(x[i])); p = std::max(p, std::abs(x[i])); } return p; }
static double pitch(const std::vector<float>& x, double sr, double lo, double hi) { double best = 0, f0 = 0; for (double f = lo; f < hi; f += .1) { double a = 0, b = 0; for (size_t i = 0; i < x.size(); ++i) { double w = .5 - .5 * std::cos(2 * pi * double(i) / double(x.size())); a += w * x[i] * std::cos(2 * pi * f * double(i) / sr); b += w * x[i] * std::sin(2 * pi * f * double(i) / sr); } if (a * a + b * b > best) { best = a * a + b * b; f0 = f; } } return f0; }
int main(int argc, char** argv) {
    for (double sr : { 44100.0, 48000.0, 96000.0 }) {
        Engine e; Settings s; e.set(s); e.prepare(sr); Buf b; run(e, b, .2, sr); CHECK(peak(b.l) < 1e-6f);
        s.drift = 0; s.sub = 0; s.space = 0; e.set(s); e.prepare(sr); Buf t; e.noteOn(69, 1); run(e, t, 1, sr);
        double f = pitch(t.l, sr, 425, 455); std::printf("%.0f Hz: A4 plays at %.1f, peak %.2f\n", sr, f, peak(t.l)); CHECK(std::abs(f - 440) < 2);
        e.noteOff(69); run(e, t, 3, sr); CHECK(peak(t.l, t.l.size() - 1000) < 1e-3f); CHECK(e.activeVoices() == 0);
    }
    for (int m = 0; m < 256; ++m) {   // every knob slammed to either end, 14 notes on 10 voices
        Engine e; Settings s; s.drift = m & 1; s.warmth = (m >> 1) & 1; s.shape = (m >> 2) & 1; s.space = (m >> 3) & 1; s.attack = m & 16 ? 2.f : .001f; s.release = m & 32 ? 5.f : .02f; s.sub = (m >> 6) & 1; s.volumeDb = m & 128 ? 6.f : -40.f;
        e.set(s); e.prepare(44100); Buf b; for (int k = 0; k < 14; ++k) e.noteOn(24 + k * 7, 1); e.pitchBend(12); run(e, b, .5, 44100); e.allOff(); run(e, b, .2, 44100); CHECK(peak(b.l) < 9); CHECK(peak(b.r) < 9);
    }
    { Engine e; e.prepare(48000); Buf b; e.sustain(true); e.noteOn(60, 1); e.noteOff(60); run(e, b, 3, 48000); CHECK(e.activeVoices() == 1); e.sustain(false); run(e, b, 3, 48000); CHECK(e.activeVoices() == 0); }
    { Engine e; e.prepare(48000); Buf b; for (int k = 0; k < 10; ++k) e.noteOn(48 + k * 3, 1); auto t = std::chrono::steady_clock::now(); run(e, b, 10, 48000); std::printf("10 notes cost %.1f%% of one core\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 10); }
    if (argc > 1) {
        const double sr = 44100; Engine e; Settings s; s.drift = .55f; e.set(s); e.prepare(sr); Buf b;
        int ch[4][5] = { { 41, 56, 60, 63, 67 }, { 46, 56, 62, 65, 67 }, { 39, 55, 58, 62, 65 }, { 36, 55, 58, 63, 64 } };
        for (int rep = 0; rep < 2; ++rep) { if (rep) { s.warmth = .15f; s.shape = .7f; s.drift = .85f; e.set(s); } for (auto& c : ch) { for (int n : c) { e.noteOn(n, .8f); run(e, b, .02, sr); } run(e, b, 1.8, sr); for (int n : c) e.noteOff(n); run(e, b, .1, sr); } } run(e, b, 2, sr);
        float p = peak(b.l); std::printf("demo peak %.2f\n", p); FILE* f = std::fopen(argv[1], "wb"); auto w = [&](uint32_t v, int n) { std::fwrite(&v, 1, size_t(n), f); }; uint32_t d = uint32_t(b.l.size() * 4);
        std::fputs("RIFF", f); w(36 + d, 4); std::fputs("WAVEfmt ", f); w(16, 4); w(1, 2); w(2, 2); w(44100, 4); w(176400, 4); w(4, 2); w(16, 2); std::fputs("data", f); w(d, 4);
        for (size_t i = 0; i < b.l.size(); ++i) for (float x : { b.l[i], b.r[i] }) { int16_t q = int16_t(std::max(-1.f, std::min(1.f, x)) * 32767); std::fwrite(&q, 2, 1, f); } std::fclose(f);
    }
    std::puts("ALL PASS");
}
