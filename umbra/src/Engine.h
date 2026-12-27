// Umbra's sound engine. Plain C++, no JUCE, so it can be tested on its own.
#pragma once
#include "Params.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
namespace umbra {
constexpr float twoPi = 6.283185307f;
struct Random { uint32_t s = 0x9d2c5681; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(s) / 2147483648.0f - 1.0f; } };

// Rounds off hard edges so high notes stay smooth instead of fizzy
inline float blep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1; }
    if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
    return 0;
}
// 0 sine, 1/3 triangle, 2/3 saw, 1 square, and everything in between
inline float wave(float p, float dt, float shape) {
    const float s = shape * 3;
    auto saw = [&] { return (2 * p - 1 - blep(p, dt)) * 0.8f; };
    auto tri = [&] { return p < 0.5f ? 4 * p - 1 : 3 - 4 * p; };
    if (s < 1) return -std::cos(twoPi * p) * (1 - s) + tri() * s;
    if (s < 2) return tri() * (2 - s) + saw() * (s - 1);
    float h = p + 0.5f; if (h >= 1) h -= 1;
    const float square = ((p < 0.5f ? -1.0f : 1.0f) - blep(p, dt) + blep(h, dt)) * 0.62f;
    return saw() * (3 - s) + square * (s - 2);
}
// Smooth clipping, cheap enough to use in every filter stage
inline float soft(float x) { x = std::clamp(x, -3.0f, 3.0f); return x * (27 + x * x) / (27 + 9 * x * x); }
// Four-stage ladder low-pass with the soft clipping that makes analog filters sound warm
struct Ladder {
    float z[4] {};
    float run(float x, float g, float k, float push) {
        const float G = g / (1 + g), i = 1 / (1 + g);
        const float S = ((z[0] * G + z[1]) * G + z[2]) * G * i + z[3] * i;
        const float in = x * push * (1 + 0.45f * k), G4 = G * G * G * G;
        const float y4 = (G4 * in + S) / (1 + k * G4);
        float u = std::tanh(in - k * y4);
        for (float& s : z) { const float v = (soft(u * 1.15f) * .87f - s) * G; u = v + s; s = u + v; }   // each stage gives a little, like transistors do
        return u;
    }
};
struct Voice {
    int note = -1; bool held = false, on = false; int stage = 0; uint64_t age = 0;
    float body = 0, env = 0, fenv = 0, vel = 0, random = 0, pitch = 60, pa = 0, pb = 0, ps = 0, lfo = 0, slow = 0, pink = 0; bool frise = false;
    float wander[3] {}, aim[3] {}, tolerance = 0, slack = 0, hold = 0; int wanderCount = 0;
    float dtA = 0, dtB = 0, g = 0, fm = 0, sA = 0, sB = 0, gl = 0, gr = 0; bool fresh = true; Ladder filter;
};
class Engine {
public:
    static constexpr int numVoices = 10, chunk = 8;
    void prepare(double rate) {
        sr = float(rate); osr = sr * 2;
        for (auto& v : voices) v = Voice {};
        wheel = pressure = bend = 0; sustainPedal = false; keyCount = 0; hopNote = -1; bouncing = on(bounce); crushPos = 1; crushL = crushR = 0; lastPitch = -1; cur = target; fill = chunk;
        auto size = [this](std::vector<float>& b, float s) { b.assign(size_t(s * sr) + 8, 0.0f); };
        size(cho, .05f); size(ecL, 1.35f); size(ecR, 1.35f); choPos = ecPos = 0;
        const float len[8] = { .0371f, .0419f, .0467f, .0533f, .0593f, .0677f, .0769f, .0883f }, ap[4] = { .0051f, .0067f, .0113f, .0127f };
        for (size_t i = 0; i < 8; ++i) { size(line[i], len[i]); linePos[i] = 0; damp[i] = 0; }
        for (size_t i = 0; i < 4; ++i) { size(diff[i], ap[i]); diffPos[i] = 0; }
        std::fill(std::begin(hL), std::end(hL), 0.0f); std::fill(std::begin(hR), std::end(hR), 0.0f); hPos = 0;
        ecTime = cur[echoTime]; lpL = lpR = 0; choLfo = verbLfo = 0; dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0;
    }
    void set(const Values& v) { target = v; }
    void pitchBend(float semitones) { bend = semitones; }
    void modWheel(float x) { wheel = x; }
    void aftertouch(float x) { pressure = x; }
    // The computer's tempo and song position, so Bounce lands on the beat
    void clockFrom(double bpm, double beat, bool playing) { tempo = float(std::clamp(bpm, 20.0, 400.0)); rolling = playing; if (playing) songBeat = beat; }
    bool holding() const { return keyCount > 0; }
    int active() const { int n = 0; for (auto& v : voices) n += v.on; return n; }
    void noteOn(int note, float velocity) {
        for (size_t i = 0; i < keyCount; ++i) if (keys[i].note == note) { erase(i); break; }
        if (keyCount == keys.size()) erase(0);
        const bool first = keyCount == 0; keys[keyCount++] = { note, velocity, true };
        if (!bouncing) return start(note, velocity);
        if (first) { step = 0; if (!rolling) songBeat = 0; slot = slotNow(); hop(); }
    }
    void noteOff(int note) {
        for (size_t i = 0; i < keyCount; ++i) if (keys[i].note == note) { if (sustainPedal) keys[i].down = false; else { erase(i); if (!bouncing) stop(note); } break; }
        if (bouncing && keyCount == 0) quiet();
    }
    void pedal(bool d) {
        sustainPedal = d; if (d) return;
        for (size_t i = keyCount; i-- > 0;) if (!keys[i].down) { const int n = keys[i].note; erase(i); if (!bouncing) stop(n); }
        if (bouncing && keyCount == 0) quiet();
    }
    void allOff() { sustainPedal = false; keyCount = 0; quiet(); }

