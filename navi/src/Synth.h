// The synth side. Each key plays up to three layers, and each layer is built like the real thing:
// drifting circuits, FM operators, struck metal and wire, or a plucked string
#pragma once
#include "Instrument.h"
namespace moon {

struct ModeTable { int n; float ratio[24], level[24], fade[24]; };
inline ModeTable modesFor(int type) {
    ModeTable t {}; auto put = [&](std::initializer_list<std::array<float, 3>> l) { for (auto& m : l) { const auto i = size_t(t.n++); t.ratio[i] = m[0]; t.level[i] = m[1]; t.fade[i] = m[2]; } };
    if (type == Tine) put({ { 1, 1, 1 }, { 2, .02f, .5f }, { 7.11f, .1f, .07f }, { 20.2f, .035f, .025f } });
    if (type == Reed) put({ { 1, 1, 1 }, { 2, .16f, .7f }, { 3.01f, .1f, .45f }, { 6.3f, .06f, .08f } });
    if (type == Bar) put({ { 1, 1, 1 }, { 3.99f, .22f, .22f }, { 9.9f, .08f, .06f }, { 17.7f, .03f, .02f } });
    if (type == Bell) put({ { 1, 1, 1 }, { 2.756f, .5f, .45f }, { 5.404f, .28f, .2f }, { 8.93f, .14f, .1f }, { 13.3f, .06f, .05f } });
    if (type == Tube) put({ { .5f, .22f, 1.2f }, { 1, 1, 1 }, { 1.506f, .75f, .8f }, { 2.0f, .55f, .7f }, { 2.62f, .4f, .5f }, { 3.33f, .28f, .35f }, { 4.09f, .16f, .25f }, { 5.4f, .09f, .15f } });
    if (type == Glass) put({ { 1, 1, 1 }, { 2.32f, .35f, .4f }, { 4.25f, .3f, .25f }, { 6.63f, .15f, .12f }, { 9.38f, .08f, .07f } });
    return t;
}
// Resonances that make a wave read as wood, brass or a mouth: frequency, sharpness, amount
struct Shape { float hp; float peak[5][3]; };
inline Shape shapeOf(int body) {
    switch (body) {
        case Fiddle:  return { 180, { { 290, 3, 1.1f }, { 480, 3, 1.0f }, { 1050, 2, .5f }, { 2600, 1.2f, 1.1f }, { 4300, 2, .3f } } };
        case Cello:   return { 60,  { { 105, 3, .8f }, { 220, 3, 1.0f }, { 420, 2.5f, .7f }, { 1500, 1.4f, .5f }, { 2700, 2, .4f } } };
        case Trumpet: return { 160, { { 950, 1.1f, .9f }, { 1500, 1.4f, 1.1f }, { 2500, 1.5f, .8f }, { 4200, 2, .35f }, { 0, 1, 0 } } };
        case Bone:    return { 70,  { { 480, 1.2f, .9f }, { 850, 1.5f, .8f }, { 1500, 1.5f, .6f }, { 2700, 2, .3f }, { 0, 1, 0 } } };
        case Horn:    return { 70,  { { 340, 1.4f, 1.2f }, { 700, 1.6f, .4f }, { 1200, 2, .2f }, { 0, 1, 0 }, { 0, 1, 0 } } };
        case Sax:     return { 110, { { 560, 1.6f, 1.1f }, { 1150, 2, 1.0f }, { 2300, 2, .7f }, { 3400, 2.5f, .5f }, { 0, 1, 0 } } };
        case BigSax:  return { 55,  { { 260, 1.6f, 1.0f }, { 620, 2, 1.0f }, { 1250, 2, .8f }, { 2400, 2, .4f }, { 0, 1, 0 } } };
        case Wood:    return { 60,  { { 300, 1.5f, .5f }, { 900, 1.5f, .3f }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } } };
        case Ooh:     return { 90,  { { 330, 4, 4.5f }, { 780, 5, 2.0f }, { 2500, 4, 1.5f }, { 3400, 4, 1.0f }, { 0, 1, 0 } } };
        case Aah:     return { 90,  { { 720, 4, 4.0f }, { 1180, 5, 3.0f }, { 2700, 4, 3.0f }, { 3700, 4, 2.4f }, { 0, 1, 0 } } };
        case Ehh:     return { 90,  { { 480, 4, 4.0f }, { 1850, 6, 3.0f }, { 2650, 6, 2.0f }, { 3500, 6, 1.0f }, { 0, 1, 0 } } };
        case Pickup:  return { 75,  { { 220, 1, .25f }, { 3100, 1.6f, 1.1f }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } } };
        case Speaker: return { 85,  { { 130, 1.4f, .7f }, { 2500, 1.2f, 1.0f }, { 3900, 2, .6f }, { 0, 1, 0 }, { 0, 1, 0 } } };
        case Board:   return { 35,  { { 95, 2, .4f }, { 210, 2, .4f }, { 430, 1.5f, .2f }, { 2400, 1, .25f }, { 0, 1, 0 } } };
        default:      return { 20,  { { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } } };
    }
}
struct Adsr {   // charges and drains like a capacitor
    float v = 0; int stage = 3;
    void run(float a, float d, float s, float r, float dt) {
        if (stage == 0) { v += (1.25f - v) * (1 - std::exp(-dt * 1.61f / a)); if (v >= 1) { v = 1; stage = 1; } }
        else if (stage == 1) v += (s - v) * (1 - std::exp(-dt * 3 / d)); else v -= v * (1 - std::exp(-dt * 4 / r));
    }
};
struct Part {   // one layer of one note
    static constexpr int wires = 40;
    bool on = false, fresh = true; float wait = 0, note = 60, vel = 1, level = 0, step = 0, now = 0, left = 1, right = 1; Adsr amp, filt;
    float p1[7] {}, p2[7] {}, d1[7] {}, d2[7] {}, off[7] {}, drift[7] {}, aim[7] {}, vibP[7] {}, gl[7] {}, gr[7] {}, subP = 0, pwmP = 0, bendNow = 0, near = 1000, tick = 0, g = 0, k = 0, w = .5f, windNow = 0;
    Ladder lad[2]; Svf svf[2], wind; float hpz[2] {};
    float ph[4] {}, el[4] {}, fb = 0;                                                             // FM
    float c[wires] {}, s[wires] {}, x[wires] {}, y[wires] {}, m[wires] {}; int n = 0; float ramp = 0, damp = 1, knock = 0;   // struck
    float wr[wires] {}, rr[wires] {}, bent = 0, jit[7] {}, tl[7] {}, tr[7] {}, seatWide = -1, seatSpread = -1; int seats = 0, busyTo = 0; bool wasTwo = false;
    std::vector<float> wire; int wp = 0; float dl = 100, loop = 1, lp = 0, lpk = 0, ap = 0, apk = 0, apx = 0, hit = 0, hitK = 0, dcx = 0, dcy = 0, exLow = 0; int left_ = 0, period = 0;  // string
};
struct Voice { int note = -1; bool on = false, held = false, dying = false; uint64_t age = 0; float vel = 0, pitch = 60, quiet = 0; Part part[3]; };

