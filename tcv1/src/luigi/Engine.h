// Luigi's sound engine. Plain C++, no JUCE, so it can be tested on its own. Nothing is sampled: every sound is worked out from how the real thing makes it.
// Three machines under one lid: a keyboard of struck and plucked things in front of a pickup, a drawbar organ, and an analog synth that can also bow, sing and blow.
// Behind them: tube drive, an amp, a wah that follows your hands, a spinning speaker, tape, spring and a room.
#pragma once
#include "Dsp.h"
#include "Params.h"
namespace lui {
enum Model { Tine, Reed, Clav, Upright, Vibes, Kalimba, Guitar }; enum Wave { Saw, Pulse, Tri, Sine, Moving, Strings, Ahh, Ooh, Horns };
struct Env { float v = 0; int stage = 3; void run(float a, float d, float s, float r, float dt) { if (stage == 0) { v += (1.25f - v) * (1 - std::exp(-dt * 1.61f / a)); if (v >= 1) { v = 1; stage = 1; } } else if (stage == 1) v += (s - v) * (1 - std::exp(-dt * 3 / d)); else v -= v * (1 - std::exp(-dt * 4 / r)); } };
struct Voice {
    int note = -1, key = -1; bool on = false, held = false, dying = false, fresh = true; uint64_t age = 0; float vel = 0, pitch = 60, step = 0, g = 0, quick = 0;
    Env amp, filt; float p1[7] {}, p2[7] {}, jit[7] {}, vib[7] {}, wander = 0, aim = 0, subP = 0, sung = 0, mover = 0;
    int kind = 0, modes = 0; float mp[10] {}, ma[10] {}, mr[10] {}, mf[10] {}, hpX = 0, hpY = 0, thumpP = 0, thump = 0, nz = 0, nzL = 0; std::vector<float> str; int sp = 0; float sl = 0, sg = 1, sd = 100, strOn = 0;
    float op[9] {}, clk = 0, clkL = 0, pr = 0; Svf form[2][2][4]; Ladder lad[2];
};
class Engine {
public:
    static constexpr int voicesMax = 20, most = 12, chunk = 16;
    void prepare(double rate) {
        sr = float(rate); over = sr < 80000 ? 2 : 1; osr = sr * float(over); cur = held = target; trim = trimTo; gate = 1; fill = chunk;
        for (auto& v : voices) { v = Voice {}; v.str.assign(size_t(osr / 24), 0.0f); } keyCount = waiting = 0; pedalDown = false; bendTo = wheel = press = 0; lastNote = -1; clearSpace();
        for (int i = 0; i < 2; ++i) { down[i] = Half {}; cabLow[i].tune(4600, .8f, osr); cabHigh[i].tune(85, .8f, osr); cabMid[i].tune(1900, .9f, osr); under[i].tune(110, .6f, sr); wahF[i].tune(600, 3, osr); } follow = 0; now = 0; lastStart = -1e9; heat = 0;
    }
    void set(const Values& v, float level_ = 1) { target = v; trimTo = level_; }
    void wake() { cur = held = target; trim = trimTo; gate = 1; fill = chunk; }
    void pitchBend(float x) { bendTo = x; } void modWheel(float x) { wheel = x; } void pressure(float x) { press = x; }
    void clockFrom(double bpm, double, bool) { tempo = float(std::clamp(bpm, 20.0, 400.0)); }
    int active() const { int n = 0; for (auto& v : voices) n += v.on; return n; } bool silent() const { return active() == 0 && waiting == 0; } bool busy() const { return keyCount > 0; }
    void noteOn(int note, float vel) {
        for (int i = 0; i < keyCount; ++i) if (keys[i].note == note) { drop(i); break; } if (keyCount == 32) drop(0); const bool first = keyCount == 0; keys[keyCount++] = { note, vel, true };
        const int c = target[solo] > .5f ? 0 : std::clamp(int(target[chord] + .5f), 0, 9); if (now - lastStart > .045 * double(sr)) stack = 0; lastStart = now;
        for (int k = 0; k < 5; ++k) { const int up = chordNotes[c][k]; if (up == 99 || note + up < 0 || note + up > 126) continue; const float l = target[lag]; const double late = stack == 0 ? 0 : double(l * l * .11f * float(std::min(stack, 6)) * (.8f + .2f * rnd.unit()) * sr); ++stack; const float v = vel * (c && k ? .86f : 1); if (late < 1) start(note + up, note, v, first && k == 0); else if (waiting < 64) queue[waiting++] = { note + up, note, v, now + late, false }; }
    }
    void noteOff(int note) { for (int i = 0; i < keyCount; ++i) if (keys[i].note == note && keys[i].down) { if (pedalDown) keys[i].down = false; else { drop(i); stop(note); } break; } }
    void pedal(bool d) { if (d == pedalDown) return; pedalDown = d; if (d) return; for (int i = keyCount; i-- > 0;) if (!keys[i].down) { const int n = keys[i].note; drop(i); stop(n); } }
    void allOff() { pedalDown = false; keyCount = waiting = 0; for (auto& v : voices) if (v.on) letGo(v); }
    void hush() { pedalDown = false; keyCount = waiting = 0; for (auto& v : voices) if (v.on) letGo(v, .006f); hushing = true; }      // everything, echoes included, in a hundredth of a second
    void render(float* L, float* R, int n) {
        for (int i = 0; i < n; ++i) {
            if (waiting) for (int k = 0; k < waiting;) { if (queue[k].when <= now) { const auto q = queue[k]; for (int j = k; j + 1 < waiting; ++j) queue[j] = queue[j + 1]; --waiting; start(q.note, q.key, q.vel, false); if (q.gone) release(q.key); } else ++k; }
            if (fill >= chunk) { block(); fill = 0; } float l, r;
            if (over == 2) { l = down[0].run(mixL[fill], mixL[fill + 1]); r = down[1].run(mixR[fill], mixR[fill + 1]); fill += 2; } else { l = mixL[fill]; r = mixR[fill]; ++fill; }
            effects(l, r); L[i] = l; R[i] = r; now += 1;
        }
    }
    float glow = 0; int arpLight = -1;
private:
    struct Key { int note; float vel; bool down; }; struct Late { int note, key; float vel; double when; bool gone; };
    void drop(int i) { for (; i + 1 < keyCount; ++i) keys[i] = keys[i + 1]; --keyCount; }
    int pick(P p) const { return int(held[size_t(p)] + .5f); } float at(P p) const { return cur[size_t(p)]; }
    void letGo(Voice& v, float quick = 0) { v.amp.stage = v.filt.stage = 3; if (v.held && !v.dying) { v.clk = .5f; } v.held = false; if (quick > 0) { v.dying = true; v.quick = quick; } }
    void release(int key) { for (auto& v : voices) if (v.on && v.held && v.key == key) letGo(v); }
    void stop(int key) {
        for (int k = 0; k < waiting; ++k) if (queue[k].key == key) queue[k].gone = true;
        if (target[solo] < .5f) { release(key); return; } if (keyCount == 0) { for (auto& v : voices) if (v.on && v.held) letGo(v); return; }
        const int last = keys[keyCount - 1].note; for (auto& v : voices) if (v.on && v.held && !v.dying) { if (v.note != last) { v.note = v.key = last; lastNote = float(last); if (v.kind == Clav || v.kind == Guitar || v.modes) strike(v); } return; }
    }
    void start(int note, int key, float vel, bool first) {
        Voice* v = nullptr;
        if (target[solo] > .5f) { Voice* h = nullptr; for (auto& x : voices) if (x.on && !x.dying) { if (x.held && !h) h = &x; else letGo(x, .012f); } if (h) { h->note = h->key = note; h->vel = vel; lastNote = float(note); if (h->modes || h->strOn > 0) strike(*h); return; } }   // joined notes slide; struck things are struck again
        for (auto& x : voices) if (x.on && x.note == note && !x.dying) letGo(x, .02f);
        for (;;) { int n = 0; Voice* old = nullptr; for (auto& x : voices) if (x.on && !x.dying) { ++n; if (!old || (!x.held && old->held) || (x.held == old->held && x.age < old->age)) old = &x; } if (n < most) break; letGo(*old, .012f); }
        for (auto& x : voices) if (!x.on && (!v || x.age < v->age)) v = &x; if (!v) for (auto& x : voices) if (x.dying && (!v || x.age < v->age)) v = &x; if (!v) v = &voices[0];
        auto s = std::move(v->str); std::fill(s.begin(), s.end(), 0.0f); *v = Voice {}; v->str = std::move(s);
        v->note = note; v->key = key; v->vel = vel; v->pitch = target[glide] > .002f && lastNote >= 0 ? lastNote : float(note); v->on = v->held = true; v->age = ++clock; v->amp.stage = v->filt.stage = 0; lastNote = float(note); v->aim = rnd.next(); v->wander = rnd.next(); v->mover = rnd.unit();
        for (int i = 0; i < 7; ++i) { v->p1[i] = i ? rnd.unit() : 0; v->p2[i] = i ? rnd.unit() : .31f; v->jit[i] = rnd.next(); v->vib[i] = rnd.unit(); } for (int i = 0; i < 9; ++i) v->op[i] = rnd.unit();
        v->clk = 1; v->pr = first ? 1.0f : 0.0f; if (target[klevel] > .001f) strike(*v);
    }
    // ---- the hammer, the tine, the reed, the string
    void strike(Voice& v) {
        const int k = v.kind = std::clamp(int(target[model] + .5f), 0, 6); const float f = hz(float(v.note)), vel = v.vel, feel = target[touch], hard = std::clamp(.62f + (vel - .62f) * (.4f + feel), .05f, 1.0f), D = std::exp2((target[decay] - .5f) * 4), low = std::exp2((60 - float(v.note)) / 20), b = target[bell];
        auto mode = [&](int i, float ratio, float level_, float t60) { v.mr[i] = ratio; v.ma[i] = level_; v.mf[i] = std::exp(-6.9f * float(chunk) / (std::max(.01f, t60 * D) * osr)); if (!v.on || v.fresh) v.mp[i] = i ? rnd.unit() * .1f : 0; };
        v.modes = 0; v.strOn = 0; v.thump = target[knock] * hard; v.nz = target[knock] * hard; v.thumpP = 0;
        if (k == Tine) { v.modes = 4; mode(0, 1, hard, 9 * low); mode(1, 6.27f, b * hard * hard * .30f, .55f * low); mode(2, 17.55f, b * hard * hard * hard * .16f, .13f); mode(3, 2.0f, .05f * hard, 1.2f * low); }
        else if (k == Reed) { v.modes = 3; mode(0, 1, hard, 3.6f * low); mode(1, 6.05f, b * hard * hard * .14f, .20f); mode(2, 2.98f, b * hard * .07f, .5f * low); }
        else if (k == Upright) { v.modes = 10; for (int n = 1; n <= 10; ++n) { const float N = float(n), B = .00035f * std::exp2((float(v.note) - 60) / 14), str_ = std::abs(std::sin(3.14159f * N * .13f)); mode(n - 1, N * std::sqrt(1 + B * N * N), hard * 1.5f * str_ / (.35f + std::pow(N, 1.05f - .5f * b)) * std::exp(-(1 - hard) * N * .22f), 7 * low / (1 + .38f * N)); } }
        else if (k == Vibes) { v.modes = 4; mode(0, 1, hard, 5.5f * low); mode(1, 3.984f, b * .42f * hard, 1.1f * low); mode(2, 10.1f, b * .22f * hard * hard, .25f); mode(3, 18.6f, b * .08f * hard * hard, .08f); }
        else if (k == Kalimba) { v.modes = 4; mode(0, 1, hard, 1.9f * low); mode(1, 2.01f, .10f * hard, .5f); mode(2, 5.42f, b * .34f * hard, .16f); mode(3, 11.3f, b * .20f * hard * hard, .05f); }
        else {   // a string: put a kink in it and let it go round
            const bool g = k == Guitar; const float T = (g ? 5.0f : 2.6f) * low * D; v.sd = std::min(osr / f, float(v.str.size() - 8)); v.sg = std::pow(10.0f, -3 / (f * T)); const int n = int(v.sd) + 4, N = int(v.str.size()); const float p = g ? .19f : .085f + .1f * target[angle]; float a = 0, z = 0; const float lp = g ? .10f + .35f * hard * (.4f + b) : .16f + .7f * hard * (.35f + b); double sum = 0;
            for (int i = 0; i < n; ++i) { const float x = std::fmod(float(i) / v.sd, 1.0f); float y = x < p ? 1 : -p / (1 - p); if (g) y = x < p ? x / p - .5f : .5f - (x - p) / (1 - p); a += (y - a) * std::min(1.0f, lp); z += (a - z) * std::min(1.0f, lp * 1.6f); v.str[size_t(i)] = z * hard * (g ? 1.2f : .9f) + rnd.next() * .02f * hard; sum += v.str[size_t(i)]; } for (int i = 0; i < n; ++i) v.str[size_t(i)] -= float(sum / n); v.sp = n % N; v.sl = 0; v.strOn = 1;
        }
    }
    void keysOf(Voice& v, float f, float* out, float dt) {
        const float lv = at(klevel) * at(klevel) * 1.25f, bk = at(bark), an = at(angle); if (lv < 1e-5f || (v.modes == 0 && v.strOn <= 0)) return; float tmp[chunk];
        if (v.modes) {
            for (float& x : tmp) x = 0; const int kind = v.kind; float up[chunk]; for (float& x : up) x = 0;
            for (int m = 0; m < v.modes; ++m) { if (v.ma[m] < 1e-5f) continue; const float inc = f * v.mr[m] / osr; if (inc > .42f) continue; const float a0 = v.ma[m], a1 = a0 * v.mf[m], da = (a1 - a0) / chunk; float p = v.mp[m], a = a0; float* to = (kind == Reed && m) ? up : tmp; for (int s = 0; s < chunk; ++s) { p += inc; if (p >= 1) p -= 1; a += da; to[s] += sine(p) * a; } v.mp[m] = p; v.ma[m] = a1; }
            if (kind == Tine) { const float g = .55f + bk * 2.3f, o = .12f + an * .95f, c = 1 / (1 + o * o), n = 1.15f / (std::pow(g, .75f) * (.35f + std::min(.62f, o))); for (float& x : tmp) { const float u = x * g + o; x = (c - 1 / (1 + u * u)) * n; } }     // a steel tine swinging past the tip of a magnet: the closer and harder, the more it barks
            else if (kind == Reed) { const float k = .22f + bk * .66f, n = .8f - .45f * bk; for (int s = 0; s < chunk; ++s) { const float x = tmp[s] * .98f, y = (x + an * .25f * x * x) / (1 - k * std::min(1.0f, x)); tmp[s] = y * n + up[s]; } }                             // a steel reed closing on a charged plate
            else if (kind == Upright) { for (float& x : tmp) { v.nzL += (x - v.nzL) * (.25f + .75f * bk); x = v.nzL * .95f; } }
            else if (bk > .01f) for (float& x : tmp) x = x + (soft(x * (1 + 3 * bk)) * .7f - x) * bk * .6f;
        } else {
            const int N = int(v.str.size()); const float D = std::clamp(osr / f - (v.kind == Guitar ? 1.15f : .75f), 4.0f, float(N - 6)), take = D * (v.kind == Guitar ? .23f + .2f * an : .08f + .35f * an), damp = v.kind == Guitar ? .55f : .75f; const float g = v.held ? v.sg : v.sg * std::exp(-dt * 1.2f);
            auto rd = [&](float d) { float q = float(v.sp) - d; if (q < 0) q += float(N); const int i = std::min(int(q), N - 1), j = i + 1 == N ? 0 : i + 1; return v.str[size_t(i)] + (v.str[size_t(j)] - v.str[size_t(i)]) * (q - float(i)); };
            for (float& x : tmp) { const float y = rd(D); v.sl += (y - v.sl) * damp; const float comb = y - rd(take) * .82f; v.str[size_t(v.sp)] = v.sl * g; if (++v.sp >= N) v.sp = 0; x = v.kind == Clav ? soft(comb * (1.1f + bk * 2.6f)) * (.95f - .35f * bk) : (y * .55f + comb * .5f) * 1.25f; }
        }
        const float hp = 1 - twoPi * 28 / osr, tk = std::exp(-dt * 42), nk = std::exp(-dt * 170), ta = v.thump * .30f, na = v.nz * .16f;
        for (int s = 0; s < chunk; ++s) { v.hpY = tmp[s] - v.hpX + hp * v.hpY; v.hpX = tmp[s]; float y = v.hpY; if (ta > 1e-4f) { v.thumpP += 78 / osr; if (v.thumpP >= 1) v.thumpP -= 1; y += sine(v.thumpP) * ta; } if (na > 1e-5f) { v.clkL += (rnd.next() - v.clkL) * .16f; y += v.clkL * na * 2; } out[s] += y * lv * 1.35f; } v.thump *= tk; v.nz *= nk;
    }
    // ---- the organ: nine wheels a note, and the contacts that click
    void organ(Voice& v, float f, float* out, float dt) {
        const float sw = at(swell) * at(swell); if (sw < 1e-5f) return; static constexpr float ratio[9] = { .5f, 1.4983f, 1, 2, 2.9966f, 4, 5.0397f, 5.9932f, 8 };
        for (int i = 0; i < 9; ++i) { const float d = cur[size_t(d1 + i)]; const float a0 = d < .004f ? 0 : std::pow(10.0f, (d * 8 - 8) * .15f) * std::min(1.0f, d * 8), pc = i == 4 ? at(perc) * v.pr * 1.1f : 0, a = (a0 + pc) * .21f * sw; float r = ratio[i]; while (f * r > 6000) r *= .5f; if (a < 1e-5f) continue; const float inc = f * r / osr; float p = v.op[i]; for (int s = 0; s < chunk; ++s) { p += inc; if (p >= 1) p -= 1; out[s] += sine(p) * a; } v.op[i] = p; }
        v.pr *= std::exp(-dt * 6.5f); const float c = v.clk * at(click) * sw * .85f; if (c > 1e-4f) for (int s = 0; s < chunk; ++s) { v.nzL += (rnd.next() - v.nzL) * .35f; out[s] += v.nzL * c; } v.clk *= std::exp(-dt * 260);
    }
    // ---- one slice of sound, sixteen samples at double speed
    void block() {
        const float dt = float(chunk) / osr, k = 1 - std::exp(-dt * 90); bool flip = false; for (int i : { int(w1), int(w2), int(model), int(amp), int(wah) }) if (std::abs(held[size_t(i)] - target[size_t(i)]) > .01f) flip = true;
        if (flip && active() > 0) { gate = std::max(0.0f, gate - dt * 220); if (gate <= 0) flip = false; } else flip = false;                       // a switch flips behind a blink of silence, so it never clicks
        if (!flip) { for (int i = 0; i < count; ++i) if (isSwitch(i)) held[size_t(i)] = target[size_t(i)]; if (gate < 1) gate = std::min(1.0f, gate + dt * 220); }
        for (int i = 0; i < count; ++i) if (isSwitch(i)) cur[size_t(i)] = held[size_t(i)]; else { auto& c = cur[size_t(i)]; const float t = target[size_t(i)]; if (i == cutoff) c *= std::pow(t / c, k); else c += (t - c) * k; if (std::abs(c - t) < 1e-5f * std::max(1.0f, std::abs(t))) c = t; }
        trim += (trimTo - trim) * k; bendNow += (bendTo - bendNow) * (1 - std::exp(-dt * 200)); lfoP += at(srate) * dt; lfoP -= std::floor(lfoP); lfo = sine(lfoP); vibP += 5.7f * dt; vibP -= std::floor(vibP);
        std::fill(std::begin(mixL), std::end(mixL), 0.0f); std::fill(std::begin(mixR), std::end(mixR), 0.0f); int n = 0; for (auto& v : voices) if (v.on) { voice(v, dt); ++n; }
        alive += ((n ? 1.0f : 0.0f) - alive) * (1 - std::exp(-dt * (n ? 30 : 5))); rack(dt);
    }
    void voice(Voice& v, float dt) {
        const float feel = at(touch), vv = v.vel - .75f; v.amp.run(std::max(.0008f, at(aa)), at(ad), at(as_), v.dying ? v.quick : std::max(.008f, at(ar)), dt); v.filt.run(at(fa), at(fd), at(fs), at(fr), dt);
        if (v.amp.stage == 3 && v.amp.v < .0003f) { v.on = false; return; }
        const float gl = at(glide); v.pitch += (float(v.note) - v.pitch) * (gl > .002f ? 1 - std::exp(-dt * 3.6f / gl) : 1); if (std::abs(v.pitch - float(v.note)) < .002f) v.pitch = float(v.note);
        if (rnd.unit() < dt * 1.1f) v.aim = rnd.next(); v.wander += (v.aim - v.wander) * dt * 1.3f; const float dr = at(drift), sp = at(spitch), note = v.pitch + bendNow * at(bend) + v.wander * dr * .26f + sp * sp * 7 * lfo + wheel * .4f * sine(vibP), f = std::min(hz(note), osr * .2f);
        float x[2][chunk] {}, c0[chunk] {}; keysOf(v, f, c0, dt); organ(v, f, c0, dt);
        // the synth: two banks of players. The bowed, sung and blown ones each go through a body of their own
        const float lv = at(level) * at(level) * .62f; const int n = std::clamp(pick(players), 1, 7); const bool two = n > 1 && at(width) > .001f; v.sung += (1 - v.sung) * dt * 2.2f;
        if (lv > 1e-5f) { const float m = at(mix), l[2] = { std::cos(m * 1.5707963f), std::sin(m * 1.5707963f) }, even = 1 / std::sqrt(float(n)); v.mover += .37f * dt; v.mover -= std::floor(v.mover);
            for (int o = 0; o < 2; ++o) { if (l[o] < .002f) continue; const int w = pick(o ? w2 : w1); const bool body = w >= Strings; float y[2][chunk] {}; const float det = at(detune), pw = w == Moving ? .5f + .38f * sine(v.mover + float(o) * .3f) : .5f;
                for (int i = 0; i < n; ++i) {
                    const float where = n == 1 ? (o ? 1.0f : 0.0f) : 2 * float(i) / float(n - 1) - 1; float cts = where * det * (n == 1 ? 1 : (o ? .53f : .47f)) * (1 + .15f * v.jit[i]); if (body) { v.vib[i] += (w == Strings ? 5.2f : w == Horns ? 4.9f : 5.4f) * (1 + .09f * v.jit[i]) * dt * .5f; v.vib[i] -= std::floor(v.vib[i]); cts += sine(v.vib[i]) * (w == Horns ? 5.0f : w == Strings ? 9.0f : 13.0f) * v.sung + (w == Horns ? -26 * std::exp(-v.sung * 60) : 0); }
                    const float d = std::min(hz(note + (o ? at(tune) : 0) + cts * .01f) / osr, .45f), pan = two ? (((i + o) & 1) ? -1.0f : 1.0f) * std::abs(where) * std::min(1.0f, at(width)) : 0, gL = std::sqrt(.5f * (1 - pan)) * 1.414f * even, gR = std::sqrt(.5f * (1 + pan)) * 1.414f * even; float p = (o ? v.p2 : v.p1)[i];
                    for (int s = 0; s < chunk; ++s) { p += d; if (p >= 1) p -= 1; float q; switch (w) { case Pulse: q = pulse(p, d, .5f); break; case Moving: q = pulse(p, d, pw); break; case Tri: q = tri(p); break; case Sine: q = sine(p); break; default: q = saw(p, d); } y[0][s] += q * gL; if (two) y[1][s] += q * gR; } (o ? v.p2 : v.p1)[i] = p;
                }
                if (body) { static constexpr float F[4][4] = { { 290, 520, 1150, 2900 }, { 760, 1180, 2600, 3500 }, { 340, 780, 2350, 3300 }, { 560, 1250, 2300, 3400 } }, G[4][4] = { { .5f, .55f, .5f, .6f }, { 1.5f, 1.15f, .55f, .30f }, { 1.9f, .80f, .16f, .10f }, { .9f, 1.05f, .8f, .35f } }, Q[4][4] = { { 2.2f, 2, 1.4f, 1.2f }, { 3.8f, 4.6f, 5, 5 }, { 3.6f, 4.6f, 5.5f, 5.5f }, { 1.8f, 1.8f, 2.2f, 2.5f } }, dry[4] = { .50f, .13f, .11f, .34f }, air[4] = { 0, .10f, .05f, .02f }; const int b = w - Strings; const float up = b == 1 || b == 2 ? std::exp2((note - 60) / 40) : 1;
                    for (int c = 0; c < (two ? 2 : 1); ++c) { for (int j = 0; j < 4; ++j) v.form[o][c][j].tune(F[b][j] * up * (c ? 1.02f : 1), Q[b][j], osr); for (int s = 0; s < chunk; ++s) { const float in = y[c][s] + rnd.next() * air[b]; float z = in * dry[b]; for (int j = 0; j < 4; ++j) z += v.form[o][c][j].runBand(in) * G[b][j]; y[c][s] = z * 1.15f; } } }
                for (int s = 0; s < chunk; ++s) { x[0][s] += y[0][s] * l[o] * lv; if (two) x[1][s] += y[1][s] * l[o] * lv; }
            }
        }
        const float sb = at(sub) * .7f, nz = at(noise) * at(noise) * .6f, sd = std::min(.4f, hz(note - 12) / osr); for (int s = 0; s < chunk; ++s) { v.subP += sd; if (v.subP >= 1) v.subP -= 1; const float e = c0[s] + (sb > .0005f ? soft(sine(v.subP) * 1.8f) * sb : 0) + (nz > 1e-5f ? rnd.next() * nz : 0); x[0][s] += e; if (two) x[1][s] += e; }
        const float oct = at(fkey) * (v.pitch - 60) / 12 + at(fenv) * std::abs(at(fenv)) * 7.5f * v.filt.v * (1 + vv * feel) + vv * feel * 1.4f + at(sfilt) * at(sfilt) * 3.5f * lfo + press * 2 + v.wander * dr * .3f, cut = std::clamp(at(cutoff) * std::exp2(oct), 28.0f, std::min(20000.0f, osr * .42f)), g1 = std::tan(3.14159265f * cut / osr), rs = at(res) * 4.05f; if (v.fresh) v.g = g1;
        const float gs = (g1 - v.g) / chunk, own = at(klevel) > .01f && v.kind < Clav ? .45f : 1, loud = std::pow(std::max(.02f, v.vel), (.2f + feel * .9f) * own), aim = v.amp.v * loud, inc = (aim - v.step) / chunk;
        for (int c = 0; c < (two ? 2 : 1); ++c) { float g = v.g, e = v.step; float* out = c ? mixR : mixL; for (int s = 0; s < chunk; ++s) { g += gs; e += inc; const float y = v.lad[c].run(x[c][s] * .8f, g, rs) * 1.5f * e; out[s] += y; if (!two) mixR[s] += y; } }
        v.g = g1; v.step = aim; v.fresh = false;
    }
    // ---- drive, the wah and the amp: the whole chord goes in together
    void rack(float dt) {
        const float d = at(drive), pre = 1 + d * 4 + d * d * 22, on_ = std::min(1.0f, d * 10), bias = .24f * d, sb = soft(bias); const bool wa = pick(wah) > 0, am = pick(amp) > 0; float pk = 0; for (int s = 0; s < chunk; ++s) pk = std::max(pk, std::abs(mixL[s]) + std::abs(mixR[s])); follow += (std::min(1.0f, pk * .62f) - follow) * (1 - std::exp(-dt * (pk * .62f > follow ? 55 : 7))); if (wa) for (auto& w : wahF) w.tune(330 * std::exp2(follow * 3.1f), 3.4f, osr);
        for (int s = 0; s < chunk; ++s) for (int c = 0; c < 2; ++c) { float& io = c ? mixR[s] : mixL[s]; float y = io * gate; if (wa) { wahF[c].run(y); y = wahF[c].band * 1.15f + wahF[c].low * .22f; } if (d > .0005f) { const float w = (soft(y * pre + bias) - sb) * (.86f - .1f * d); y += (w - y) * on_; } if (am) { float z = cabHigh[c].runHigh(cabLow[c].runLow(soft(y * 1.7f))); z += cabMid[c].runBand(z) * .55f; y = z * .92f; } io = y; }
        heat = std::max(pk, heat * std::exp(-dt * 6)); glow = heat;
    }
    void clearSpace() { for (auto& p : ph) for (auto& x : p) x = 0; phS[0] = phS[1] = 0; cho.size(.05f, sr); ecL.size(3.1f, sr); ecR.size(3.1f, sr); plate.prepare(sr); horn.size(.012f, sr); drum.size(.012f, sr); for (auto& t : tapeD) t.size(.03f, sr); for (auto& q : spr) q = 0; sprD[0].size(.075f, sr); sprD[1].size(.09f, sr); for (auto& c : sprA) for (auto& x : c) x = 0; ecl = ecr = ehl = ehr = 0; ecT = 0; xo = 0; tl[0] = tl[1] = 0; for (auto& x : dc) x = 0; for (auto& x : dcv) x = 0; }
    void effects(float& l, float& r) {
        const float hm = at(hum) * alive; if (hm > 1e-4f) { humP += 60 / sr; if (humP >= 1) humP -= 1; float q = humP * 3; q -= std::floor(q); const float z = (sine(humP) + .5f * sine(q) + rnd.next() * .35f) * hm * hm * .035f; l += z; r += z; }
        const float pz = at(phase); if (pz > .001f || phOn > .001f) { phOn += (pz - phOn) * .001f; if ((++phC & 15) == 0) { phP += .32f * 16 / sr; phP -= std::floor(phP); for (int c = 0; c < 2; ++c) { const float f = 560 * std::exp2(1.5f * sine(phP + float(c) * .10f)), g = std::tan(3.14159265f * f / sr); phK[c] = (g - 1) / (g + 1); } } for (int c = 0; c < 2; ++c) { float& io = c ? r : l; float y = io + phS[c] * .5f * phOn; for (int i = 0; i < 4; ++i) { float& z = ph[c][i]; const float o = phK[c] * y + z; z = y - phK[c] * o; y = o; } phS[c] = soft(y); io += (y - io) * .5f * phOn; } }
        const float ch = at(chorus); choP += .62f / sr; if (choP >= 1) choP -= 1; cho.write((l + r) * .5f); if (ch > .001f) { const float w = sine(choP), z = sine(choP + .25f), a = cho.read((.0065f + .0022f * w) * sr), b = cho.read((.0078f - .0023f * z) * sr), t = cho.read((.0171f + .0012f * z) * sr); l = l * (1 - .28f * ch) + (a * .78f + t * .26f) * ch; r = r * (1 - .28f * ch) + (b * .78f - t * .26f) * ch; }
        // the spinning speaker: a horn and a drum, each coming round at its own speed, slow to speed up
        spinOn += ((pick(spin) > 0 ? 1.0f : 0.0f) - spinOn) * (12 / sr); const bool q_ = pick(fast) > 0; hornV += ((q_ ? 6.7f : .82f) - hornV) * (1.6f / sr); drumV += ((q_ ? 5.9f : .70f) - drumV) * (.55f / sr); hornP += hornV / sr; if (hornP >= 1) hornP -= 1; drumP += drumV / sr; if (drumP >= 1) drumP -= 1;
        { const float in = (l + r) * .5f; xo += (in - xo) * std::min(1.0f, twoPi * 800 / sr); horn.write(in - xo); drum.write(xo); if (spinOn > .001f) { const float s = sine(hornP), c = sine(hornP + .25f), ds = sine(drumP), dc_ = sine(drumP + .25f), hl = horn.read((.0016f + .00085f * s) * sr) * (.80f + .34f * c), hr = horn.read((.0016f - .00085f * c) * sr) * (.80f - .34f * s), b = drum.read((.0014f + .0004f * ds) * sr); l += (hl * 1.1f + b * (.95f + .18f * dc_) - l) * spinOn; r += (hr * 1.1f + b * (.95f - .18f * ds) - r) * spinOn; } }
        const float tr = at(trem); trP += 5.3f / sr; if (trP >= 1) trP -= 1; { const float g = 1 - tr * .62f * (.5f + .5f * sine(trP)); l *= g; r *= g; } const float pn = at(span) * lfo; if (std::abs(pn) > 1e-5f) { l *= 1 - std::max(0.0f, pn) * .92f; r *= 1 + std::min(0.0f, pn) * .92f; }
        { const float m = (l + r) * .5f, sd = (l - r) * .5f * at(width); l = m + sd; r = m - sd; }
        const float tp = at(tape); wowP += .73f / sr; if (wowP >= 1) wowP -= 1; flP += 8.6f / sr; if (flP >= 1) flP -= 1; tapeD[0].write(l); tapeD[1].write(r); tapeOn += ((tp > .004f ? 1.0f : 0.0f) - tapeOn) * (200 / sr); if (tapeOn > .001f) { const float dly = (.006f + tp * tp * (.0021f * sine(wowP) + .00010f * sine(flP))) * sr, m = tapeOn, lp = std::min(1.0f, twoPi * (17000 - 11500 * tp) / sr); for (int c = 0; c < 2; ++c) { float x = tapeD[c].read(dly); x = soft(x * (1 + tp * 1.5f)) * (1 - .22f * tp); tl[c] += (x - tl[c]) * lp; float& io = c ? r : l; io += (tl[c] + rnd.next() * tp * tp * .0011f * alive - io) * m; } }
        l *= trim; r *= trim; under[0].run(l); under[1].run(r); l = soft((l + under[0].low * .16f) * 1.4f) * .78f; r = soft((r + under[1].low * .16f) * 1.4f) * .78f;      // a console leaning in before the room
        const float W = at(wet) * tail; if (hushing) { tail -= 100 / sr; if (tail <= 0) { tail = 1; hushing = false; for (auto& v : voices) if (v.dying) v.on = false; clearSpace(); } }
        const float want = std::min(3.0f, timeBeats[std::clamp(int(cur[time_] + .5f), 0, 6)] * 60 / tempo) * sr; ecT = ecT < 1 ? want : ecT + (want - ecT) * (9 / sr); const float e = at(echo), fb = (.22f + .42f * e) * tail;
        { const float wob = sine(wowP) * .0004f * sr, a = ecL.read(ecT + wob), b = ecR.read(ecT - wob); ecl += (a - ecl) * .30f; ecr += (b - ecr) * .30f; ehl += (ecl - ehl) * .02f; ehr += (ecr - ehr) * .02f; const float send = (l + r) * .5f; ecL.write(soft(send + (ecr - ehr) * fb)); ecR.write(soft((ecl - ehl) * (.35f + fb * .65f))); const float g = e * W * .8f; l += (ecl - ehl) * g; r += (ecr - ehr) * g; }
        const float sg = at(spring) * W; { float in = (l + r) * .5f; for (int c = 0; c < 2; ++c) { float x = in * .6f + sprD[c].read((c ? .0531f : .0437f) * sr * (1 + .0006f * sine(wowP + float(c) * .4f))) * -.70f * tail; for (float& z : sprA[c]) { const float k = .58f, o = k * x + z; z = x - k * o; x = o; } spr[c] += (x - spr[c]) * .34f; spr[c + 2] += (spr[c] - spr[c + 2]) * .012f; const float y = spr[c] - spr[c + 2]; sprD[c].write(y); if (sg > 1e-5f) (c ? r : l) += y * sg * .95f; } }   // two coils of wire: the highs run ahead and it goes boing
        const float rv = at(room) * W + std::max(0.0f, at(wet) - 1) * .2f * tail; float a, c; plate.run((l + r) * .5f, .55f + at(room) * 3.1f, .42f, 14, a, c); l += a * rv; r += c * rv;
        for (int i = 0; i < 2; ++i) { float& x = i ? r : l; const float y = x - dc[i] + (1 - 32 / sr) * dcv[i]; dc[i] = x; dcv[i] = y; x = y; }
        if (!std::isfinite(l + r)) { l = r = 0; for (auto& v : voices) { v.on = false; auto s = std::move(v.str); std::fill(s.begin(), s.end(), 0.0f); v = Voice {}; v.str = std::move(s); } clearSpace(); follow = 0; for (int i = 0; i < 2; ++i) { down[i] = Half {}; for (auto* f : { &cabLow[i], &cabHigh[i], &cabMid[i], &under[i], &wahF[i] }) f->a = f->b = 0; } fill = chunk; }
    }
    float sr = 48000, osr = 96000, trim = 1, trimTo = 1, gate = 1, bendTo = 0, bendNow = 0, wheel = 0, press = 0, lastNote = -1, lfoP = 0, lfo = 0, vibP = 0, tempo = 120, heat = 0, tail = 1, follow = 0, alive = 0; int over = 2, fill = chunk, keyCount = 0, waiting = 0, stack = 0; bool pedalDown = false, hushing = false; double now = 0, lastStart = -1e9; uint64_t clock = 0;
    Key keys[32] {}; Late queue[64] {}; Values target = initial(), cur = initial(), held = initial(); std::array<Voice, voicesMax> voices; Random rnd; float mixL[chunk] {}, mixR[chunk] {}; Half down[2]; Svf cabLow[2], cabHigh[2], cabMid[2], under[2], wahF[2];
    float tapeOn = 0, ph[2][4] {}, phS[2] {}, phK[2] {}, phP = 0, phOn = 0, choP = 0, humP = 0, spinOn = 0, hornV = .8f, drumV = .7f, hornP = 0, drumP = .3f, xo = 0, trP = 0, wowP = 0, flP = 0, tl[2] {}, ecl = 0, ecr = 0, ehl = 0, ehr = 0, ecT = 0, spr[4] {}, sprA[2][24] {}, dc[2] {}, dcv[2] {}; int phC = 0; Delay cho, ecL, ecR, horn, drum, tapeD[2], sprD[2]; Plate plate;
};
}