    void render(float* L, float* R, int n) {
        for (int i = 0; i < n; ++i) {
            if (fill >= chunk) { block(); fill = 0; }
            float l = outL[fill], r = outR[fill]; ++fill;
            if (cur[crush] > .002f) {   // old sampler grit: fewer samples, fewer steps
                const float c = cur[crush]; crushPos += 1 / (1 + c * c * 34 * sr / 48000);
                if (crushPos >= 1) { crushPos -= 1; const float q = std::exp2(11 - 7.5f * c); crushL = std::round(l * q) / q; crushR = std::round(r * q) / q; }
                const float m = std::min(1.0f, c * 12); l += (crushL - l) * m; r += (crushR - r) * m;
            }
            effects(l, r);
            const float gain = std::pow(10.0f, cur[volume] * .05f) * 1.8f;
            L[i] = dc(0, l) * gain; R[i] = dc(1, r) * gain;
        }
    }
private:
    struct Key { int note; float vel; bool down; };
    void erase(size_t i) { for (; i + 1 < keyCount; ++i) keys[i] = keys[i + 1]; --keyCount; }
    void quiet() { for (auto& v : voices) { v.held = false; v.stage = 3; } hopNote = -1; }
    bool on(P p) const { return target[p] > .5f; }
    void start(int note, float velocity) {
        Voice* v = nullptr;
        if (on(legato)) {   // one note at a time; connected notes keep ringing instead of starting over
            for (auto& x : voices) if (x.on && x.held && (!v || x.age > v->age)) v = &x;
            if (v) { for (auto& x : voices) if (&x != v) { x.held = false; x.stage = 3; } if (!on(porta)) v->pitch = float(note); v->note = note; v->vel = velocity; lastPitch = float(note); return; }
            for (auto& x : voices) { x.held = false; x.stage = 3; }
        }
        for (auto& x : voices) if (x.on && x.note == note) v = &x;
        if (!v) for (auto& x : voices) if (!x.on && (!v || x.age < v->age)) v = &x;
        if (!v) for (auto& x : voices) if (x.stage == 3 && (!v || x.env < v->env)) v = &x;
        if (!v) for (auto& x : voices) if (x.stage == 2 && x.env < .001f && (!v || x.age < v->age)) v = &x;   // held, but already faded out
        if (!v) for (auto& x : voices) if (!v || x.age < v->age) v = &x;
        if (!v->on) { v->env = 0; v->fenv = 0; v->body = 0; v->filter = Ladder {}; v->pa = .25f; v->pb = std::abs(rng.next()); v->ps = .25f; v->fresh = true; for (float& w : v->wander) w = rng.next(); }
        v->pitch = on(porta) && !on(legato) && lastPitch >= 0 ? lastPitch : float(note); lastPitch = float(note);
        v->note = note; v->vel = velocity; v->held = true; v->on = true; v->stage = 1; v->frise = true; v->age = ++clock;
        v->random = v->hold = rng.next(); v->tolerance = rng.next(); v->slack = rng.next(); v->lfo = std::abs(rng.next()); v->slow = std::abs(rng.next()); v->wanderCount = 0;
    }
    void stop(int note) {
        if (on(legato) && !bouncing && keyCount > 0) { for (auto& v : voices) if (v.held && v.note == note) { const auto& k = keys[keyCount - 1]; start(k.note, k.vel); return; } return; }   // fall back to the key still held
        for (auto& v : voices) if (v.held && v.note == note) { v.held = false; v.stage = 3; }
    }
    float stepLength() const { return beatLengths[std::clamp(int(target[bounceRate] + .5f), 0, 5)]; }
    long long slotNow() const { return (long long) std::floor(songBeat / double(stepLength()) + 1e-6); }
    void hop() {   // climb through the held notes and octaves, then back down
        std::array<int, 64> n {}; int c = 0; const int oct = std::clamp(int(target[bounceOct] + .5f), 1, 4);
        for (int o = 0; o < oct; ++o) for (size_t i = 0; i < keyCount; ++i) if (keys[i].note + o * 12 < 128) n[size_t(c++)] = keys[i].note + o * 12;
        if (c == 0) return; std::sort(n.begin(), n.begin() + c); const int lap = c > 1 ? c * 2 - 2 : 1, k = step++ % lap, next = n[size_t(k < c ? k : lap - k)];
        const int old = hopNote; const float vel = keys[keyCount - 1].vel; if (!on(legato) && old >= 0) stop(old);
        start(next, vel); hopNote = next; gate = false;
    }
    void bounceTick() {
        if (on(bounce) != bouncing) { quiet(); bouncing = on(bounce); step = 0; slot = -1; if (!rolling) songBeat = 0; if (!bouncing) keyCount = 0; }
        songBeat += double(chunk) / double(sr) * double(tempo) / 60;
        if (const auto s = slotNow(); s != stepSlot) { stepSlot = s; stepAim = rng.next(); }   // Steps: a new random value on every beat division
        stepNow += (stepAim - stepNow) * (1 - std::exp(-float(chunk) / (.002f * sr)));
        if (!bouncing || keyCount == 0) return;
        const auto now = slotNow(); if (now != slot) { slot = now; hop(); }
        else if (!gate && !on(legato) && songBeat / double(stepLength()) - double(now) > .7) { gate = true; stop(hopNote); }
    }
    // Output stage: leans to one side like a transformer, which adds the sweet even harmonics
    inline static const float rest = std::tanh(.16f);
    static float warm(float x) { return (std::tanh(x * .36f + .16f) - rest) * 1.03f; }
    static float coef(float seconds, float rate) { return 1 - std::exp(-1 / (std::max(.0005f, seconds) * rate)); }
    void block() {
        const float ease = 1 - std::exp(-float(chunk) / (.012f * sr));
        for (size_t i = 0; i < count; ++i) cur[i] += (target[i] - cur[i]) * ease;
        for (int i = 0; i < chunk * 2; ++i) busL[i] = busR[i] = 0;
        bounceTick();
        for (auto& v : voices) if (v.on) voice(v);
        for (int i = 0; i < chunk; ++i) {   // back down to normal rate through a steep filter
            for (int k = 0; k < 2; ++k) { hL[hPos] = hL[hPos + taps] = warm(busL[i * 2 + k]); hR[hPos] = hR[hPos + taps] = warm(busR[i * 2 + k]); hPos = (hPos + 1) % taps; }
            float l = 0, r = 0; for (int t = 0; t < taps; ++t) { l += hL[hPos + t] * fir()[t]; r += hR[hPos + t] * fir()[t]; }
            outL[i] = l; outR[i] = r;
        }
    }
    void voice(Voice& v) {
        const float dtc = float(chunk) / sr;
        if (v.frise) { v.fenv += dtc / std::max(.001f, cur[attack]); if (v.fenv >= 1) { v.fenv = 1; v.frise = false; } }
        else v.fenv *= std::exp(-dtc * 3 / cur[snap]);
        v.lfo += cur[lfoRate] * dtc; if (v.lfo >= 1) { v.lfo -= std::floor(v.lfo); v.hold = rng.next(); }
        if (--v.wanderCount <= 0) { v.wanderCount = int((.3f + .3f * std::abs(rng.next())) / dtc); for (float& a : v.aim) a = rng.next(); }
        for (int i = 0; i < 3; ++i) v.wander[i] += (v.aim[i] - v.wander[i]) * dtc * 3;
        v.slow += cur[lfoRate] * .125f * dtc; v.slow -= std::floor(v.slow);
        const float src[8] = { std::sin(twoPi * v.lfo) * (1 - cur[chaos]) + v.hold * cur[chaos], v.fenv, v.random, v.vel * 2 - 1, std::sin(twoPi * v.slow), stepNow, std::clamp((v.pitch - 60) / 30, -1.0f, 1.0f), wheel };
        float m[8] {}; for (int s = 0; s < 8; ++s) for (int d = 0; d < 8; ++d) m[d] += src[s] * cur[size_t(cable(s, d))];
        float pm = 0, wheelUsed = 0; for (int d = 0; d < 8; ++d) wheelUsed = std::max(wheelUsed, std::abs(cur[size_t(cable(7, d))]));
        for (int s = 0; s < 8; ++s) { const float a = cur[size_t(cable(s, 0))]; pm += src[s] * a * std::abs(a) * 36; }  // gentle near zero
        v.pitch += (float(v.note) - v.pitch) * (on(porta) ? 1 - std::exp(-dtc * 4 / cur[glide]) : 1);
        const float d = cur[drift], base = v.pitch + bend + pm + (wheelUsed > .004f ? 0 : wheel) * .35f * std::sin(twoPi * v.lfo);
        auto step = [this](float n) { return std::min(.24f, 440 * std::exp2((n - 69) / 12) / osr); };
        const float dA = step(base - cur[detune] * .005f + d * .13f * v.wander[0]), dB = step(base + cur[tuneB] + cur[detune] * .005f + d * .13f * v.wander[1]);
        const float oct = cur[envAmt] * std::abs(cur[envAmt]) * 7 * v.fenv * (.4f + .6f * v.vel) + m[2] * 4 + (v.pitch - 60) / 12 * .45f + pressure * 1.5f + d * (.12f * v.wander[2] + .15f * v.tolerance) + (v.vel - .7f) * .6f;
        const float hz = std::clamp(cur[cutoff] * std::exp2(oct), 25.0f, std::min(20000.0f, osr * .4f));
        const float g1 = std::tan(twoPi * .5f * hz / osr), f1 = std::clamp(cur[fm] * cur[fm] * 1.6f + m[3] * std::abs(m[3]) * 1.6f, 0.0f, 3.0f);
        const float s1 = std::clamp(cur[shapeA] + m[1] * .7f, 0.0f, 1.0f), s2 = std::clamp(cur[shapeB] + m[1] * .7f, 0.0f, 1.0f);
        const float spread = float(int(v.age % 5) - 2) * .16f, pan = std::clamp(spread + m[4], -1.0f, 1.0f) * .7854f + .7854f;
        const float amp = (.35f + .65f * v.vel) * std::clamp(1 + m[7], 0.0f, 1.6f), gl1 = std::cos(pan) * amp, gr1 = std::sin(pan) * amp;
        if (v.fresh) { v.dtA = dA; v.dtB = dB; v.g = g1; v.fm = f1; v.sA = s1; v.sB = s2; v.gl = gl1; v.gr = gr1; v.fresh = false; }
        constexpr float w = 1.0f / (chunk * 2);
        const float iA = (dA - v.dtA) * w, iB = (dB - v.dtB) * w, ig = (g1 - v.g) * w, ifm = (f1 - v.fm) * w, i1 = (s1 - v.sA) * w, i2 = (s2 - v.sB) * w, il = (gl1 - v.gl) * w, ir = (gr1 - v.gr) * w;
        const float part = 1 + .18f * d * v.slack;   // no two voices have quite the same parts
        const float ca = coef(cur[attack] * .62f * part, osr), cd = coef(cur[decay] * .33f * part, osr), cr = coef(cur[release] * .22f * part, osr);
        const float k = std::clamp(cur[reso] + m[5] * .7f, 0.0f, 1.0f) * 4.05f, dr = cur[drive], push = .6f + dr * 1.2f + dr * dr * 9, makeup = 1.35f / (.62f + push * .42f), thick = dr * .9f;
        const float lvA = std::cos(cur[blend] * 1.5708f), lvB = std::sin(cur[blend] * 1.5708f), nz = cur[noise] * cur[noise] * .9f, rg = cur[ring], fd = std::clamp(cur[fold] + m[6] * .8f, 0.0f, 1.0f);
        const float bodyCoef = 1 - std::exp(-twoPi * 180 / osr);
        for (int i = 0; i < chunk * 2; ++i) {
            v.dtA += iA; v.dtB += iB; v.g += ig; v.fm += ifm; v.sA += i1; v.sB += i2; v.gl += il; v.gr += ir;
            if (v.stage == 1) { v.env += (1.25f - v.env) * ca; if (v.env >= 1) { v.env = 1; v.stage = 2; } }
            else if (v.stage == 2) v.env += (cur[sustain] - v.env) * cd;
            else v.env -= v.env * cr;
            v.pa += v.dtA; if (v.pa >= 1) v.pa -= 1; v.pb += v.dtB; if (v.pb >= 1) v.pb -= 1; v.ps += v.dtA * .5f; if (v.ps >= 1) v.ps -= 1;
            float p = v.pa; if (v.fm > .0005f) { p += v.fm * std::sin(twoPi * v.pb); p -= std::floor(p); }
            const float white = rng.next(); v.pink += (white - v.pink) * .12f;
            const float a = wave(p, v.dtA, v.sA), b = wave(v.pb, v.dtB, v.sB);
            float x = (a * lvA + b * lvB) * (1 - rg) + a * b * rg * 1.6f + wave(v.ps, v.dtA * .5f, .8f) * cur[sub] * .9f + (v.pink * 1.6f + white * .25f) * nz;
            if (fd > .001f) { const float bent = std::sin(x * (1 + fd * fd * 9) * 1.3f); x += (bent - x) * std::min(1.0f, fd * 4); }   // wavefolder: bends peaks back on themselves
            float y = v.filter.run(x, v.g, k, push) * makeup;
            v.body += (y - v.body) * bodyCoef;                       // Drive also swells the low end, then squeezes it
            y = soft((y + v.body * thick) * (1 + thick)) / (1 + thick * .55f) * v.env;
            busL[i] += y * v.gl; busR[i] += y * v.gr;
        }
        if (v.stage == 3 && v.env < .0001f) { v.on = false; v.env = 0; }
    }
    static float tap(const std::vector<float>& b, size_t pos, float back) {
        const float n = float(b.size()); float p = float(pos) - back; if (p < 0) p += n;
        const size_t i = std::min(size_t(p), b.size() - 1); const float f = p - float(i); return b[i] * (1 - f) + b[i + 1 == b.size() ? 0 : i + 1] * f;
    }
    void effects(float& l, float& r) {
        const float c = cur[chorus], e = cur[echo], w = cur[reverb];
        cho[choPos] = (l + r) * .5f; choLfo += .47f / sr; if (choLfo >= 1) choLfo -= 1;
        const float a = std::sin(twoPi * choLfo), b = std::sin(twoPi * choLfo * 1.0f + 1.9f);
        const float wetL = tap(cho, choPos, sr * (.0125f + .0032f * a)), wetR = tap(cho, choPos, sr * (.0165f + .0032f * b));
        l = l * (1 - .25f * c) + wetL * .75f * c; r = r * (1 - .25f * c) + wetR * .75f * c; if (++choPos == cho.size()) choPos = 0;
        ecTime += (cur[echoTime] - ecTime) * (6 / sr);   // turning the knob bends the echoes like tape
        const float back = ecTime * sr, dl = tap(ecL, ecPos, back), dr = tap(ecR, ecPos, back), fb = .25f + .45f * e, tone = .32f * 48000 / sr;
        lpL += (dl - lpL) * std::min(1.0f, tone); lpR += (dr - lpR) * std::min(1.0f, tone);
        ecL[ecPos] = std::tanh((l + r) * .5f + lpR * fb); ecR[ecPos] = std::tanh(lpL * (e > .001f ? .95f : 0)); if (++ecPos == ecL.size()) ecPos = 0;
        l += lpL * e * .75f; r += lpR * e * .75f;
        float in[2] = { l, r };
        for (size_t i = 0; i < 4; ++i) { auto& q = diff[i]; float& s = q[diffPos[i]]; float& x = in[i & 1]; const float o = s - .6f * x; s = x + .6f * o; x = o; if (++diffPos[i] == q.size()) diffPos[i] = 0; }
        verbLfo += .31f / sr; if (verbLfo >= 1) verbLfo -= 1;
        float x[8], sum = 0;
        for (size_t i = 0; i < 8; ++i) { const float read = i < 2 ? tap(line[i], linePos[i], float(line[i].size()) - 14 + 9 * std::sin(twoPi * verbLfo + float(i) * 2)) : line[i][linePos[i]]; damp[i] += (read - damp[i]) * std::min(1.0f, .42f * 48000 / sr); x[i] = damp[i]; sum += x[i]; }
        const float hold = .76f + .185f * w;
        for (size_t i = 0; i < 8; ++i) { line[i][linePos[i]] = (x[i] - sum * .25f) * hold + in[i & 1] * .3f; if (++linePos[i] == line[i].size()) linePos[i] = 0; }
        l = l * (1 - .3f * w) + (x[0] - x[2] + x[4] + x[6]) * w * .7f; r = r * (1 - .3f * w) + (x[1] + x[3] - x[5] + x[7]) * w * .7f;
    }
    float dc(int c, float x) { const float y = x - dcX[c] + (1 - 60 / sr) * dcY[c]; dcX[c] = x; dcY[c] = y; return y; }
    static constexpr int taps = 47;
    static const float* fir() {
        static const std::array<float, taps> h = [] { std::array<float, taps> t {}; float s = 0; for (int i = 0; i < taps; ++i) { const float n = float(i - taps / 2), wn = .42f - .5f * std::cos(twoPi * float(i) / (taps - 1)) + .08f * std::cos(2 * twoPi * float(i) / (taps - 1)); t[size_t(i)] = (n == 0 ? .46f : std::sin(twoPi * .23f * n) / (twoPi * .5f * n)) * wn; s += t[size_t(i)]; } for (float& x : t) x /= s; return t; }();
        return h.data();
    }
    float sr = 48000, osr = 96000, wheel = 0, pressure = 0, bend = 0, lastPitch = -1; bool sustainPedal = false; uint64_t clock = 0;
    std::array<Key, 16> keys {}; size_t keyCount = 0; bool bouncing = false, rolling = false, gate = false; int step = 0, hopNote = -1; long long slot = -1; double songBeat = 0; float tempo = 120, crushPos = 1, crushL = 0, crushR = 0, stepAim = 0, stepNow = 0; long long stepSlot = -1;
    Values target = initial(), cur = initial(); std::array<Voice, numVoices> voices; Random rng;
    float busL[chunk * 2] {}, busR[chunk * 2] {}, outL[chunk] {}, outR[chunk] {}, hL[taps * 2] {}, hR[taps * 2] {}; int hPos = 0, fill = chunk;
    std::vector<float> cho, ecL, ecR; size_t choPos = 0, ecPos = 0; float choLfo = 0, verbLfo = 0, ecTime = .35f, lpL = 0, lpR = 0, dcX[2] {}, dcY[2] {};
    std::array<std::vector<float>, 8> line; std::array<size_t, 8> linePos {}; std::array<float, 8> damp {}; std::array<std::vector<float>, 4> diff; std::array<size_t, 4> diffPos {};
};
}