class Synth {
public:
    static constexpr int voicesMax = 20, most = 14, chunk = 16;   // 14 notes at once, and room for older ones to bow out without a click
    Synth() { sound.layers.reserve(3); next.layers.reserve(3); aim.layers.reserve(3); }
    void prepare(double rate) {
        sr = float(rate); over = sr < 80000 ? 2 : 1; osr = sr * float(over); if (sound.layers.empty()) sound.layers.push_back(L());
        for (auto& v : voices) { v = Voice {}; for (auto& p : v.part) p.wire.assign(size_t(osr / 8), 0.0f); } ex.reserve(size_t(osr / 8) + 8); keyCount = 0; wetNow = wet; easing = false;
        for (auto& b : bus) b = Bus {}; for (int i = 0; i < 3; ++i) build(i); fill = chunk; down[0] = down[1] = Half {}; fade = 1; pending = false;
        for (auto& w : warm) w.tune(190, .6f, sr);
        cho.size(.04f, sr); ecL.size(1.3f, sr); ecR.size(1.3f, sr); plate.prepare(sr); choP = panP = 0; ecl = ecr = 0; dc[0] = dc[1] = dcv[0] = dcv[1] = 0;
    }
    void choose(const Instrument& i) { if (active() == 0) { chooseNow(i); return; } next = i; pending = true; }                               // fades out for a few thousandths of a second, then swaps
    void chooseNow(const Instrument& i) { sound = i; pending = false; easing = false; fade = 1; for (auto& v : voices) v.on = false; for (int j = 0; j < 3; ++j) build(j); }
    const Instrument& current() const { return pending ? next : sound; }
    void turn(const Instrument& i) {   // the same sound with the panel moved: switches flip at once, everything else glides there so nothing crackles
        if (pending) { next = i; return; } if (i.layers.size() != sound.layers.size()) return;
        float was[3][std::size(eased)], whole[std::size(easedAll)]; for (size_t j = 0; j < i.layers.size(); ++j) for (size_t k = 0; k < std::size(eased); ++k) was[j][k] = sound.layers[j].*eased[k]; for (size_t k = 0; k < std::size(easedAll); ++k) whole[k] = sound.*easedAll[k];
        aim = i; sound = i; for (size_t j = 0; j < i.layers.size(); ++j) for (size_t k = 0; k < std::size(eased); ++k) sound.layers[j].*eased[k] = was[j][k]; for (size_t k = 0; k < std::size(easedAll); ++k) sound.*easedAll[k] = whole[k]; easing = true;
    }
    void pitchBend(float st) { bend = st; } void wheel(float x) { mod = x; } void pedal(bool d) { sustain = d; if (!d) for (auto& v : voices) if (v.on && !v.held) release(v); }
    void hush() { sustain = false; for (auto& v : voices) if (v.on && !v.dying) release(v, .012f); keyCount = 0; hushing = true; }   // stops it all, echoes included, in a hundredth of a second. A note played right after still sounds
    void silence() { prepareAgain(); keyCount = 0; }                                                   // everything, echoes included
    void allOff() { sustain = false; for (auto& v : voices) if (v.on) { v.held = false; release(v); } keyCount = 0; }
    int active() const { int n = 0; for (auto& v : voices) n += v.on; return n; }
    void noteOn(int note, float vel) {
        if (pending) chooseNow(next);                                                             // never swallow a note played right after switching sounds
        for (int i = 0; i < keyCount; ++i) if (keys[i] == note) { for (; i + 1 < keyCount; ++i) keys[i] = keys[i + 1]; --keyCount; }
        if (keyCount == 32) { for (int i = 0; i < 31; ++i) keys[i] = keys[i + 1]; --keyCount; } keys[keyCount++] = note;
        if (active() == 0) ease(1);
        if (sound.mono) {   // one note at a time. A sound that sustains slides on without starting over; one that dies away is struck again
            bool sings = false; for (auto& l : sound.layers) sings |= (l.kind == Circuit || l.kind == Fm) && l.s >= .08f; Voice* h = nullptr; for (auto& x : voices) if (x.on && x.held && !h && sings) h = &x; else if (x.on && !x.dying) release(x, .012f);
            if (h) { h->note = note; h->vel = vel; lastNote = float(note); return; }
        }
        Voice* v = nullptr;
        for (auto& x : voices) if (x.on && x.note == note && !x.dying) { release(x, .012f); }
        for (;;) { int n = 0; Voice* old = nullptr; for (auto& x : voices) if (x.on && !x.dying) { ++n; if (!old || (!x.held && old->held) || (x.held == old->held && x.age < old->age)) old = &x; } if (n < most) break; release(*old, .012f); }
        for (auto& x : voices) if (!x.on && (!v || x.age < v->age)) v = &x;
        if (!v) for (auto& x : voices) if (x.dying && (!v || x.age < v->age)) v = &x;
        if (!v) for (auto& x : voices) if (!v || x.age < v->age) v = &x;
        v->pitch = sound.glide > 0 && lastNote >= 0 ? lastNote : float(note);
        v->note = note; v->on = v->held = true; v->dying = false; v->vel = vel; v->age = ++clock; v->quiet = 0; lastNote = float(note);
        for (size_t i = 0; i < 3; ++i) { v->part[i].on = false; if (i < sound.layers.size()) begin(v->part[i], sound.layers[i], float(note) + sound.layers[i].semi, vel); }
    }
    void noteOff(int note) {
        for (int i = 0; i < keyCount; ++i) if (keys[i] == note) { for (; i + 1 < keyCount; ++i) keys[i] = keys[i + 1]; --keyCount; break; }
        const auto let = [this](Voice& v) { v.held = false; if (!sustain) release(v); };
        if (!sound.mono || keyCount == 0) { for (auto& v : voices) if (v.on && v.held && (v.note == note || (sound.mono && keyCount == 0))) let(v); return; }
        const int last = keys[keyCount - 1]; Voice* keep = nullptr; for (int pass = 0; pass < 3 && !keep; ++pass) for (auto& v : voices) if (v.on && v.held && !v.dying && (pass == 2 || v.note == (pass ? note : last))) { keep = &v; break; }
        for (auto& v : voices) if (v.on && v.held && &v != keep) let(v);                          // one at a time: back to the last key still down, even if a chord was held when MONO came on
        if (keep) { keep->note = last; lastNote = float(last); }
    }
    void render(float* outL, float* outR, int n) {
        for (int i = 0; i < n; ++i) {
            if (fill >= chunk) { block(); fill = 0; }
            float l, r;
            if (over == 2) { l = down[0].run(mixL[fill], mixL[fill + 1]); r = down[1].run(mixR[fill], mixR[fill + 1]); fill += 2; } else { l = mixL[fill]; r = mixR[fill]; ++fill; }
            effects(l, r); outL[i] = l; outR[i] = r;
        }
    }
    bool silent() const { return active() == 0; }
    float wet = 1;   // all the echo and reverb at once: 0 is bone dry, 1 is how the sound was made, 2 is swimming
private:
    struct Bus { Svf peak[2][5], cab[2][2], wah[2], hp[2]; Shape shape {}; float env = 0, L[16] {}, R[16] {}; };
    void build(int i) {
        const auto idx = size_t(i); auto& b = bus[idx]; b = Bus {}; if (idx >= sound.layers.size()) return; const auto& l = sound.layers[idx]; b.shape = shapeOf(l.body);
        for (int c = 0; c < 2; ++c) { for (int j = 0; j < 5; ++j) if (b.shape.peak[j][0] > 0) b.peak[c][j].tune(b.shape.peak[j][0] * (c ? 1.012f : .99f), b.shape.peak[j][1], osr); b.hp[c].tune(std::max(b.shape.hp, l.hp), .7f, osr); b.cab[c][0].tune(5200, .75f, osr); b.cab[c][1].tune(95, .8f, osr); }
    }
    void release(Voice& v, float quick = 0) { for (auto& p : v.part) { p.amp.stage = p.filt.stage = 3; if (quick > 0) { p.level = quick; } } v.held = false; if (quick > 0) v.dying = true; }
    static void seat(Part& p, const Layer& l) {   // where each player stands: how far out of tune, how far to the side
        const int n = std::clamp(l.players, 1, 7); p.seats = n; p.seatWide = l.wide; p.seatSpread = l.spread; p.busyTo = std::max(p.busyTo, n);
        for (int i = 0; i < 7; ++i) { const auto j = size_t(i); if (i >= n) { p.tl[j] = p.tr[j] = 0; continue; } const float where = n == 1 ? 0 : 2 * float(i) / float(n - 1) - 1, pan = (i & 1 ? -1.0f : 1.0f) * std::abs(where) * l.wide, lev = 1 / std::sqrt(float(n)); p.off[j] = where + p.jit[j] * (1.2f / std::max(l.spread, 2.0f) + .15f); p.tl[j] = std::sqrt(1 - pan) * lev; p.tr[j] = std::sqrt(1 + pan) * lev; }
    }
    void begin(Part& p, const Layer& l, float note, float vel) {
        auto wire = std::move(p.wire); p = Part {}; p.wire = std::move(wire); p.on = true; p.note = note; p.vel = vel; p.wait = l.late + rnd.unit() * .0008f; p.amp.stage = p.filt.stage = 0; p.bendNow = l.scoop; p.pwmP = rnd.unit();
        p.left = std::sqrt(1 - l.pan); p.right = std::sqrt(1 + l.pan);
        for (int i = 0; i < 7; ++i) { const auto j = size_t(i); p.p1[j] = rnd.unit(); p.p2[j] = rnd.unit(); p.jit[j] = rnd.next(); p.vibP[j] = rnd.unit() * (l.players > 1 || i > 0 ? 1.0f : 0.0f); p.aim[j] = rnd.next(); p.drift[j] = rnd.next(); }
        seat(p, l); for (int i = 0; i < 7; ++i) { p.gl[i] = p.tl[i]; p.gr[i] = p.tr[i]; } p.busyTo = p.seats;
        const float f = hz(note), loud = .35f + .65f * vel;
        if (l.kind == Struck) strike(p, l, f, vel, loud);
        if (l.kind == Plucked) pluck(p, l, f, vel, loud);
        if (l.kind == Fm) for (int i = 0; i < 4; ++i) p.el[i] = 1;
    }
    static float pickup(float d) { return std::pow(1 + d * d, -.43f); }   // how strongly the pickup feels the tine at this distance
    void strike(Part& p, const Layer& l, float f, float vel, float loud) {
        const float bright = l.bright * std::exp2((vel - .7f) * 2.4f * l.feel * 2) ; p.n = 0; auto add = [&](float fr, float lev, float t60, float phase = 0) {
            if (fr > osr * .23f || fr > 15000 || p.n >= Part::wires) return; const auto i = size_t(p.n++); const float r = std::pow(10.0f, -3 / (std::max(t60, .01f) * osr)), w = twoPi * fr / osr;
            p.wr[i] = w; p.rr[i] = r; p.c[i] = std::cos(w) * r; p.s[i] = std::sin(w) * r; p.x[i] = std::cos(phase); p.y[i] = std::sin(phase); p.m[i] = lev; };
        if (l.modes == Stage) {   // how far the tine swings, measured from the real thing: wide and wild down low, tiny up top, and hard playing swings it eight times as far as soft
            const float x = 2.2f * std::exp2((59 - p.note) / 8.6f), far = x / (1 + x / 9) * std::pow(10.0f, (vel - 1) * (.25f + l.feel * 1.1f)) * std::max(.02f, l.bark), t60 = 26 * l.ring / (1 + std::pow(f / 520, 1.6f));
            add(f, far, t60); add(f * 1.48f, far * .16f * l.tremble, .16f, .6f); add(f * 7.1f, far * (.012f + .05f * vel) * l.tremble, .1f + 90 / f * .25f, 1.1f); add(f * 20.3f, far * .008f * l.tremble, .05f);
            p.k = l.spot; p.g = osr / (twoPi * f) * .5f * std::exp2(p.note > 57 ? (p.note - 57) / 13 : (p.note - 57) / 24); p.near = pickup(-p.k); p.knock = l.knock * loud * loud; p.ramp = 0; p.lpk = fall(.005f, osr); p.wind.tune(std::min(f * 4 + 400, 3800.0f), 1.1f, osr); p.svf[0].tune(std::clamp(l.bright * std::exp2((vel - .7f) * 1.2f * l.feel), 200.0f, osr * .4f), .72f, osr); return;
        }
        const float base = l.ring * std::pow(261.6f / f, l.modes == PianoWire ? .62f : .42f);
        if (l.modes == PianoWire) {   // up to 20 overtones, two strings each, stretched the way stiff wire is
            const float stiff = .00022f * std::pow(f / 261.6f, 1.15f) + .00006f; const int most = 20;
            for (int k = 1; k <= most; ++k) {
                const float kk = float(k), fr = f * kk * std::sqrt(1 + stiff * kk * kk), lev = std::abs(std::sin(3.14159265f * kk * l.spot)) * std::exp(-fr / bright) / std::pow(kk, .55f), t = base / (1 + .11f * kk + fr / 5200);
                add(fr * (1 + .00028f), lev, t * .55f); add(fr * (1 - .00031f), lev * .62f, t * 1.5f, .5f);
            }
        } else { const auto t = modesFor(l.modes); for (int k = 0; k < t.n; ++k) { const float fr = f * t.ratio[k]; add(fr, t.level[k] * (k == 0 ? 1 : std::exp(-(fr - f) / (bright * 2.2f)) * (.5f + vel)), base * t.fade[k], 0); } }
        float sum = 0; for (int i = 0; i < p.n; ++i) sum += p.m[i] * p.m[i]; const float norm = loud * (l.modes == PianoWire ? .62f / std::sqrt(sum + 1e-6f) : .7f); for (int i = 0; i < p.n; ++i) p.m[i] *= norm;
        p.knock = l.knock * loud; p.ramp = 0; p.lpk = fall(.006f, osr); p.wind.tune(std::min(f * 6 + 500, 5000.0f), 1.2f, osr);
    }
    void pluck(Part& p, const Layer& l, float f, float vel, float loud) {
        f = std::max(f, osr / float(p.wire.size() - 8));                                             // the longest string there is room for
        std::fill(p.wire.begin(), p.wire.end(), 0.0f); p.wp = 0; p.lp = p.ap = p.apx = 0;
        const float cut = std::clamp(l.bright * std::exp2((vel - .7f) * 2 * l.feel * 2), 300.0f, 16000.0f), keep = std::clamp(l.bright * 2.6f, 1200.0f, 18000.0f) * (1 - .75f * l.mute);
        p.lpk = std::exp(-twoPi * keep / osr); const float T = l.ring * std::pow(196 / f, .45f) * (l.mute > 0 ? std::pow(.04f, l.mute) : 1);
        // what the string's own filter takes away and delays at the pitch being played
        const float w = twoPi * f / osr, re = 1 - p.lpk * std::cos(w), im = p.lpk * std::sin(w), mag = (1 - p.lpk) / std::sqrt(re * re + im * im), ph = std::atan2(im, re);
        p.dl = osr / f - ph / w; p.loop = std::min(.99999f, std::pow(10.0f, -3 / (f * T)) / mag); p.period = std::max(8, int(osr / f)); p.left_ = p.period * 2; p.hitK = 1 - std::exp(-twoPi * cut / osr); p.exLow = 0; p.hit = loud;
        const int D = p.period, spot = std::max(2, int(l.spot * float(D))); float a = 0, b = 0, sum = 0;
        ex.assign(size_t(D), 0.0f);
        for (int i = 0; i < D; ++i) { const float pulse_ = (i < spot ? 1 - l.spot : -l.spot), v = pulse_ * .8f + rnd.next() * (.1f + .5f * l.snap); a += (v - a) * p.hitK; b += (a - b) * p.hitK; ex[size_t(i)] = b; sum += b * b; }
        const float norm = .5f * loud / std::sqrt(sum / float(D) + 1e-6f); const int N = int(p.wire.size()); for (int i = 0; i < D; ++i) p.wire[size_t((N - D + i) % N)] = ex[size_t(i)] * norm;
        p.knock = l.snap * loud; p.wind.tune(2600, 1.5f, osr); p.windNow = fall(.007f, osr);
    }
    void block() {
        const float dt = float(chunk) / osr;
        if (easing) ease(1 - std::exp(-dt * 130));
        if (pending) { fade -= dt * 160; if (fade <= 0) { chooseNow(next); } } 
        for (auto& b : bus) { std::fill(std::begin(b.L), std::end(b.L), 0.0f); std::fill(std::begin(b.R), std::end(b.R), 0.0f); }
        const float slew = sound.glide > 0 ? 1 - std::exp(-dt * 3.2f / sound.glide) : 1;
        for (auto& v : voices) if (v.on) {
            v.pitch += (float(v.note) - v.pitch) * slew; bool any = false;
            for (size_t i = 0; i < sound.layers.size(); ++i) if (v.part[i].on) { any = true; auto& p = v.part[i]; const auto& l = sound.layers[i]; if (p.wait > 0) { p.wait -= dt; continue; } p.now = v.pitch + l.semi; p.tick += dt; run(p, l, bus[i], dt); }
            if (!any) v.on = false;
        }
        float l[chunk] {}, r[chunk] {};
        for (size_t i = 0; i < sound.layers.size(); ++i) finish(bus[i], sound.layers[i], l, r, dt);
        for (int i = 0; i < chunk; ++i) { mixL[i] = l[i] * fade; mixR[i] = r[i] * fade; }
    }
    void run(Part& p, const Layer& l, Bus& b, float dt) {
        const bool blown = l.kind == Circuit || l.kind == Fm;
        p.amp.run(std::max(blown ? .0008f : .0003f, l.a), l.d, blown ? l.s : 1, p.level > 0 ? p.level : std::max(.008f, l.r), dt);
        if (p.amp.stage == 3 && p.amp.v < .0004f) { p.on = false; return; }
        const float vibIn = std::clamp((p.tick - l.vibLate) * 3, 0.0f, 1.0f), depth = l.vib * vibIn + mod * 45;
        p.bendNow *= std::exp(-dt * 3 / l.scoopTime); if (std::abs(p.bendNow) < .001f) p.bendNow = 0;
        const float base = p.now + bend + p.bendNow;
        const float target = p.amp.v, inc = (target - p.step) / chunk; float e = p.step; p.step = target;
        if (l.kind == Circuit) circuit(p, l, b, base, depth, e, inc, dt);
        else if (l.kind == Fm) fm(p, l, b, base, depth, e, inc, dt);
        else { p.vibP[0] += 5.4f * dt; p.vibP[0] -= std::floor(p.vibP[0]); const float wheel_ = sine(p.vibP[0]) * mod * .45f; if (l.kind == Struck) struck(p, l, b, e, inc, p.now + bend + wheel_ - p.note); else string(p, l, b, base + wheel_, e, inc); }
        p.fresh = false;
    }
    float vibrato(Part& p, const Layer& l, int i, float depth, float dt) {
        const auto j = size_t(i); p.vibP[j] += l.vibRate * (1 + .05f * p.drift[j]) * dt; if (p.vibP[j] >= 1) p.vibP[j] -= 1;
        p.drift[j] += (p.aim[j] - p.drift[j]) * dt * 1.7f; if (rnd.unit() < dt * 1.5f) p.aim[j] = rnd.next();
        return (sine(p.vibP[j]) * depth + p.off[j] * l.spread + p.drift[j] * (1.6f + l.spread * .12f)) * .01f;
    }
    static float tone(int w, float p, float d, float pw) { return w == Saw ? saw(p, d) : w == Pulse ? pulse(p, d, pw) : w == Tri ? tri(p) : sine(p); }
    void circuit(Part& p, const Layer& l, Bus& b, float note, float depth, float e, float inc, float dt) {
        const float v = p.vel - .7f;
        if (p.fresh) p.near = l.cut; else p.near += (l.cut - p.near) * std::min(1.0f, dt * 180);
        p.filt.run(l.fa, l.fd, l.fs, l.fr, dt);
        const float oct = l.key * (note - 60) / 12 + l.env * p.filt.v * (.55f + .65f * p.vel) + v * l.feel * 2.2f + p.drift[0] * .03f + mod * .4f + l.vibCut * 2 * sine(p.vibP[0]), cut = std::clamp(p.near * std::exp2(oct), 30.0f, osr * .42f);
        const float g1 = std::tan(3.14159265f * cut / osr), k = std::clamp(l.res, 0.0f, 1.0f); 
        if (l.players != p.seats || l.wide != p.seatWide || l.spread != p.seatSpread) seat(p, l);
        { const float q = std::min(1.0f, dt * 130); float gone = 0; for (int i = 0; i < p.busyTo; ++i) { p.gl[i] += (p.tl[i] - p.gl[i]) * q; p.gr[i] += (p.tr[i] - p.gr[i]) * q; if (i >= p.seats) gone = std::max(gone, p.gl[i] + p.gr[i]); } if (gone < .001f) p.busyTo = p.seats; }
        const int n = p.busyTo; const bool two = l.wide > 0 && n > 1; const int ch = two ? 2 : 1; if (two && !p.wasTwo) { p.lad[1] = p.lad[0]; p.svf[1] = p.svf[0]; } p.wasTwo = two;
        p.pwmP += l.pwmRate * dt; if (p.pwmP > 1) p.pwmP -= 1; const float pw = std::clamp(l.pw + l.pwm * .5f * sine(p.pwmP), .04f, .96f);
        for (int i = 0; i < n; ++i) { const auto j = size_t(i); const float st = vibrato(p, l, i, depth, dt), f = hz(note + st) / osr; p.d1[j] = std::min(f, .45f); p.d2[j] = std::min(f * std::exp2((l.semi2 + l.cents2 * .01f + p.drift[(j + 1) % 7] * .015f) / 12), .45f); }
        if (p.fresh) { p.g = g1; p.w = pw; } const float gi = (g1 - p.g) / chunk, wi = (pw - p.w) / chunk, m2 = l.mix2, m1 = 1 - std::max(0.0f, m2 - .5f) * 2, mm = std::min(1.0f, m2 * 2), loud = std::pow(p.vel, .35f + l.feel * .9f);
        if (l.filter != Low24) for (int c = 0; c < ch; ++c) p.svf[c].tune(cut, .55f + k * k * 9, osr);
        if (l.breath > 0) p.wind.tune(l.breathHz * std::exp2((note - 60) / 24), 1.1f, osr);
        const float subD = p.d1[0] * .5f, gr = l.growl;
        for (int s = 0; s < chunk; ++s) {
            p.g += gi; p.w += wi; e += inc; float x[2] {};
            for (int i = 0; i < n; ++i) {
                const auto j = size_t(i); float o2 = 0; p.p2[j] += p.d2[j]; if (p.p2[j] >= 1) p.p2[j] -= 1;
                if (l.sync) { const float d1 = p.d1[j] * std::max(.05f, 1 + l.cross * .5f * tone(l.w2, p.p2[j], p.d2[j], p.w)); p.p1[j] += d1; float o;
                    if (p.p1[j] >= 1) { p.p1[j] -= 1; p.p2[j] = p.p1[j] / d1 * p.d2[j]; if (p.p2[j] >= 1) p.p2[j] -= std::floor(p.p2[j]); }
                    o2 = tone(l.w2, p.p2[j], p.d2[j], p.w); o = tone(l.w1, p.p1[j], p.d1[j], p.w); const float y = o * m1 + o2 * mm; x[0] += y * p.gl[j]; if (two) x[1] += y * p.gr[j]; continue; }
                if (mm > 0 || l.cross != 0) o2 = tone(l.w2, p.p2[j], p.d2[j], p.w);
                p.p1[j] += p.d1[j] * (1 + l.cross * o2); if (p.p1[j] >= 1) p.p1[j] -= 1; else if (p.p1[j] < 0) p.p1[j] += 1;
                const float y = tone(l.w1, p.p1[j], p.d1[j], p.w) * m1 + o2 * mm; x[0] += y * p.gl[j]; if (two) x[1] += y * p.gr[j];
            }
            float extra = 0; if (l.sub > 0) { p.subP += subD; if (p.subP >= 1) p.subP -= 1; extra += pulse(p.subP, subD, .5f) * l.sub * .7f; }
            const float nz = rnd.next(); if (l.noise > 0) extra += nz * l.noise; if (gr > 0) { p.fb += (nz - p.fb) * .02f; const float a = 1 + p.fb * 7 * gr; x[0] *= a; x[1] *= a; }
            const float wind_ = l.breath > 0 ? p.wind.runBand(nz) * l.breath * (.6f + .8f * p.filt.v) : 0;
            for (int c = 0; c < ch; ++c) {
                float y = (x[c] + extra) * .42f;
                if (l.filter == Low24) y = p.lad[c].run(y, p.g, k * 4.1f) * 1.9f; else { p.svf[c].run(soft(y) ); y = (l.filter == Low12 ? p.svf[c].low : l.filter == Band12 ? p.svf[c].band * p.svf[c].k * 1.4f : p.svf[c].high) * 2.1f; }
                x[c] = (y + wind_) * e * loud;
            }
            b.L[s] += x[0] * p.left; b.R[s] += (two ? x[1] : x[0]) * p.right;
        }
        p.g = g1; p.w = pw;
    }
    void fm(Part& p, const Layer& l, Bus& b, float note, float depth, float e, float inc, float dt) {
        const float f = hz(note + vibrato(p, l, 0, depth, dt)) / osr, bite = std::exp2((p.vel - .7f) * l.feel * 2.6f), keyed = std::exp2(-(note - 60) / 30), loud = std::pow(p.vel, .5f + l.feel * .6f); float lev[4], li[4], d[4];
        for (int i = 0; i < 4; ++i) { const auto& o = l.op[i]; const float was = p.el[i]; p.el[i] = o.keep + (p.el[i] - o.keep) * std::exp(-dt * 3 / (o.decay * keyed)); const float s = i == 0 || (l.wiring == 1 && i == 2) || (l.wiring == 3 && i < 3) ? o.level : o.level * bite * std::min(1.0f, keyed * 1.1f); lev[i] = was * s; li[i] = (p.el[i] - was) * s / chunk; d[i] = f * o.ratio; if (d[i] > .4f) lev[i] = li[i] = 0; }
        for (int s = 0; s < chunk; ++s) {
            e += inc; float o[4]; for (int i = 0; i < 4; ++i) { p.ph[i] += d[i]; p.ph[i] -= std::floor(p.ph[i]); lev[i] += li[i]; }
            o[3] = sine(p.ph[3] + p.fb * l.feedback) * lev[3]; p.fb = (p.fb + o[3]) * .5f; float y;
            if (l.wiring == 0) { o[2] = sine(p.ph[2] + o[3]) * lev[2]; o[1] = sine(p.ph[1] + o[2]) * lev[1]; y = sine(p.ph[0] + o[1]) * lev[0]; }
            else if (l.wiring == 1) { o[1] = sine(p.ph[1]) * lev[1]; y = sine(p.ph[0] + o[1]) * lev[0] + sine(p.ph[2] + o[3]) * lev[2]; }
            else if (l.wiring == 2) { o[1] = sine(p.ph[1]) * lev[1]; o[2] = sine(p.ph[2]) * lev[2]; y = sine(p.ph[0] + o[1] + o[2] + o[3]) * lev[0]; }
            else { y = sine(p.ph[0] + o[3]) * lev[0] + sine(p.ph[1]) * lev[1] + sine(p.ph[2]) * lev[2]; }
            y *= e * loud * .6f; b.L[s] += y * p.left; b.R[s] += y * p.right;
        }
    }
    void struck(Part& p, const Layer& l, Bus& b, float e, float inc, float st) {
        if (std::abs(st - p.bent) > .002f || (st == 0 && p.bent != 0)) { p.bent = st; const float up_ = std::exp2(st / 12); for (int i = 0; i < p.n; ++i) { const float w = std::min(p.wr[i] * up_, 1.45f); p.c[i] = std::cos(w) * p.rr[i]; p.s[i] = std::sin(w) * p.rr[i]; } }   // wheel and glide
        if (l.modes == Stage) {
            const int n = p.n; const float up = 1 / (osr * .0011f);
            for (int s = 0; s < chunk; ++s) {
                float x = 0; for (int i = 0; i < n; ++i) { const float a = p.x[i], q = p.y[i], x2 = a * p.c[i] - q * p.s[i]; p.y[i] = a * p.s[i] + q * p.c[i]; p.x[i] = x2; x += p.y[i] * p.m[i]; }
                p.ramp = std::min(1.0f, p.ramp + up); const float felt = pickup(x * p.ramp - p.k); float y = (felt - p.near) * p.g; p.near = felt;   // a pickup hears movement, not position
                if (p.knock > .0001f) { y += p.wind.runBand(rnd.next()) * p.knock; p.knock *= p.lpk; }
                p.svf[0].run(y); y = p.svf[0].low; e += inc; y *= e; b.L[s] += y * p.left; b.R[s] += y * p.right;
            }
            return;
        }
        const int n = p.n; const float up = 1 / (osr * (l.modes == PianoWire ? .0012f : .0008f)); const float bark = std::min(1.0f, l.bark), dig = .25f + .55f * bark, undo = .62f / dig;
        for (int s = 0; s < chunk; ++s) {
            float y = 0; for (int i = 0; i < n; ++i) { const float a = p.x[i], q = p.y[i], x2 = a * p.c[i] - q * p.s[i]; p.y[i] = a * p.s[i] + q * p.c[i]; p.x[i] = x2; y += p.y[i] * p.m[i]; }
            p.ramp = std::min(1.0f, p.ramp + up); e += inc; y *= p.ramp;
            if (bark > 0) y = (1 - 1 / (1 + soft(y * 1.5f) * dig)) * undo;   // the tine swinging past its pickup: close on one side, far on the other
            if (p.knock > .0001f) { y += p.wind.runBand(rnd.next()) * p.knock * 1.5f; p.knock *= p.lpk; }
            y *= e; b.L[s] += y * p.left; b.R[s] += y * p.right;
        }
    }
    void string(Part& p, const Layer& l, Bus& b, float note, float e, float inc) {
        const float shift = std::exp2((p.note - note) / 12), D = std::max(4.0f, p.dl * shift); const int N = int(p.wire.size()); const float close = p.amp.stage == 3 ? .985f : 1; const float slap = l.snap;
        const float dd = std::min(D, float(N - 4)); const int i0 = int(dd) - 1; const float f = dd - float(int(dd));   // three-point curve keeps high notes in tune and bright
        const float c0 = (1 - f) * (2 - f) * .5f * (f + 1), c1 = f * (2 - f) * (f + 1) * .5f, cm = -f * (1 - f) * (2 - f) / 6, c2 = -f * (1 - f) * (f + 1) / 6;
        const float P = std::max(1.0f, D * .13f);
        for (int s = 0; s < chunk; ++s) {
            auto rd = [&](int d) { int q = p.wp - d; while (q < 0) q += N; return p.wire[size_t(q)]; };
            float x = rd(i0) * cm + rd(i0 + 1) * c0 + rd(i0 + 2) * c1 + rd(i0 + 3) * c2;
            p.lp = x * (1 - p.lpk) + p.lp * p.lpk; float y = p.lp * p.loop * close;
            if (slap > .3f && std::abs(y) > .62f) y = std::copysign(.62f + (std::abs(y) - .62f) * .4f, y);   // string bouncing off the frets
            p.wire[size_t(p.wp)] = y; if (++p.wp >= N) p.wp = 0;
            float o = y - .55f * rd(int(P)); if (p.knock > .0002f) { o += p.wind.runBand(rnd.next()) * p.knock * 1.3f; p.knock *= p.windNow; }
            p.dcy = o - p.dcx + .9985f * p.dcy; p.dcx = o; e += inc; o = p.dcy * e; b.L[s] += o * p.left; b.R[s] += o * p.right;
        }
    }
    void finish(Bus& b, const Layer& l, float* outL, float* outR, float dt) {
        float peak = 0; for (int s = 0; s < chunk; ++s) peak = std::max(peak, std::max(std::abs(b.L[s]), std::abs(b.R[s]))); b.env += (peak - b.env) * (peak > b.env ? 1 - std::exp(-dt * 220) : 1 - std::exp(-dt * 9));
        const float d = l.drive, pre = 1 + d * 5, post = 1 / (1 + d * 1.7f);
        if (l.wah > 0) for (auto& w : b.wah) w.tune(380 * std::exp2(std::min(1.0f, b.env * 2.2f) * 2.4f), 3.5f, osr);
        for (int c = 0; c < 2; ++c) { float* x = c ? b.R : b.L; float* out = c ? outR : outL;
            for (int s = 0; s < chunk; ++s) {
                float y = x[s];
                if (l.body != NoBody) { float t = y; for (int j = 0; j < 5; ++j) if (b.shape.peak[j][0] > 0) t += b.peak[c][j].runBand(y) * b.shape.peak[j][2] * l.bodyAmt; y = l.body >= Ooh && l.body <= Ehh ? (t - y * .93f) * .6f : t * .6f; }
                if (l.wah > 0) { b.wah[c].run(y); y += (b.wah[c].band * b.wah[c].k * 2.6f - y) * l.wah; }
                y = b.hp[c].runHigh(y);
                if (d > .001f) { const float q = y * pre + d * .12f; y = (soft(q) - soft(d * .12f)) * post * (1 + d * .3f) + y * .1f; }
                if (l.speaker > 0) { const float q = b.cab[c][1].runHigh(b.cab[c][0].runLow(y)); y += (q * 1.2f - y) * l.speaker; }
                out[s] += y * l.gain;
            } }
    }
    void effects(float& l, float& r) {
        // a bucket-brigade chorus and a second, slightly different "take" thrown to the sides
        const float amt = sound.chorus;
        choP += .62f / sr; if (choP >= 1) choP -= 1; const float mid = (l + r) * .5f; cho.write(mid);
        if (amt > .001f) { const float w = sine(choP), z = sine(choP * 1 + .25f); const float a = cho.read((.0062f + .0018f * w) * sr), c = cho.read((.0071f - .0019f * z) * sr), t = cho.read((.017f + .0009f * z) * sr); l = l * (1 - .25f * amt) + (a * .75f + t * .2f) * amt; r = r * (1 - .25f * amt) + (c * .75f - t * .2f) * amt; }
        if (sound.pan > 0) { panP += sound.panRate / sr; if (panP >= 1) panP -= 1; const float w = sine(panP) * sound.pan; l *= 1 + w; r *= 1 - w; }
        // Thickness: a fuller bottom and a console leaning in, all before any room is added
        l *= sound.trim; r *= sound.trim; warm[0].run(l); warm[1].run(r); l = soft((l + warm[0].low * .32f) * 1.7f) * .66f; r = soft((r + warm[1].low * .32f) * 1.7f) * .66f;
        wetNow += (wet - wetNow) * (120 / sr); if (hushing && (tail -= 100 / sr) <= 0) { tail = 1; hushing = false; plate.prepare(sr); ecL.size(1.3f, sr); ecR.size(1.3f, sr); ecl = ecr = 0; } const float ec = sound.echo * wetNow * tail; ecT += (sound.echoTime - ecT) * (19 / sr);
        const float el = ecL.read(ecT * sr), er = ecR.read(std::min(1.29f, ecT * 1.5f) * sr); ecl += (el - ecl) * .32f; ecr += (er - ecr) * .32f; const float send = (l + r) * .5f; ecL.write(soft(send + ecr * .38f)); ecR.write(soft(send + ecl * .3f)); l += ecl * ec; r += ecr * ec;
        const float pl = (sound.plate * wetNow + std::max(0.0f, wetNow - 1) * .3f) * tail; float a, c; plate.run((l + r) * .5f, sound.plateTime, .55f, 18, a, c); l += a * pl; r += c * pl;   // past the middle even a dry sound gets a room
        auto block_ = [&](int i, float x) { const auto j = size_t(i); const float y = x - dc[j] + .9993f * dcv[j]; dc[j] = x; dcv[j] = y; return y; }; l = block_(0, l); r = block_(1, r);
        if (!std::isfinite(l + r)) { l = r = 0; prepareAgain(); }
    }
    static constexpr float Layer::* eased[] { &Layer::sub, &Layer::noise, &Layer::pw, &Layer::pwm, &Layer::mix2, &Layer::cross, &Layer::cents2, &Layer::res, &Layer::key, &Layer::env, &Layer::hp, &Layer::vib, &Layer::vibCut, &Layer::spread, &Layer::wide, &Layer::breath, &Layer::drive, &Layer::speaker, &Layer::wah, &Layer::s, &Layer::feel };
    static constexpr float Instrument::* easedAll[] { &Instrument::chorus, &Instrument::plate, &Instrument::plateTime, &Instrument::echo, &Instrument::pan, &Instrument::trim };
    void ease(float k) {   // every knob rides to where he put it in a few hundredths of a second
        if (!easing) return; float left = 0; auto go = [&](float& x, float to) { const float d = to - x; if (k >= 1 || std::abs(d) <= 1e-5f * std::max(1.0f, std::abs(to))) x = to; else { x += d * k; left = 1; } };
        for (size_t j = 0; j < sound.layers.size(); ++j) { auto& l = sound.layers[j]; const float hp = l.hp; for (auto m : eased) go(l.*m, aim.layers[j].*m); if (l.hp != hp) for (auto& h : bus[j].hp) h.tune(std::max(bus[j].shape.hp, l.hp), .7f, osr); }
        for (auto m : easedAll) go(sound.*m, aim.*m); easing = left > 0;
    }
    void prepareAgain() { hushing = false; tail = 1; std::fill(std::begin(mixL), std::end(mixL), 0.0f); std::fill(std::begin(mixR), std::end(mixR), 0.0f); fill = chunk; for (auto& w : warm) w.a = w.b = w.low = 0; for (auto& v : voices) v.on = false; for (int i = 0; i < 3; ++i) build(i); plate.prepare(sr); ecL.size(1.3f, sr); ecR.size(1.3f, sr); cho.size(.04f, sr); down[0] = down[1] = Half {}; for (auto& x : dc) x = 0; for (auto& x : dcv) x = 0; ecl = ecr = 0; }

    float sr = 48000, osr = 96000; int over = 2, fill = 0, keyCount = 0, keys[32] {}; float mixL[chunk] {}, mixR[chunk] {}, fade = 1, bend = 0, mod = 0, lastNote = -1, choP = 0, panP = 0, ecl = 0, ecr = 0, ecT = .25f, dc[2] {}, dcv[2] {};
    bool sustain = false, pending = false; uint64_t clock = 0; Random rnd; Instrument sound, next, aim; bool easing = false, hushing = false; float wetNow = 1, tail = 1;
    std::array<Voice, voicesMax> voices; std::array<Bus, 3> bus; std::vector<float> ex; Half down[2]; Svf warm[2]; Delay cho, ecL, ecR; Plate plate;
};
}
