// Seasick's sound engine. Plain C++, no JUCE, so it can be tested on its own.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace seasick {
constexpr double pi = 3.14159265358979323846;

struct Settings {  // knobs are 0..1 unless noted
    float drift = 0.45f, warmth = 0.45f, shape = 0.35f, space = 0.35f;
    float attack = 0.01f, release = 0.5f;  // seconds
    float sub = 0.3f, volumeDb = -6.0f;
};

struct Random {
    uint32_t s = 0x1234567;
    float bipolar() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(s) / 2147483648.0f - 1.0f; }
};

// Saw/pulse edge smoothing that keeps high notes from sounding harsh
inline float polyBlep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

struct Osc {
    float phase = 0, tri = 0;
    float next(float dt, float shape) {
        phase += dt; if (phase >= 1.0f) phase -= 1.0f;
        float half = phase + 0.5f; if (half >= 1.0f) half -= 1.0f;
        const float square = (phase < 0.5f ? 1.0f : -1.0f) + polyBlep(phase, dt) - polyBlep(half, dt);
        const float saw = 2.0f * phase - 1.0f - polyBlep(phase, dt);
        tri = tri * (1.0f - dt * 0.5f) + 4.0f * dt * square;   // integrated square = triangle
        return tri * (1.0f - shape) + saw * 0.8f * shape;
    }
};

struct Voice {
    int note = -1; bool held = false, sustained = false, active = false; uint64_t age = 0;
    float velocity = 0, env = 0, filterEnv = 0; bool attacking = false;
    std::array<Osc, 3> osc; float subPhase = 0;
    std::array<float, 3> offset {}, wander {}, target {}, pan {}; int wanderCount = 0; float lfo = 0, lfoRate = 0;
    float s1[2] {}, s2[2] {};
};

class Engine {
public:
    static constexpr int numVoices = 10;

    void prepare(double rate) {
        sr = float(rate);
        for (auto& v : voices) v = Voice {};
        bend = 0; pedal = false;
        chorus.assign(size_t(sr * 0.06f) + 8, 0.0f); chorusPos = 0; chorusLfo = 0;
        const float lens[8] = { .0297f, .0371f, .0411f, .0437f, .0533f, .0617f, .0671f, .0743f };
        for (int i = 0; i < 8; ++i) { lines[size_t(i)].assign(size_t(sr * lens[i]) + 1, 0.0f); linePos[size_t(i)] = 0; damp[size_t(i)] = 0; }
        smooth = current; dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0;
    }
    void set(const Settings& s) { current = s; }
    void pitchBend(float semitones) { bend = semitones; }

    void noteOn(int note, float velocity) {
        Voice* v = nullptr;
        for (auto& x : voices) if (x.active && x.note == note) { v = &x; break; }
        if (!v) for (auto& x : voices) if (!x.active) { v = &x; break; }
        if (!v) for (auto& x : voices) if (!x.held && (!v || x.env < v->env)) v = &x;
        if (!v) { v = &voices[0]; for (auto& x : voices) if (x.age < v->age) v = &x; }
        if (!v->active) reset(*v);
        v->note = note; v->velocity = 0.35f + 0.65f * velocity; v->held = true; v->sustained = false;
        v->active = true; v->attacking = true; v->filterEnv = 1.0f; v->age = ++clock;
        v->lfoRate = 0.25f + 0.35f * std::abs(rng.bipolar()); v->lfo = std::abs(rng.bipolar());
        for (size_t i = 0; i < 3; ++i) { v->offset[i] = rng.bipolar(); v->pan[i] = (float(i) - 1.0f) * 0.7f; }
        v->wanderCount = 0;
    }
    void noteOff(int note) {
        for (auto& v : voices) if (v.active && v.held && v.note == note) { v.held = false; v.sustained = pedal; }
    }
    void sustain(bool down) { pedal = down; if (!down) for (auto& v : voices) v.sustained = false; }
    void allOff() { pedal = false; for (auto& v : voices) v.held = v.sustained = false; }

    void render(float* L, float* R, int n) {
        const float glide = 1.0f - std::exp(-1.0f / (0.02f * sr));
        for (int i = 0; i < n; ++i) {
            auto ease = [glide](float& a, float b) { a += (b - a) * glide; };
            ease(smooth.drift, current.drift); ease(smooth.warmth, current.warmth); ease(smooth.shape, current.shape);
            ease(smooth.space, current.space); ease(smooth.sub, current.sub); ease(smooth.volumeDb, current.volumeDb);
            smooth.attack = current.attack; smooth.release = current.release;
            float l = 0, r = 0;
            for (auto& v : voices) if (v.active) voice(v, l, r);
            l = std::tanh(l * 0.42f) ; r = std::tanh(r * 0.42f);
            effects(l, r);
            const float gain = std::pow(10.0f, smooth.volumeDb * 0.05f) * 1.6f;
            L[i] = dc(0, l) * gain; R[i] = dc(1, r) * gain;
        }
    }
    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.active; return c; }

