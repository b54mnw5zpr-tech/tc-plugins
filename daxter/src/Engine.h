// Daxter's sound engine. Plain C++, no JUCE, so it can be tested on its own.
// Two oscillators (analog waves and digital wavetables) times up to seven players, a filter that can scream, comb or talk,
// an arpeggiator locked to the song, a distortion rack on the whole chord, and space behind it.
#pragma once
#include "Dsp.h"
#include "Params.h"
namespace dax {
enum Wave { Saw, Pulse, Tri, Sine, Glass, Voice_, Metal, Teeth }; enum Filter { Low24, Low12, Band, High, Comb, Talk };
// Four tables of sixteen single-cycle waves, each kept in nine versions so high notes never fold back as fizz
struct Tables {
    static constexpr int len = 1024, frames = 16, levels = 9; std::vector<float> d;
    const float* at(int t, int f, int l) const { return d.data() + size_t(((t * frames + f) * levels + l)) * (len + 1); }
    Tables() : d(size_t(4 * frames * levels * (len + 1))) {
        std::vector<float> sn(len); for (int i = 0; i < len; ++i) sn[size_t(i)] = std::sin(twoPi * float(i) / len);
        for (int t = 0; t < 4; ++t) for (int f = 0; f < frames; ++f) {
            const float x = float(f) / (frames - 1); float a[257] {}, ph[257] {};
            for (int h = 1; h <= 256; ++h) { const float H = float(h);
                if (t == 0) { const float c = 1 + 22 * x * x, w = 1 + 3.2f * x, g = (H - c) / w; a[h] = std::exp(-g * g * .5f) + (h == 1 ? .8f : 0) + (h % 2 ? .22f * x / std::pow(H, .8f) : 0); }                 // a bright peak climbing through hollow glass
                if (t == 1) { const float F[5][3] = { { 300, 800, 2300 }, { 500, 1700, 2500 }, { 780, 1200, 2600 }, { 420, 2100, 2900 }, { 330, 1000, 3300 } }; const float q = x * 3.999f; const int i = int(q); const float m = q - float(i), hz_ = H * 150; float s = 0; for (int k = 0; k < 3; ++k) { const float fr = F[i][k] * (1 - m) + F[i + 1][k] * m, g = (hz_ - fr) / (95 + 45 * float(k)); s += std::exp(-g * g * .5f) * (k == 0 ? 1 : .6f); } a[h] = (s + .05f) / std::pow(H, .35f) + (h == 1 ? .25f : 0); }   // a mouth moving
                if (t == 2) { const int k = h % 7, z = (h * h + 3 * h) % 11; const bool on = k == 1 || z < 1 + int(5 * x); a[h] = on ? (1 + .6f * float(z % 3)) / std::pow(H, 1.15f - .65f * x) : 0; ph[h] = float((h * 7919) % 1024); }                                   // struck sheet metal
                if (t == 3) { const float r = 1 + 7 * x, u = 3.14159265f * (H - r * std::round(H / r)) / std::max(1.0f, r * .22f); a[h] = (std::abs(u) < 1e-4f ? 1 : std::abs(std::sin(u) / u)) / std::pow(H, .72f); ph[h] = h % 2 ? 0 : 512 * x; }                          // rows of teeth, like sync without the sweep
            }
            float e = 0; for (int h = 1; h <= 256; ++h) e += a[h] * a[h]; const float norm = .78f / std::sqrt(e);
            for (int l = 0; l < levels; ++l) { float* o = d.data() + size_t(((t * frames + f) * levels + l)) * (len + 1); for (int h = 1; h <= 256 >> l; ++h) if (a[h] > 1e-4f) { const float g = a[h] * norm; const int p0 = int(ph[h]); for (int i = 0; i < len; ++i) o[i] += sn[size_t((i * h + p0) & (len - 1))] * g; } o[len] = o[0]; }
        }
    }
    static const Tables& get() { static const Tables t; return t; }
};
struct Step { unsigned char on; bool accent; signed char oct; };
inline Step patternStep(int p, int i) {
    static constexpr const char* rows[8] = { "XxxxXxxxXxxxXxxx", "X.xxX.xxX.xxX.xx", "X..X..X.X..X..X.", ".xX..xX..xX..xXx", "X.xX.x.XxX.xX.x.", "XuxUXuxUXuxuXUxU", "XXx.XXx.XXx.XxXx", "XxX.xXu.XxXx.XuX" };
    const char c = rows[p & 7][i & 15]; return { (unsigned char) (c != '.'), c == 'X' || c == 'U', (signed char) (c == 'u' || c == 'U' ? 1 : 0) };
}
struct Env { float v = 0; int stage = 3; void run(float a, float d, float s, float r, float dt) { if (stage == 0) { v += (1.25f - v) * (1 - std::exp(-dt * 1.61f / a)); if (v >= 1) { v = 1; stage = 1; } } else if (stage == 1) v += (s - v) * (1 - std::exp(-dt * 3 / d)); else v -= v * (1 - std::exp(-dt * 4 / r)); } };
struct Voice {
    int note = -1; bool on = false, held = false, dying = false, fresh = true; uint64_t age = 0; float vel = 0, pitch = 60, step = 0, pe = 0, near = 1000, g = 0, quick = 0;
    Env amp, filt; float p1[7] {}, p2[7] {}, jit[7] {}, drift[7] {}, aim[7] {}, gl[7] {}, gr[7] {}, subP = 0; Ladder lad[2]; Svf svf[2], talk[2][3]; std::vector<float> comb[2]; int cp = 0; float cd = 100, cl[2] {};
};
class Engine {
public:
    static constexpr int voicesMax = 14, most = 9, chunk = 16;
    void prepare(double rate) {
        Tables::get(); sr = float(rate); over = sr < 80000 ? 2 : 1; osr = sr * float(over); cur = held = target; trim = trimTo; gate = 1; swapping = false; fill = chunk;
        for (auto& v : voices) { v = Voice {}; for (auto& c : v.comb) c.assign(size_t(osr / 28), 0.0f); } keyCount = 0; pedalDown = false; bend = wheel = press = 0; lastNote = -1; arping = on(arp); arpNote[0] = -1; arpNotes = 0; clearSpace(); songBeat = 0; lfoP = 0; lfoNow = 0;
        for (int i = 0; i < 2; ++i) { down[i] = Half {}; low[i].tune(140, .6f, osr); cabLow[i].tune(4300, .9f, osr); cabHigh[i].tune(95, .8f, osr); cabMid[i].tune(2300, 1.1f, osr); under[i].tune(120, .6f, sr); tone[i] = 0; } heat = 0;
    }
    void set(const Values& v, float level = 1) { target = v; trimTo = level; }
    void wake() { cur = held = target; trim = trimTo; gate = 1; swapping = false; fill = chunk; }                                                                    // after a sleep: straight to the current sound, not a glide from the one before
    void pitchBend(float x) { bend = x; } void modWheel(float x) { wheel = x; } void pressure(float x) { press = x; }                      // bend is -1 to 1
    void clockFrom(double bpm, double beat, bool playing) { tempo = float(std::clamp(bpm, 20.0, 400.0)); rolling = playing; if (playing && !(beat < songBeat && songBeat - beat < .01)) songBeat = beat; }   // the engine runs a hair ahead: never step back over a beat it has already played
    int active() const { int n = 0; for (auto& v : voices) n += v.on; return n; } bool silent() const { return active() == 0 && !(arping && keyCount > 0); } bool busy() const { return keyCount > 0; }
    void noteOn(int note, float vel) {
        arpSwitch(); for (int i = 0; i < keyCount; ++i) if (keys[i].note == note) { drop(i); break; } if (keyCount == 32) drop(0);
        if (arping && pedalDown) { bool any = false; for (int i = 0; i < keyCount; ++i) any |= keys[i].down; if (!any) keyCount = 0; }                 // under HOLD a new chord replaces the old one
        const bool first = keyCount == 0; keys[keyCount++] = { note, vel, true };
        if (!arping) return start(note, vel); if (first) { arpStep = 0; if (!rolling) songBeat = 0; slot = -1; }
    }
    void noteOff(int note) {
        for (int i = 0; i < keyCount; ++i) if (keys[i].note == note && keys[i].down) { if (pedalDown) keys[i].down = false; else { drop(i); if (!arping) stop(note); } break; }
        if (arping && keyCount == 0) endArp();
    }
    void pedal(bool d) { if (d == pedalDown) return; pedalDown = d; if (d) return; for (int i = keyCount; i-- > 0;) if (!keys[i].down) { const int n = keys[i].note; drop(i); if (!arping) stop(n); } if (arping && keyCount == 0) endArp(); }
    void allOff() { pedalDown = false; keyCount = 0; endArp(); for (auto& v : voices) if (v.on) letGo(v); }
    void hush() { pedalDown = false; keyCount = 0; arpNotes = 0; for (auto& v : voices) if (v.on) letGo(v, .006f); hushing = true; }                      // everything, echoes included, in a hundredth of a second
    void render(float* L, float* R, int n) {
        for (int i = 0; i < n; ++i) {
            if (fill >= chunk) { block(); fill = 0; } float l, r;
            if (over == 2) { l = down[0].run(mixL[fill], mixL[fill + 1]); r = down[1].run(mixR[fill], mixR[fill + 1]); fill += 2; } else { l = mixL[fill]; r = mixR[fill]; ++fill; }
            effects(l, r); L[i] = l; R[i] = r;
        }
    }
    float glow = 0, lfoNow = 0; int arpLight = 0;                                                                                                       // for the panel lights
private:
    struct Key { int note; float vel; bool down; };
    void drop(int i) { for (; i + 1 < keyCount; ++i) keys[i] = keys[i + 1]; --keyCount; }
    bool on(P p) const { return target[size_t(p)] > .5f; } int pick(P p) const { return int(held[size_t(p)] + .5f); } float at(P p) const { return cur[size_t(p)]; }
    void letGo(Voice& v, float quick = 0) { v.amp.stage = v.filt.stage = 3; v.held = false; if (quick > 0) { v.dying = true; v.quick = quick; } }
    void start(int note, float vel) {
        const int m = int(target[mode] + .5f); Voice* v = nullptr;
        if (m > 0) {   // one note at a time. Mono strikes every note; Slide keeps ringing when notes are joined
            Voice* h = nullptr; for (auto& x : voices) if (x.on && !x.dying) { if (x.held && !h) h = &x; else letGo(x, .012f); }
            if (h) { h->note = note; h->vel = vel; lastNote = float(note); if (m == 1) { h->amp.stage = h->filt.stage = 0; h->filt.v = 0; h->pe = 1; } return; }
        }
        for (auto& x : voices) if (x.on && x.note == note && !x.dying) letGo(x, .012f);
        for (;;) { int n = 0; Voice* old = nullptr; for (auto& x : voices) if (x.on && !x.dying) { ++n; if (!old || (!x.held && old->held) || (x.held == old->held && x.age < old->age)) old = &x; } if (n < most) break; letGo(*old, .012f); }
        for (auto& x : voices) if (!x.on && (!v || x.age < v->age)) v = &x; if (!v) for (auto& x : voices) if (x.dying && (!v || x.age < v->age)) v = &x; if (!v) v = &voices[0];
        auto a = std::move(v->comb[0]), b = std::move(v->comb[1]); std::fill(a.begin(), a.end(), 0.0f); std::fill(b.begin(), b.end(), 0.0f); *v = Voice {}; v->comb[0] = std::move(a); v->comb[1] = std::move(b);
        v->note = note; v->vel = vel; v->pitch = target[glide] > .002f && lastNote >= 0 ? lastNote : float(note); v->on = v->held = true; v->age = ++clock; v->amp.stage = v->filt.stage = 0; v->pe = 1; lastNote = float(note);
        for (int i = 0; i < 7; ++i) { v->p1[i] = i ? rnd.unit() : 0; v->p2[i] = i ? rnd.unit() : .37f; v->jit[i] = rnd.next(); v->drift[i] = rnd.next(); v->aim[i] = rnd.next(); }
    }
    void stop(int note) {
        if (arping || (keyCount > 0 && target[mode] < .5f)) { for (auto& v : voices) if (v.on && v.held && v.note == note) letGo(v); return; }
        if (keyCount == 0) { for (auto& v : voices) if (v.on && v.held) letGo(v); return; }       // no keys, no notes
        const int last = keys[keyCount - 1].note; Voice* keep = nullptr; for (int pass = 0; pass < 3 && !keep; ++pass) for (auto& v : voices) if (v.on && v.held && !v.dying && (pass == 2 || v.note == (pass ? note : last))) { keep = &v; break; }
        for (auto& v : voices) if (v.on && v.held && &v != keep) letGo(v);                         // one at a time: back to the last key still down, even if a chord was held when the mode changed
        if (keep) { keep->note = last; lastNote = float(last); }
    }
    // ---- arpeggiator
    void endArp() { for (int i = 0; i < arpNotes; ++i) stopArp(arpNote[i]); arpNotes = 0; }
    void stopArp(int n) { for (auto& v : voices) if (v.on && v.held && v.note == n) letGo(v); }
    double slotLength() const { return double(beatLengths[std::clamp(int(target[arate] + .5f), 0, 6)]); }
    void arpSwitch() { if (on(arp) != arping) { arping = on(arp); for (auto& v : voices) if (v.on) letGo(v); arpNotes = 0; slot = -1; arpStep = 0; if (!rolling) songBeat = 0; if (!arping) keyCount = 0; } }
    void arpTick(float dt) {
        arpSwitch(); songBeat += double(dt) * double(tempo) / 60; if (!arping || keyCount == 0) return;
        const double len = slotLength(), pos = songBeat / len + 1e-6, whole_ = std::floor(pos), part = pos - whole_, late = (std::llround(whole_) & 1) ? double(target[aswing]) * .33 : 0; const long long now = (long long) whole_;
        if (now != slot && part >= late) { slot = now; const auto st = patternStep(int(target[apat] + .5f), int(((now % 16) + 16) % 16)); arpLight = int(((now % 16) + 16) % 16); if (st.on) { hop(st); gateEnd = songBeat + len * double(std::clamp(target[agate], .05f, 1.0f)) * (target[agate] > .98f ? 1.02 : .97); } else if (target[agate] < .98f) endArp(); }
        else if (arpNotes > 0 && songBeat >= gateEnd && target[agate] < .98f) endArp();
    }
    void hop(Step st) {
        int n[32 * 4]; float vel[32 * 4]; int c = 0; const int oct = std::clamp(int(target[aoct] + .5f), 1, 4), how = int(target[amode] + .5f); Key s[32]; for (int i = 0; i < keyCount; ++i) s[i] = keys[i];
        if (how != 4) std::sort(s, s + keyCount, [](const Key& a, const Key& b) { return a.note < b.note; });
        const float loud = st.accent ? 1.0f : .72f; const int lift = st.oct * 12; int old[8], olds = arpNotes; for (int i = 0; i < olds; ++i) old[i] = arpNote[i]; const bool slide = target[mode] > 1.5f && how != 5;
        if (!slide) endArp(); arpNotes = 0;
        if (how == 5) { const int up = (arpStep++ % oct) * 12 + lift; for (int i = 0; i < keyCount && arpNotes < 6; ++i) if (s[i].note + up < 121) { arpNote[arpNotes++] = s[i].note + up; } for (int i = 0; i < arpNotes; ++i) start(arpNote[i], s[i].vel * loud); return; }
        for (int o = 0; o < oct; ++o) for (int i = 0; i < keyCount; ++i) if (s[i].note + o * 12 < 121) { n[c] = s[i].note + o * 12; vel[c++] = s[i].vel; } if (c == 0) { arpNotes = olds; endArp(); return; }
        int k = arpStep++; if (how == 1) k = c - 1 - k % c; else if (how == 2 && c > 1) { k %= 2 * c - 2; if (k >= c) k = 2 * c - 2 - k; } else if (how == 3) k = std::min(c - 1, int(rnd.unit() * float(c))); else k %= c;
        const int note = std::min(120, n[k] + lift); if (slide && gateEnd + .02 < songBeat) for (int i = 0; i < olds; ++i) if (old[i] != note) stopArp(old[i]);
        start(note, std::min(1.0f, vel[k] * loud)); arpNote[0] = note; arpNotes = 1;
    }
    // ---- one slice of sound, sixteen samples at double speed
    void block() {
        const float dt = float(chunk) / osr, k = 1 - std::exp(-dt * 90);
        bool flip = false; for (int i = 0; i < count; ++i) if (isSwitch(i) && i != players && std::abs(held[size_t(i)] - target[size_t(i)]) > .01f && (i == w1 || i == w2 || i == ftype || i == dtype || i == sync)) flip = true;
        if (flip && active() > 0) { gate = std::max(0.0f, gate - dt * 220); swapping = true; if (gate <= 0) flip = false; } else flip = false;             // a switch flips behind a blink of silence, so it never clicks
        if (!flip) { for (int i = 0; i < count; ++i) if (isSwitch(i)) held[size_t(i)] = target[size_t(i)]; if (gate < 1) gate = std::min(1.0f, gate + dt * 220); }
        for (int i = 0; i < count; ++i) if (isSwitch(i)) cur[size_t(i)] = held[size_t(i)]; else { auto& c = cur[size_t(i)]; const float t = target[size_t(i)]; if (i == cutoff) c *= std::pow(t / c, k); else c += (t - c) * k; if (std::abs(c - t) < 1e-5f * std::max(1.0f, std::abs(t))) c = t; }
        trim += (trimTo - trim) * k; arpTick(dt);
        if (at(lsync) > .5f) { static constexpr float div[8] = { 4, 2, 1, .5f, 1 / 3.f, .25f, 1 / 6.f, .125f }; const float x = std::log(at(lrate) / .05f) / std::log(480.0f); const double q = songBeat / double(div[std::clamp(int(x * 7.99f), 0, 7)]); lfoP = float(q - std::floor(q)); }
        else { lfoP += at(lrate) * dt; lfoP -= std::floor(lfoP); }
        if (lfoP < lfoWas) lfoHold = rnd.next(); lfoWas = lfoP; const float raw = pick(lwave) == 0 ? sine(lfoP) : pick(lwave) == 1 ? 1 - 2 * lfoP : pick(lwave) == 2 ? (lfoP < .5f ? 1.0f : -1.0f) : lfoHold; lfoNow += (raw - lfoNow) * (1 - std::exp(-dt * 500));
        vibP += 5.6f * dt; vibP -= std::floor(vibP);
        std::fill(std::begin(mixL), std::end(mixL), 0.0f); std::fill(std::begin(mixR), std::end(mixR), 0.0f);
        for (auto& v : voices) if (v.on) voice(v, dt);
        destroy(dt);
    }
    static float shape(int w, float p, float d, float s) {
        switch (w) {
            case Saw: { float y = saw(p, d); if (s > .001f) { float q = p + .22f + .28f * s; if (q >= 1) q -= 1; y = (y + s * saw(q, d)) * (1 - .22f * s); } return y; }
            case Pulse: return pulse(p, d, .5f - .46f * s);
            case Tri: { const float x = tri(p) * (1 + 3.4f * s); return s < .001f ? x : sine(x * .25f) * (1 + .1f * s); }
            default: { float q = p + s * .22f * sine(p + .25f * s); q -= std::floor(q); return sine(q); }
        }
    }
    struct Read { const float *a0, *a1, *b0, *b1; float m, lm; };
    static Read reader(int w, float s, float d) { const auto& t = Tables::get(); const float f = std::clamp(s, 0.0f, 1.0f) * (Tables::frames - 1.001f), l = std::clamp(std::log2(std::max(1e-6f, d * 256 * 2.1f)), 0.0f, 7.999f); const int i = int(f), j = int(l), k = std::min(8, j + 1); const int q = w - Glass; return { t.at(q, i, j), t.at(q, i + 1, j), t.at(q, i, k), t.at(q, i + 1, k), f - float(i), l - float(j) }; }
    static float read(const Read& r, float p) { const float x = p * Tables::len; const int i = std::min(int(x), Tables::len - 1); const float f = x - float(i); auto g = [&](const float* t) { return t[i] + (t[i + 1] - t[i]) * f; }; const float a = g(r.a0) + (g(r.a1) - g(r.a0)) * r.m, b = g(r.b0) + (g(r.b1) - g(r.b0)) * r.m; return a + (b - a) * r.lm; }
    void voice(Voice& v, float dt) {
        const float R = at(rage), feel = at(touch), vv = v.vel - .75f;
        v.amp.run(std::max(.0008f, at(aa)), at(ad), at(as_), v.dying ? v.quick : std::max(.008f, at(ar)), dt); v.filt.run(at(fa), at(fd), at(fs), at(fr), dt); v.pe *= std::exp(-dt * 3 / at(ptime)); if (v.pe < 1e-4f) v.pe = 0;
        if (v.amp.stage == 3 && v.amp.v < .0003f) { v.on = false; return; }
        const float gl = at(glide); v.pitch += (float(v.note) - v.pitch) * (gl > .002f ? 1 - std::exp(-dt * 3.6f / gl) : 1); if (std::abs(v.pitch - float(v.note)) < .002f) v.pitch = float(v.note);
        const float lp = at(lpitch), lam = lfoNow, sweep = at(penv) * v.pe, vib = lp * lp * 12 * lam + wheel * .45f * sine(vibP); const bool sy = pick(sync) > 0;
        const float base = v.pitch + bend * at(bendr) + vib + (sy ? 0 : sweep), oct = at(fkey) * (v.pitch - 60) / 12 + at(fenv) * std::abs(at(fenv)) * 8 * v.filt.v * (1 + vv * feel) + vv * feel * 2 + at(lcut) * at(lcut) * 4 * lam + press * 2 + R * 1.3f + wheel * .25f;
        if (v.fresh) v.near = at(cutoff); v.near = at(cutoff); const float cut = std::clamp(v.near * std::exp2(oct), 28.0f, std::min(20000.0f, osr * .42f)), res = std::clamp(at(reso) + R * .08f, 0.0f, 1.0f);
        const int n = std::clamp(pick(players), 1, 7), a = pick(w1), b = pick(w2); const bool two = n > 1 && at(spread) > .001f; const int ch = two ? 2 : 1; const float det = at(detune) * (1 + R * .8f), sm = at(lshape) * lam * .5f, sh1 = std::clamp(at(s1) + sm, 0.0f, 1.0f), sh2 = std::clamp(at(s2) + sm, 0.0f, 1.0f);
        float xs[2][chunk] {}; const float l1 = at(v1) * at(v1), l2 = at(v2) * at(v2), fmA = at(fm) * at(fm) * 1.4f, rg = at(ring), even = 1 / std::sqrt(float(n)); const bool need2 = l2 > 1e-5f || fmA > 1e-5f || rg > 1e-4f || sy;
        for (int i = 0; i < n; ++i) {
            if (rnd.unit() < dt * 1.4f) v.aim[i] = rnd.next(); v.drift[i] += (v.aim[i] - v.drift[i]) * dt * 1.6f;
            const float where = n == 1 ? 0 : 2 * float(i) / float(n - 1) - 1, off = where * det * (1 + .12f * v.jit[i]) * .5f + v.drift[i] * 1.8f, f1 = hz(base + at(t1) + off * .01f) / osr, ratio2 = at(t2) + at(f2) * .01f + (sy ? sweep + sh2 * 24 : 0);
            const float d1 = std::min(f1, .45f), d2 = std::min(hz(base + ratio2 + off * .0114f) / osr, .45f), pan = two ? (i & 1 ? -1.0f : 1.0f) * std::abs(where) * at(spread) : 0, gL = std::sqrt(.5f * (1 - pan)) * 1.414f * even, gR = std::sqrt(.5f * (1 + pan)) * 1.414f * even;
            if (v.fresh) { v.gl[i] = gL; v.gr[i] = gR; } const Read r1 = a >= Glass ? reader(a, sh1, d1) : Read {}, r2 = b >= Glass ? reader(b, sy ? .3f : sh2, d2) : Read {}; const float ps2 = sy ? 0 : sh2;
            float p1 = v.p1[i], p2 = v.p2[i], g0 = v.gl[i], g1_ = v.gr[i]; const float gi = (gL - g0) / chunk, gj = (gR - g1_) / chunk;
            for (int s = 0; s < chunk; ++s) {
                p1 += d1; bool turn = false; if (p1 >= 1) { p1 -= 1; turn = true; } float o2 = 0, smooth = 0;
                if (need2) { p2 += d2; if (p2 >= 1) p2 -= 1; if (sy && turn) { const float t = p1 / d1; float q = t * d2; q -= std::floor(q); const float was = b >= Glass ? read(r2, p2) : shape(b, p2, .0001f, ps2), will = b >= Glass ? read(r2, q) : shape(b, q, .0001f, ps2); smooth = (was - will) * .5f * (1 - t) * (1 - t); p2 = q; } o2 = (b >= Glass ? read(r2, p2) : shape(b, p2, d2, ps2)) + smooth; }
                float o1; if (fmA > 1e-5f) { float q = p1 + fmA * o2; q -= std::floor(q); o1 = a >= Glass ? read(r1, q) : a <= Pulse ? shape(a, q, std::min(.3f, d1 * (1 + fmA * 6)), sh1) : shape(a, q, d1, sh1); } else o1 = a >= Glass ? read(r1, p1) : shape(a, p1, d1, sh1);
                const float y = (o1 * l1 + o2 * l2) * (1 - rg) + o1 * o2 * rg * 1.3f; g0 += gi; g1_ += gj; xs[0][s] += y * g0; if (two) xs[1][s] += y * g1_;
            }
            v.p1[i] = p1; v.p2[i] = p2; v.gl[i] = gL; v.gr[i] = gR;
        }
        const float sb = at(sub), nz = at(noise) * at(noise), sd = std::min(.4f, hz(base - 12) / osr);
        if (sb > .0005f || nz > .00001f) for (int s = 0; s < chunk; ++s) { v.subP += sd; if (v.subP >= 1) v.subP -= 1; const float e = soft(sine(v.subP) * 2.2f) * sb * .95f + rnd.next() * nz; xs[0][s] += e; if (two) xs[1][s] += e; }
        // filter
        const float push = 1 + at(bite) * 1.5f + (at(bite) + R * .35f) * (at(bite) + R * .35f) * 8, back = 1.25f / std::pow(push, .62f); const int ft = pick(ftype); const float g1 = std::tan(3.14159265f * cut / osr); if (v.fresh) v.g = g1; const float gs = (g1 - v.g) / chunk;
        if (ft >= Low12 && ft <= High) for (int c = 0; c < ch; ++c) v.svf[c].tune(cut, .6f + res * res * 11, osr);
        if (ft == Talk) { static constexpr float F[5][3] = { { 310, 780, 2300 }, { 480, 1080, 2450 }, { 760, 1220, 2650 }, { 520, 1850, 2600 }, { 290, 2250, 3000 } }; const float q = std::clamp(std::log2(cut / 120) / 6.4f, 0.0f, .9999f) * 4; const int i = int(q); const float m = q - float(i), up = std::exp2(at(fkey) * (v.pitch - 60) / 48); for (int c = 0; c < ch; ++c) for (int j = 0; j < 3; ++j) v.talk[c][j].tune((F[i][j] * (1 - m) + F[i + 1][j] * m) * up * (c ? 1.01f : 1), 3 + res * 12, osr); }
        float D = 100; if (ft == Comb) { D = std::clamp(osr / cut, 3.0f, float(v.comb[0].size() - 4)); if (v.fresh) v.cd = D; }
        const float loud = std::pow(std::max(.02f, v.vel), .25f + feel * .9f) * (1 - at(lamp) * (.5f - .5f * lam)), aim = v.amp.v * loud, inc = (aim - v.step) / chunk; float e = v.step;
        for (int c = 0; c < ch; ++c) {
            e = v.step; float g = v.g, cd = v.cd; const float cdi = (D - cd) / chunk; int cp = v.cp; float* out = c ? mixR : mixL; float* x = xs[c];
            for (int s = 0; s < chunk; ++s) {
                float y = x[s] * .55f; g += gs; e += inc;
                if (ft == Low24) y = v.lad[c].run(y * push, g, res * 4.15f) * back * 1.55f;
                else if (ft <= High) { v.svf[c].run(soft(y * push)); y = (ft == Low12 ? v.svf[c].low : ft == Band ? v.svf[c].band * (v.svf[c].k * .7f + .3f) * 1.3f : v.svf[c].high) * back * 1.55f; if (res > .4f) y = soft(y); }
                else if (ft == Comb) { cd += cdi; auto& w = v.comb[c]; const int N = int(w.size()); float q = float(cp) - cd; if (q < 0) q += float(N); const int i = std::min(int(q), N - 1), j = i + 1 == N ? 0 : i + 1; const float t = w[size_t(i)] + (w[size_t(j)] - w[size_t(i)]) * (q - float(i)); v.cl[c] += (t - v.cl[c]) * .55f; const float in = soft(y * push) * back; w[size_t(cp)] = soft(in + v.cl[c] * (.2f + res * .785f)); if (++cp >= N) cp = 0; y = (in * .7f + t) * 1.05f; }
                else { const float in = soft(y * push) * back; y = (v.talk[c][0].runBand(in) * 2.4f + v.talk[c][1].runBand(in) * 1.9f + v.talk[c][2].runBand(in) * 1.4f) * 1.5f + in * .1f; }
                y *= e; out[s] += y; if (!two) mixR[s] += y;
            }
            if (c == ch - 1) { v.cp = cp; v.cd = D; }
        }
        v.g = g1; v.step = aim; v.fresh = false;
    }
    // ---- the distortion rack: the whole chord goes in together, which is where the growl comes from
    void destroy(float dt) {
        const float R = at(rage), d = std::min(1.0f, at(dist) + R * .55f * (1 - at(dist) * .5f)), on_ = std::min(1.0f, d * 12); const int t = pick(dtype); const float tn = at(dtone), lpk = 1 - std::exp(-twoPi * 650 * std::exp2(tn * 4.9f) / osr), cb = at(cab), pre = t == 0 ? 1 + d * 5 + d * d * 26 : t == 1 ? 1 + d * 22 + d * d * 160 : t == 2 ? 1 + d * 4 + d * d * 9 : 1 + d * 14 + d * d * 60;
        const float airK = 1 - std::exp(-twoPi * 1700 / osr), calm = 1 / (1 + R * 1.25f * (1 - at(dist) * .85f));
        float pk = 0;
        for (int s = 0; s < chunk; ++s) for (int c = 0; c < 2; ++c) {
            float& io = c ? mixR[s] : mixL[s]; float y = io * gate; pk = std::max(pk, std::abs(y));
            if (d > .0005f) {
                low[c].run(y); const float lo = low[c].low; float q = (y - lo * (t == 0 ? 0 : .45f)) * pre, w;
                if (t == 0) { const float bias = .22f * d; w = (soft(q + bias) - soft(bias)) * (.72f + .1f * d); }
                else if (t == 1) { q = q / std::pow(1 + std::pow(std::abs(q), 3.0f), .3333f); w = q * .62f; }
                else if (t == 2) { w = sine(std::clamp(q, -40.0f, 40.0f) * .19f) * .66f; }
                else { const float r = std::abs(q); w = (soft(r * 1.4f) - .5f * std::min(1.0f, r)) * .85f + soft(q * .8f) * .4f; }
                tone[c] += (w - tone[c]) * lpk; w = tone[c] + lo * (t == 0 ? .1f : .55f) * std::min(1.0f, .5f + d); io = y + (w - y) * on_;
            } else { low[c].run(y); tone[c] = y; io = y; }
            if (R > .001f) { air[c] += (io - air[c]) * airK; io = (io + (io - air[c]) * R * 1.1f) * calm; }                          // RAGE: teeth, not volume
            if (cb > .001f) { const float x = io; float z = cabHigh[c].runHigh(cabLow[c].runLow(soft(x * (1 + cb * 1.4f)))); z += cabMid[c].runBand(z) * .8f; io = x + (z * 1.15f - x) * cb; } 
        }
        heat = std::max(pk, heat * std::exp(-dt * 6)); glow = heat;
    }
    void clearSpace() { for (auto& p : ph) for (auto& x : p) x = 0; phS[0] = phS[1] = 0; cho.size(.05f, sr); ecL.size(3.1f, sr); ecR.size(3.1f, sr); plate.prepare(sr); grain.size(.2f, sr); ecl = ecr = ehl = ehr = 0; bl = 0; ecT = 0; crN = 1; crL = crR = 0; for (auto& x : dc) x = 0; for (auto& x : dcv) x = 0; }
    void effects(float& l, float& r) {
        const float cr = at(crush); if (cr > .002f) { crN += 1 / (1 + cr * cr * 38 * sr / 48000); if (crN >= 1) { crN -= std::floor(crN); const float q = std::exp2(11 - 7.6f * cr); crL = std::round(l * q) / q; crR = std::round(r * q) / q; } const float m = std::min(1.0f, cr * 10); l += (crL - l) * m; r += (crR - r) * m; }
        const float pz = at(phaser); if (pz > .001f || phOn > .001f) { phOn += (pz - phOn) * .001f; if ((++phC & 15) == 0) { phP += .21f * 16 / sr; phP -= std::floor(phP); for (int c = 0; c < 2; ++c) { const float f = 420 * std::exp2(1.7f * sine(phP + float(c) * .18f)), g = std::tan(3.14159265f * f / sr); phK[c] = (g - 1) / (g + 1); } }
            for (int c = 0; c < 2; ++c) { float& io = c ? r : l; float y = io + phS[c] * .62f * phOn; for (int i = 0; i < 6; ++i) { float& z = ph[c][i]; const float k = phK[c] * (1 - .06f * float(i)), o = k * y + z; z = y - k * o; y = o; } phS[c] = soft(y); io += (y - io) * .5f * phOn; } }
        const float ch = at(chorus); choP += .55f / sr; if (choP >= 1) choP -= 1; const float mid = (l + r) * .5f; cho.write(mid);
        if (ch > .001f) { const float w = sine(choP), z = sine(choP + .25f), a = cho.read((.0065f + .0022f * w) * sr), b = cho.read((.0078f - .0023f * z) * sr), t = cho.read((.0171f + .0012f * z) * sr); l = l * (1 - .28f * ch) + (a * .78f + t * .26f) * ch; r = r * (1 - .28f * ch) + (b * .78f - t * .26f) * ch; }
        { const float m = (l + r) * .5f, sd = (l - r) * .5f * at(width); l = m + sd; r = m - sd; }
        l *= trim; r *= trim; under[0].run(l); under[1].run(r); l = soft((l + under[0].low * .22f) * 1.5f) * .74f; r = soft((r + under[1].low * .22f) * 1.5f) * .74f;    // a console leaning in before the room
        const float W = at(wet) * tail; if (hushing) { tail -= 100 / sr; if (tail <= 0) { tail = 1; hushing = false; for (auto& v : voices) if (v.dying) v.on = false; clearSpace(); } }
        const float want = std::min(3.0f, echoBeats[std::clamp(int(cur[etime] + .5f), 0, 6)] * 60 / tempo) * sr; ecT = ecT < 1 ? want : ecT + (want - ecT) * (9 / sr);   // turning Time bends the repeats like tape
        const float e = at(echo), fb = at(efeed) * .93f * tail; { const float a = ecL.read(ecT), b = ecR.read(ecT); ecl += (a - ecl) * .38f; ecr += (b - ecr) * .38f; ehl += (ecl - ehl) * .02f; ehr += (ecr - ehr) * .02f; const float send = (l + r) * .5f; ecL.write(soft(send + (ecr - ehr) * fb)); ecR.write(soft((ecl - ehl) * (.35f + fb * .65f))); const float g = e * W * .85f; l += (ecl - ehl) * g; r += (ecr - ehr) * g; }
        const float rv = at(reverb) * W + std::max(0.0f, at(wet) - 1) * .22f * tail, bm = at(bloom); float a, c, in = (l + r) * .5f;
        if (bm > .001f) { grain.write(bl); grP += 1 / (.09f * sr); if (grP >= 1) grP -= 1; const float q = grP + .5f - (grP >= .5f ? 1 : 0), g1 = grain.read((1 - grP) * .09f * sr + 2), g2 = grain.read((1 - q) * .09f * sr + 2); const float w = .5f - .5f * std::cos(twoPi * grP); in = in * (1 - .25f * bm) + (g1 * w + g2 * (1 - w)) * bm * .52f; }   // Bloom: the room sings back an octave up
        plate.run(in, at(size_), .38f + .25f * at(dtone), 22, a, c); bl = soft((a + c) * .5f); l += a * rv; r += c * rv;
        const float pm = at(pump); if (pm > .001f) { const float x = float(songBeat - std::floor(songBeat)), g = 1 - pm * (x < .03f ? x / .03f : std::pow(1 - (x - .03f) / .97f, 2.2f)); l *= g; r *= g; }   // ducks on every beat, like a kick is pushing it down
        for (int i = 0; i < 2; ++i) { float& x = i ? r : l; const float y = x - dc[i] + (1 - 32 / sr) * dcv[i]; dc[i] = x; dcv[i] = y; x = y; }
        if (!std::isfinite(l + r)) { l = r = 0; for (auto& v : voices) { v.on = false; v.fresh = true; } clearSpace(); for (int i = 0; i < 2; ++i) { down[i] = Half {}; low[i].a = low[i].b = cabLow[i].a = cabLow[i].b = cabHigh[i].a = cabHigh[i].b = cabMid[i].a = cabMid[i].b = under[i].a = under[i].b = tone[i] = air[i] = 0; } fill = chunk; }
    }
    float sr = 48000, osr = 96000, trim = 1, trimTo = 1, gate = 1, bend = 0, wheel = 0, press = 0, lastNote = -1, lfoP = 0, lfoWas = 0, lfoHold = 0, vibP = 0, tempo = 120, heat = 0, tail = 1; int over = 2, fill = chunk, keyCount = 0, arpStep = 0, arpNote[8] {}, arpNotes = 0; bool pedalDown = false, arping = false, rolling = false, swapping = false, hushing = false; long long slot = -1; double songBeat = 0, gateEnd = 0; uint64_t clock = 0;
    Key keys[32] {}; Values target = initial(), cur = initial(), held = initial(); std::array<Voice, voicesMax> voices; Random rnd; float mixL[chunk] {}, mixR[chunk] {}, tone[2] {}, air[2] {}; Half down[2]; Svf low[2], cabLow[2], cabHigh[2], cabMid[2], under[2];
    float ph[2][6] {}, phS[2] {}, phK[2] {}, phP = 0, phOn = 0, choP = 0, ecl = 0, ecr = 0, ehl = 0, ehr = 0, ecT = 0, bl = 0, grP = 0, crN = 1, crL = 0, crR = 0, dc[2] {}, dcv[2] {}; int phC = 0; Delay cho, ecL, ecR, grain; Plate plate;
};
}
