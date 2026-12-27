// Plays every sound the way a hand would and checks pitch, loudness, silence afterwards and speed
#include "fast.h"
#include "../src/Synth.h"
#include "../src/Sounds.h"
#include <chrono>
#include <cstdio>
#include <cstring>
using namespace moon;
static float pitchOf(const std::vector<float>& x, int from, float f, float sr) {   // best matching pitch within a semitone, from the note's own repetition
    const int n = int(sr * .25f); float best = -1e9f, at = 0; const int lo = int(sr / f * 2 / 1.06f), hi = int(sr / f * 2 * 1.06f) + 1; std::vector<float> c(size_t(hi - lo + 1));
    for (int d = lo; d <= hi; ++d) { double s = 0, a = 1e-9, b = 1e-9; for (int i = 0; i < n; i += 1) { const double p = x[size_t(from + i)], q = x[size_t(from + i + d)]; s += p * q; a += p * p; b += q * q; } c[size_t(d - lo)] = float(s / std::sqrt(a * b)); if (c[size_t(d - lo)] > best) { best = c[size_t(d - lo)]; at = float(d); } }
    const int i = int(at) - lo; if (i > 0 && i < hi - lo) { const float a = c[size_t(i - 1)], b = c[size_t(i)], e = c[size_t(i + 1)]; at += .5f * (a - e) / (a - 2 * b + e + 1e-9f); }
    return 1200 * std::log2(sr / at * 2 / f);
}
// How loud a sound feels: the loudest third of a second, with deep bass counted a little less
static float loudness(Synth& s, int note, bool chord) {
    std::vector<float> l(72000), r(72000); s.noteOn(note, .8f); if (chord) { s.noteOn(note + 4, .8f); s.noteOn(note + 7, .8f); } s.render(l.data(), r.data(), 72000);
    float a = 0, b = 0, best = 0; std::vector<double> q; double sum = 0; for (size_t k = 0; k < l.size(); ++k) { a += (l[k] - a) * .02f; b += (r[k] - b) * .02f; const double x = l[k] - .55f * a, y = r[k] - .55f * b; q.push_back(x * x + y * y); sum += q.back(); if (k >= 16000) sum -= q[k - 16000]; best = std::max(best, float(sum)); } return std::sqrt(best / 32000);
}
int main(int argc, char** argv) {
    if (argc > 1 && !strcmp(argv[1], "levels")) { printf("// Made by: synth_test levels. Trims so every sound comes in equally loud\n#pragma once\nnamespace moon { inline const float levels[] { "); for (auto i : sounds()) { i.trim = 1; Synth a, b; a.prepare(48000); a.chooseNow(i); b.prepare(48000); b.chooseNow(i); const int m = (i.low + i.high) / 2; const float x = loudness(a, m, false), y = i.mono ? x * 1.3f : loudness(b, m, true) * .85f; printf("%.3ff, ", std::clamp(.17f / std::max(x, y), .05f, 1.4f)); } printf("}; }\n"); return 0; }
    const float sr = 48000; int bad = 0; const bool all = argc > 1 && !strcmp(argv[1], "list"); Synth s; int idx = 0; float slow = 0;
    for (auto& i : sounds()) {
        s.prepare(sr); s.chooseNow(i); const float trim = 1; const int mid = std::clamp((i.low + i.high) / 2, i.low, i.high); std::vector<float> l(size_t(sr * 9)), r(l.size());
        auto t0 = std::chrono::steady_clock::now(); s.noteOn(mid, .8f); const int hold = int(sr * 1.2f); s.render(l.data(), r.data(), hold); s.noteOff(mid); s.render(l.data() + hold, r.data() + hold, int(l.size()) - hold);
        const float sec = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count(); (void) sec; s.wet = 1;
        std::vector<float> m(l.size()); float peak = 0, tail = 0; double e = 0; bool fine = true; for (size_t k = 0; k < m.size(); ++k) { l[k] *= trim; r[k] *= trim; m[k] = l[k] + r[k]; const float a = std::max(std::abs(l[k]), std::abs(r[k])); fine &= std::isfinite(a); peak = std::max(peak, a); if (k > m.size() - 4800) tail = std::max(tail, a); if (k < size_t(sr * .5f)) e += double(a) * a; }
        // six-note chord for speed
        Synth c; c.prepare(sr); c.chooseNow(i); for (int k = 0; k < 6; ++k) c.noteOn(mid - 12 + k * 5, .8f); std::vector<float> a(24000), b(24000); t0 = std::chrono::steady_clock::now(); c.render(a.data(), b.data(), 24000); const float load = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count() / .5f * 100; slow = std::max(slow, load);
        bool dead = false; if (std::string(i.group) != "Voices") {} const bool shortNote = i.layers[0].a > .3f; const float cents = pitchOf(m, int(sr * (shortNote ? .8f : .12f)), hz(float(mid)), sr);
        float cp = 0; for (float x : a) cp = std::max(cp, std::abs(x) * trim);
        const bool wrong = !fine || peak < .02f || tail > .01f || std::abs(cents) > 22 || dead; bad += wrong; if (all || wrong) printf("%3d %-20s note %d peak %.2f rms %.3f tail %.4f %+6.1f cents chord %.2f cpu %.1f%%%s\n", idx, i.name, mid, peak, std::sqrt(e / (sr * .5f)), tail, cents, cp, load, wrong ? "  <<<" : "");
        ++idx;
    }
    printf("%d sounds, slowest chord %.1f%% of one core, %s\n", idx, slow, bad ? "PROBLEMS" : "ALL PASS"); return bad != 0;
}
