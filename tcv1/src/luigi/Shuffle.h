// The RANDOM button: breeds a new sound out of parts from several factory sounds, bends the knobs, then listens to it so it is never silent, never deafening
#pragma once
#include "Engine.h"
#include "Sounds.h"
namespace lui {
struct Rolled { Values v; float trim; };
inline float heard(const std::vector<float>& l, const std::vector<float>& r, int sr) {   // loudness the way the factory sounds were matched
    float best = 0; const size_t w = size_t(sr / 5); for (size_t a = 0; a + w <= l.size(); a += w / 4) { double s = 0; float x = 0, y = 0; for (size_t i = a; i < a + w; ++i) { x += (l[i] - x) * .012f; y += (r[i] - y) * .012f; const float p = l[i] - x * .55f, q = r[i] - y * .55f; s += double(p * p + q * q); } best = std::max(best, float(std::sqrt(s / double(w * 2)))); } return best;
}
inline float listen(Values v, float trim, float bpm) {
    constexpr int sr = 44100; v[volume] = 0; v[wet] = 1; Engine e; e.set(v, trim); e.prepare(sr); e.clockFrom(double(bpm), 0, false); for (int n : { 48, 55 }) e.noteOn(n, .8f);
    std::vector<float> l(size_t(sr) * 7 / 10), r(l.size()); e.render(l.data(), r.data(), int(l.size())); return heard(l, r, sr);
}
inline Values bred(Random& rng, const Values& now) {
    auto any = [&] { return valuesOf(std::min(int(sounds().size()) - 1, int(rng.unit() * float(sounds().size())))); }; auto chance = [&](float c) { return rng.unit() < c; };
    Values v = any(); const Values f = any(), s = any(); auto take = [&](const Values& from, int a, int b) { for (int i = a; i <= b; ++i) v[size_t(i)] = from[size_t(i)]; };
    if (chance(.6f)) take(f, cutoff, fkey); if (chance(.75f)) take(s, phase, room); if (chance(.35f)) take(any(), srate, span); if (chance(.5f)) take(any(), amp, drive);
    if (chance(.4f)) { const Values k = any(); if (k[klevel] > .1f) take(k, model, hum); } if (chance(.3f)) { const Values o = any(); if (o[swell] > .1f) take(o, swell, d9); } if (chance(.35f)) { const Values w = any(); if (w[level] > .1f) take(w, w1, noise); }   // a second machine joins in
    v[chord] = chance(.2f) ? float(1 + int(rng.unit() * 8.99f)) : 0; if (chance(.25f)) v[model] = float(int(rng.unit() * 6.99f)); if (chance(.25f)) v[w1] = float(int(rng.unit() * 8.99f)); if (chance(.25f)) v[w2] = float(int(rng.unit() * 8.99f)); for (int i = d1; i <= d9; ++i) if (chance(.25f)) v[size_t(i)] = float(int(rng.unit() * 8.99f)) / 8;
    for (int i = 0; i < count; ++i) {   // then every knob drifts a little, and now and then one jumps
        if (isSwitch(i) || info[i].unit == semis || info[i].unit == stops) continue; auto& x = v[size_t(i)]; const float span_ = info[i].hi - info[i].lo; const bool ratio = info[i].unit == hertz || info[i].unit == seconds || info[i].unit == lfoHz;
        if (ratio) x *= std::exp2(rng.next() * .7f); else if (std::abs(x) > .02f * span_) x += rng.next() * span_ * .09f; else if (i > perc && chance(.06f)) x = info[i].lo < 0 ? rng.next() * span_ * .2f : rng.unit() * span_ * .4f; x = std::clamp(x, info[i].lo, info[i].hi);
    }
    if (v[klevel] < .3f && v[swell] < .3f && v[level] < .3f) v[klevel] = .8f; v[aa] = std::min(v[aa], .45f); v[spitch] = std::min(v[spitch], .3f); v[noise] = std::min(v[noise], .5f); v[hum] = std::min(v[hum], .4f); if (v[level] > .1f && v[klevel] < .1f && v[swell] < .1f) v[as_] = std::max(v[as_], .1f);
    for (int i = 0; i < count; ++i) if (isHis(i)) v[size_t(i)] = now[size_t(i)]; return v;
}
inline Rolled shuffled(Random& rng, const Values& now, float bpm) {
    for (int t = 0; t < 8; ++t) { const Values v = bred(rng, now); float trim = .5f, l = 0; for (int k = 0; k < 4; ++k) { l = listen(v, trim, bpm); if (!(l > .0008f)) break; if (l > .19f && l < .28f) return { v, trim }; trim = std::clamp(trim * std::pow(.235f / l, .9f), .05f, 8.0f); } if (l > .12f && l < .3f) return { v, trim }; }
    Values v = valuesOf(0); for (int i = 0; i < count; ++i) if (isHis(i)) v[size_t(i)] = now[size_t(i)]; return { v, levelOf(0) };
}
}