private:
    void reset(Voice& v) {
        v.env = 0; v.s1[0] = v.s1[1] = v.s2[0] = v.s2[1] = 0; v.subPhase = 0;
        for (auto& o : v.osc) { o.phase = 0.5f * std::abs(rng.bipolar()) + 0.25f; o.tri = o.phase < 0.5f ? 4 * o.phase - 1 : 3 - 4 * o.phase; }
        for (size_t i = 0; i < 3; ++i) v.wander[i] = v.target[i] = rng.bipolar();
    }
    void voice(Voice& v, float& outL, float& outR) {
        const bool down = v.held || v.sustained;
        if (v.attacking) { v.env += 1.0f / (std::max(0.002f, smooth.attack) * sr); if (v.env >= 1) { v.env = 1; v.attacking = false; } if (!down) v.attacking = false; }
        else if (down) v.env += (0.72f - v.env) * (1.0f / (0.9f * sr));
        else { v.env *= std::exp(-4.6f / (std::max(0.02f, smooth.release) * sr)); if (v.env < 0.0004f) { v.active = false; return; } }
        v.filterEnv *= 1.0f - 1.0f / (0.45f * sr);

        // every note gets its own slow, wandering pitch: that is the seasick part
        if (--v.wanderCount <= 0) { v.wanderCount = int(sr * (0.25f + 0.3f * std::abs(rng.bipolar()))); for (auto& t : v.target) t = rng.bipolar(); }
        v.lfo += v.lfoRate / sr; if (v.lfo >= 1) v.lfo -= 1;
        const float d = smooth.drift, wob = std::sin(float(2 * pi) * v.lfo);
        float l = 0, r = 0;
        for (size_t i = 0; i < 3; ++i) {
            v.wander[i] += (v.target[i] - v.wander[i]) * (5.0f / sr);
            const float cents = (float(i) - 1.0f) * (2.0f + 16.0f * d) + d * (9.0f * v.offset[i] + 22.0f * d * v.wander[i] + 26.0f * d * wob);
            const float dt = std::min(0.45f, 440.0f * std::exp2((float(v.note) - 69.0f + bend + cents * 0.01f) / 12.0f) / sr);
            const float s = v.osc[i].next(dt, smooth.shape);
            l += s * (0.5f - 0.5f * v.pan[i]); r += s * (0.5f + 0.5f * v.pan[i]);
        }
        v.subPhase += 220.0f * std::exp2((float(v.note) - 69.0f + bend) / 12.0f) / sr; if (v.subPhase >= 1) v.subPhase -= 1;
        const float sub = std::sin(float(2 * pi) * v.subPhase) * smooth.sub * 1.3f; l += sub; r += sub;

        const float open = 1.0f - smooth.warmth;   // more warmth = darker
        const float key = (float(v.note) - 60.0f) / 12.0f * 0.4f;
        const float hz = std::min(sr * 0.45f, 220.0f * std::exp2(open * 5.6f + key + v.filterEnv * v.velocity * (1.2f + 1.3f * open) + 0.25f * d * wob));
        const float g = std::tan(float(pi) * hz / sr), k = 1.25f, a = 1.0f / (1.0f + g * (g + k));
        const float amp = v.env * v.velocity; float ch[2] = { l, r };
        for (int c = 0; c < 2; ++c) {
            const float bp = a * (v.s1[c] + g * (ch[c] - v.s2[c])), lp = v.s2[c] + g * bp;
            v.s1[c] = 2 * bp - v.s1[c]; v.s2[c] = 2 * lp - v.s2[c]; ch[c] = lp;
        }
        outL += ch[0] * amp; outR += ch[1] * amp;
    }
    float tap(float samples) const {
        const float n = float(chorus.size()); float p = float(chorusPos) - samples; if (p < 0) p += n;
        size_t i = std::min(size_t(p), chorus.size() - 1); const float f = p - float(i);
        return chorus[i] * (1 - f) + chorus[(i + 1) % chorus.size()] * f;
    }
    void effects(float& l, float& r) {
        const float w = smooth.space, mono = 0.5f * (l + r);
        chorus[chorusPos] = mono;
        chorusLfo += 0.55f / sr; if (chorusLfo >= 1) chorusLfo -= 1;
        const float a = std::sin(float(2 * pi) * chorusLfo), b = std::sin(float(2 * pi) * (chorusLfo + 0.31f));
        l = l * (1 - 0.3f * w) + tap(sr * (0.014f + 0.004f * a)) * 0.6f * w;
        r = r * (1 - 0.3f * w) + tap(sr * (0.018f + 0.004f * b)) * 0.6f * w;
        chorusPos = (chorusPos + 1) % chorus.size();
        // 8-line feedback reverb
        std::array<float, 8> x {}; float sum = 0;
        for (size_t i = 0; i < 8; ++i) { damp[i] += (lines[i][linePos[i]] - damp[i]) * 0.38f; x[i] = damp[i]; sum += x[i]; }
        const float fb = 0.72f + 0.2f * w;
        for (size_t i = 0; i < 8; ++i) {
            lines[i][linePos[i]] = (x[i] - sum * 0.25f) * fb + (i & 1 ? r : l) * 0.35f;
            linePos[i] = (linePos[i] + 1) % lines[i].size();
        }
        l += (x[0] + x[2] - x[4] + x[6]) * w * 0.55f; r += (x[1] + x[3] - x[5] + x[7]) * w * 0.55f;
    }
    float dc(int c, float x) { const float y = x - dcX[c] + (1 - 40.0f / sr) * dcY[c]; dcX[c] = x; dcY[c] = y; return y; }

    float sr = 44100, bend = 0, chorusLfo = 0, dcX[2] {}, dcY[2] {}; bool pedal = false; uint64_t clock = 0;
    std::array<Voice, numVoices> voices; Random rng; Settings current, smooth;
    std::vector<float> chorus; size_t chorusPos = 0;
    std::array<std::vector<float>, 8> lines; std::array<size_t, 8> linePos {}; std::array<float, 8> damp {};
};
}  // namespace seasick
