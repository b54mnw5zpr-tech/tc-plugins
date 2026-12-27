// Build: g++ -O2 -std=c++17 -I../src engine_test.cpp -o t. Run: ./t checks | ./t levels (prints Levels.h) | ./t demo out.wav
#include "Engine.h"
#include "Presets.h"
#include "Shuffle.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace umbra;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)
struct Buf { std::vector<float> l, r; };
static void run(Engine& e, Buf& b, double s, double sr) { size_t n = size_t(s * sr), o = b.l.size(); b.l.resize(o + n); b.r.resize(o + n); e.render(&b.l[o], &b.r[o], int(n)); }
static float peak(const Buf& b, size_t from = 0) { float p = 0; for (size_t i = from; i < b.l.size(); ++i) { CHECK(std::isfinite(b.l[i]) && std::isfinite(b.r[i])); p = std::max({ p, std::abs(b.l[i]), std::abs(b.r[i]) }); } return p; }
static float loud(const Buf& b, double sr) { size_t w = size_t(sr * .1); double best = 0; for (size_t o = 0; o + w <= b.l.size(); o += w / 2) { double s = 0; for (size_t i = o; i < o + w; ++i) s += b.l[i] * b.l[i] + b.r[i] * b.r[i]; best = std::max(best, s / double(2 * w)); } return float(10 * std::log10(best + 1e-20)); }
static double pitch(const Buf& b, double sr, double lo, double hi) { double best = 0, f0 = 0; size_t N = std::min(b.l.size(), size_t(sr)); for (double f = lo; f < hi; f += .1) { double a = 0, c = 0; for (size_t i = 0; i < N; ++i) { double w = .5 - .5 * std::cos(twoPi * double(i) / double(N)), x = (b.l[i] + b.r[i]) * w; a += x * std::cos(2 * M_PI * f * double(i) / sr); c += x * std::sin(2 * M_PI * f * double(i) / sr); } if (a * a + c * c > best) { best = a * a + c * c; f0 = f; } } return f0; }
static Buf play(int p, double sr = 44100, double hold = 1.5, double tail = 1, float vol = 999) { Engine e; Values v = valuesOf(p); if (vol < 900) v[volume] = vol; e.set(v); e.prepare(sr); Buf b; if (std::string(presets[p].group) == "Bass") e.noteOn(36, .8f); else if (std::string(presets[p].group) == "Leads") e.noteOn(67, .8f); else for (int n : { 48, 55, 60, 64 }) e.noteOn(n, .8f); run(e, b, hold, sr); e.allOff(); run(e, b, tail, sr); return b; }
int main(int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "checks";
    if (mode == "levels") { std::printf("// Made by test/engine_test.cpp so every sound is about equally loud\n#pragma once\nnamespace umbra { inline constexpr float levels[] = {"); for (int i = 0; i < numPresets; ++i) { Buf b = play(i, 44100, 4, .1, 0); std::printf("%s%.1ff", i ? ", " : " ", double(std::clamp(std::min(-15.0f - loud(b, 44100), -1.5f - 20 * std::log10(peak(b))), -30.0f, 11.5f))); } std::puts(" }; }"); return 0; }
    if (mode == "demo") {
        const double sr = 44100; Buf all; for (int i = 0; i < numPresets; ++i) { Buf b = play(i, sr, 2.2, 1.3); all.l.insert(all.l.end(), b.l.begin(), b.l.end()); all.r.insert(all.r.end(), b.r.begin(), b.r.end()); }
        FILE* f = std::fopen(argv[2], "wb"); auto w = [&](uint32_t v, int n) { std::fwrite(&v, 1, size_t(n), f); }; uint32_t d = uint32_t(all.l.size() * 4); std::fputs("RIFF", f); w(36 + d, 4); std::fputs("WAVEfmt ", f); w(16, 4); w(1, 2); w(2, 2); w(44100, 4); w(176400, 4); w(4, 2); w(16, 2); std::fputs("data", f); w(d, 4);
        for (size_t i = 0; i < all.l.size(); ++i) for (float x : { all.l[i], all.r[i] }) { int16_t q = int16_t(std::clamp(x, -1.f, 1.f) * 32767); std::fwrite(&q, 2, 1, f); }
        std::fclose(f); return 0;
    }
    if (mode == "presets") { for (int i = 0; i < numPresets; ++i) { Buf b = play(i); size_t n = b.l.size(); double hi = 0, tot = 1e-12; for (size_t k = 1; k < n; ++k) { hi += std::pow(b.l[k] - b.l[k - 1], 2); tot += b.l[k] * b.l[k]; } Buf late; late.l.assign(b.l.begin() + 48000, b.l.begin() + 62000); late.r.assign(b.r.begin() + 48000, b.r.begin() + 62000); std::printf("%-20s %-6s vol %5.1f loud %5.1f peak %.2f bright %5.0f Hz, after 1.2s %5.1f\n", presets[i].name, presets[i].group, double(valuesOf(i)[volume]), double(loud(b, 44100)), double(peak(b)), std::sqrt(hi / tot) * 44100 / twoPi, double(loud(late, 44100))); CHECK(peak(b) < 1); CHECK(loud(b, 44100) > -24); } return 0; }
    for (double sr : { 44100., 48000., 96000. }) {
        Values v = initial(); v[sub] = v[drift] = v[detune] = v[chorus] = v[reverb] = 0; Engine e; e.set(v); e.prepare(sr); Buf q; run(e, q, .1, sr); CHECK(peak(q) < 1e-6f);
        Buf b; e.noteOn(69, 1); run(e, b, 1, sr); double f = pitch(b, sr, 430, 450); std::printf("%.0f: A4 = %.1f Hz\n", sr, f); CHECK(std::abs(f - 440) < .5);
        e.noteOff(69); run(e, b, 2, sr); CHECK(peak(b, b.l.size() - 500) < 1e-3f); CHECK(e.active() == 0);
    }
    { Random r; for (int t = 0; t < 250; ++t) { Engine e; Values v = initial(); for (size_t i = 0; i < count; ++i) { float a = i < patch0 ? info[i].lo : -1, z = i < patch0 ? info[i].hi : 1, u = r.next(); v[i] = t & 1 ? (u > 0 ? z : a) : a + (z - a) * (u * .5f + .5f); } v[volume] = 0; e.set(v); e.prepare(t % 3 ? 44100 : 96000); Buf b; for (int k = 0; k < 13; ++k) e.noteOn(20 + k * 8, 1); e.pitchBend(12); e.modWheel(1); e.aftertouch(1); run(e, b, .25, 44100); e.set(initial()); run(e, b, .1, 44100); CHECK(peak(b) < 8); } std::puts("250 random and extreme settings: no blow-ups"); }
    { Engine e; e.prepare(48000); Buf b; e.pedal(true); e.noteOn(60, 1); e.noteOff(60); run(e, b, 2, 48000); CHECK(e.active() == 1); e.pedal(false); run(e, b, 2, 48000); CHECK(e.active() == 0); }
    {   // turning Sustain up while a faded note is still held brings it back
        Values v = initial(); v[sustain] = 0; v[decay] = .2f; Engine e; e.set(v); e.prepare(48000); e.noteOn(57, .8f); Buf a, b, c, d; run(e, a, 3, 48000); run(e, b, 1, 48000); v[sustain] = 1; e.set(v); run(e, c, 1, 48000); run(e, d, 5, 48000);
        std::printf("sustain: faded %.0f dB, turned up %.0f dB, 5 s later %.0f dB\n", loud(b, 48000), loud(c, 48000), loud(d, 48000)); CHECK(loud(b, 48000) < -60); CHECK(loud(c, 48000) > -30); CHECK(loud(d, 48000) > -30); e.noteOff(57); run(e, a, 4, 48000); CHECK(e.active() == 0);
    }
    {   // Shuffle: always in range, always audible, never too loud, never the same twice
        Random dice; Values now = initial(), old = now; now[bounce] = 1; float quietest = 0, loudest = -99, top = 0; double slowest = 0; int empty = 0;
        for (int t = 0; t < 150; ++t) {
            const auto a = std::chrono::steady_clock::now(); const Values v = shuffled(dice, now); slowest = std::max(slowest, std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count());
            for (size_t i = 0; i < count; ++i) { const float lo = i < patch0 ? info[i].lo : -1, hi = i < patch0 ? info[i].hi : 1; CHECK(v[i] >= lo && v[i] <= hi); }
            CHECK(v[bounce] == 1 && v[legato] == 0 && v != old); empty += v == initial(); old = v; const auto h = listen(v, v[volume]); quietest = std::min(quietest, h.loud); loudest = std::max(loudest, h.loud); top = std::max(top, h.peak);
            Values w = v; w[bounce] = 0; Engine e; e.set(w); e.prepare(44100); Buf b; e.noteOn(t % 2 ? 36 : 76, 1); run(e, b, .5, 44100); CHECK(peak(b) < 1.5f);
        }
        std::printf("shuffle, 150 rolls: %.1f to %.1f dB, peak %.2f, slowest %.0f ms\n", quietest, loudest, top, slowest * 1000); CHECK(quietest > -23 && loudest < -12 && top < 1 && empty == 0);
    }
    {   // every one of the 64 patch cables does something, both ways up
        Values base = initial(); base[sustain] = 1; base[fm] = base[fold] = .3f; base[blend] = .5f; int heard = 0; auto play = [](const Values& v) { Engine e; e.set(v); e.prepare(48000); e.modWheel(.8f); Buf b; e.noteOn(69, 1); run(e, b, .8, 48000); return b; }; base[cable(7, 1)] = .01f; const Buf dry = play(base);
        bool seen[count] {}; for (int s = 0; s < 8; ++s) for (int d = 0; d < 8; ++d) { const int i = cable(s, d); CHECK(i >= patch0 && i < count && !seen[i]); seen[i] = true; CHECK(sourceOf(i) == s && destOf(i) == d); bool both = true; for (float amount : { .8f, -.8f }) { auto v = base; v[size_t(i)] = amount; const Buf b = play(v); double diff = 0, all = 0; for (size_t n = 0; n < b.l.size(); ++n) { CHECK(std::isfinite(b.l[n])); diff += std::abs(b.l[n] - dry.l[n]); all += std::abs(dry.l[n]); } both = both && diff > all * .02; } if (both) ++heard; else std::printf("  no effect: %s > %s\n", sources[s], dests[d]); }
        std::printf("patch cables that change the sound: %d of 64\n", heard); CHECK(heard == 64);
    }
    {   // legato: one note, slides between connected keys, falls back to the key still held
        Values v = initial(); v[sub] = v[drift] = v[detune] = v[chorus] = v[reverb] = v[envAmt] = v[shapeA] = v[shapeB] = 0; v[legato] = v[porta] = v[sustain] = 1; v[glide] = .3f;
        Engine e; e.set(v); e.prepare(48000); Buf a, b, c, d; e.noteOn(57, .8f); run(e, a, .5, 48000); e.noteOn(69, .8f); run(e, b, .06, 48000); CHECK(e.active() == 1); const double mid = pitch(b, 48000, 200, 460); run(e, b, 1, 48000); b.l.erase(b.l.begin(), b.l.begin() + 24000); b.r.erase(b.r.begin(), b.r.begin() + 24000);
        const double top = pitch(b, 48000, 200, 460); e.noteOff(69); run(e, c, 1, 48000); run(e, d, .5, 48000); const double back = pitch(d, 48000, 200, 460); std::printf("legato slide: 220 Hz, passing %.0f, lands %.1f, back to %.1f\n", mid, top, back); CHECK(mid > 230 && mid < 430); CHECK(std::abs(top - 440) < 1); CHECK(std::abs(back - 220) < 1); e.noteOff(57); run(e, d, 2, 48000); CHECK(e.active() == 0);
    }
    {   // bounce: one held key climbs the octaves on the beat, then comes back down
        Values v = initial(); v[sub] = v[drift] = v[detune] = v[chorus] = v[reverb] = v[envAmt] = v[shapeA] = v[shapeB] = 0; v[bounce] = 1; v[bounceRate] = 0; v[bounceOct] = 3; v[sustain] = 1; v[release] = .02f;
        Engine e; e.set(v); e.prepare(48000); e.clockFrom(120, 0, false); e.noteOn(57, .8f); const double want[5] = { 220, 440, 880, 440, 220 }; std::printf("bounce:"); for (double w : want) { Buf skip, b; run(e, skip, .1, 48000); run(e, b, .2, 48000); run(e, skip, .2, 48000); const double f = pitch(b, 48000, w - 15, w + 15); std::printf(" %.0f", f); CHECK(loud(b, 48000) > -30); CHECK(std::abs(f - w) < 3); } std::puts(""); e.noteOff(57); Buf q; run(e, q, 1, 48000); CHECK(e.active() == 0);
    }
    {   // play a bright high saw and measure anything that is not a true harmonic (digital fizz)
        const double sr = 48000, f = 2093.0045; Values v = initial(); v[sub] = v[drift] = v[detune] = v[chorus] = v[reverb] = v[envAmt] = v[blend] = 0; v[cutoff] = 18000; v[sustain] = 1; v[reso] = v[drive] = 0;
        Engine e; e.set(v); e.prepare(sr); Buf b; e.noteOn(96, 1); run(e, b, 1.5, sr); const size_t N = 24000, o = 40000; double harm = 0, junk = 0;
        for (double q = 100; q < 16000; q += 40.0) { double x = q; const double near = std::round(q / f) * f; const bool h = near > 0 && std::abs(q - near) < 21; if (h) x = near; double a = 0, c = 0; for (size_t i = 0; i < N; ++i) { const double w = .42 - .5 * std::cos(2 * M_PI * double(i) / N) + .08 * std::cos(4 * M_PI * double(i) / N), y = w * b.l[o + i]; a += y * std::cos(2 * M_PI * x * double(i) / sr); c += y * std::sin(2 * M_PI * x * double(i) / sr); } const double p = a * a + c * c; if (h) harm = std::max(harm, p); else if (std::abs(q - near) > 60) junk = std::max(junk, p); }
        const double dB = 10 * std::log10(junk / harm); std::printf("digital fizz on a high note: %.0f dB below the sound\n", -dB); CHECK(dB < -50);
    }
    { Engine e; e.set(valuesOf(11)); e.prepare(48000); Buf b; for (int k = 0; k < 10; ++k) e.noteOn(48 + k * 3, 1); auto t = std::chrono::steady_clock::now(); run(e, b, 8, 48000); std::printf("10 notes at once: %.1f%% of one core\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() / .08); }
    std::puts("ALL PASS");
}
