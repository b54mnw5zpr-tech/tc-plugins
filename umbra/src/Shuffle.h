// The Shuffle button: rolls every knob and cable into a new sound, then listens to it to make sure it is audible and not too loud.
#pragma once
#include "Engine.h"
namespace umbra {
struct Heard { float loud, peak; };
inline Heard listen(Values v, float level) {
    v[porta] = v[legato] = v[bounce] = 0; v[volume] = level; Engine e; e.set(v); e.prepare(44100); for (int n : { 48, 55, 60, 64 }) e.noteOn(n, .8f);
    std::array<float, 2205> l, r; Heard h { -200, 0 }; double before = 0;
    for (int k = 0; k < 36; ++k) { e.render(l.data(), r.data(), int(l.size())); double s = 0; for (size_t i = 0; i < l.size(); ++i) { s += l[i] * l[i] + r[i] * r[i]; h.peak = std::max({ h.peak, std::abs(l[i]), std::abs(r[i]) }); } if (k > 0) h.loud = std::max(h.loud, float(10 * std::log10((s + before) / double(4 * l.size()) + 1e-20))); before = s; }
    return h;
}
inline Values roll(Random& rng, const Values& now) {
    auto u = [&] { return std::min(.9999f, std::abs(rng.next())); };
    auto between = [&](float a, float b) { return a + (b - a) * u(); };
    auto ratio = [&](float a, float b) { return a * std::pow(b / a, u()); };                  // for times and speeds
    auto maybe = [&](float chance, float a, float b) { return u() < chance ? between(a, b) : 0.0f; };
    Values v = now; for (int i = patch0; i < count; ++i) v[size_t(i)] = 0;                      // Porta, Legato and Bounce stay how he has them
    v[shapeA] = u(); v[shapeB] = u(); v[blend] = u(); v[detune] = u() < .15f ? between(20, 40) : between(0, 16); v[sub] = maybe(.6f, .1f, .8f); v[noise] = maybe(.3f, .05f, .45f);
    constexpr float tunes[12] = { 0, 0, 0, 0, 12, -12, 7, 7, -5, 19, 5, 24 }; v[tuneB] = tunes[int(u() * 12)];   // B always lands on something musical
    v[fm] = maybe(.35f, .05f, .7f); v[fold] = maybe(.35f, .05f, .7f); v[ring] = maybe(.22f, .1f, .8f); v[crush] = maybe(.22f, .1f, .6f); v[drive] = between(.1f, .85f);   // thick with drive
    v[cutoff] = ratio(140, 7000); v[reso] = u() < .25f ? between(.5f, .85f) : between(0, .45f); v[envAmt] = u() < .15f ? between(-.6f, -.1f) : between(0, .8f);
    const float kind = u();   // short, long or held
    if (kind < .4f) { v[attack] = ratio(.001f, .01f); v[decay] = ratio(.15f, 2.5f); v[sustain] = maybe(.5f, .05f, .4f); v[release] = ratio(.08f, 1); }
    else if (kind < .7f) { v[attack] = ratio(.15f, 1.2f); v[decay] = ratio(.8f, 5); v[sustain] = between(.6f, 1); v[release] = ratio(.6f, 4); }
    else { v[attack] = ratio(.001f, .06f); v[decay] = ratio(.2f, 1.5f); v[sustain] = between(.5f, 1); v[release] = ratio(.05f, .6f); }
    v[snap] = ratio(.04f, 3); v[lfoRate] = ratio(.1f, 12); v[drift] = between(.1f, .8f); v[glide] = ratio(.02f, .5f); v[chaos] = maybe(.3f, .1f, 1);
    v[chorus] = maybe(.6f, .1f, .8f); v[echo] = maybe(.45f, .1f, .55f); v[echoTime] = ratio(.08f, .8f); v[reverb] = maybe(.8f, .05f, .65f); v[bounceRate] = float(int(u() * 6)); v[bounceOct] = 1 + float(int(u() * 4));
    for (int n = 1 + int(u() * 4); n > 0; --n) { const int s = int(u() * 8), d = 1 + int(u() * 7); const float a = between(.15f, d == 7 ? .6f : .75f); v[size_t(cable(s, d))] = u() < .3f ? -a : a; }
    if (u() < .3f) v[size_t(cable(0, 0))] = between(.04f, .1f);                                 // a little vibrato
    if (u() < .14f) v[size_t(cable(1, 0))] = u() < .5f ? between(.35f, .7f) : between(-.7f, -.35f);   // pew pew
    return v;
}
inline Values shuffled(Random& rng, const Values& now) {
    Values v = now;
    for (int t = 0; t < 12; ++t) {   // same loudness as the factory sounds; roll again if it's too quiet to fix
        v = roll(rng, now); const auto h = listen(v, 0); const float fix = std::min(-15.0f - h.loud, -1.5f - 20 * std::log10(h.peak + 1e-9f));
        if (std::isfinite(fix) && fix < 11.5f && h.loud + fix > -20) { v[volume] = std::max(-30.0f, fix); return v; }
    }
    return initial();
}
}
