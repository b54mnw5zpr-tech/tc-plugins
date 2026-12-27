// Presses RANDOM many times: every result must be heard, stay in range, never blow up, be different, and leave his own knobs alone
#include "fast.h"
#include "../src/Shuffle.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace dax;
int main(int argc, char** argv) {
    const int part = argc > 1 ? std::atoi(argv[1]) : 0; Random rng; rng.s = 991u + unsigned(part) * 7919u; Values now = initial(); now[wet] = .3f; now[volume] = -9; now[rage] = .4f; now[bendr] = 12; int bad = 0, fell = 0; double slow = 0, all = 0; Values was {}; const int total = 60;
    for (int k = 0; k < total; ++k) {
        const auto t0 = std::chrono::steady_clock::now(); const auto s = shuffled(rng, now, 120); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); slow = std::max(slow, ms); all += ms; auto no = [&](const char* w, double x) { ++bad; printf("roll %d: %s %f\n", k, w, x); };
        for (int i = 0; i < count; ++i) { const float x = s.v[size_t(i)]; if (!(x >= info[i].lo && x <= info[i].hi)) no(info[i].id, double(x)); if (isSwitch(i) && x != std::round(x)) no("half a switch", i); if (isHis(i) && x != now[size_t(i)]) no("moved his knob", i); }
        const float l = listen(s.v, s.trim, 120); if (l < .11f || l > .31f) no("loudness", double(l)); if (s.v == was) no("same twice", 0); was = s.v; fell += s.trim == levelOf(0) && s.v[cutoff] == valuesOf(0)[cutoff];
        Engine e; auto v = s.v; v[rage] = 1; v[wet] = 2; e.set(v, s.trim); e.prepare(48000); for (int n : { 36, 48, 60, 64, 67, 96 }) e.noteOn(n, 1); std::vector<float> L(48000), R(48000); e.render(L.data(), R.data(), 48000); float pk = 0; for (float x : L) pk = std::max(pk, std::abs(x)); if (!(pk < 4)) no("too hot", double(pk)); for (int n : { 36, 48, 60, 64, 67, 96 }) e.noteOff(n); for (int z = 0; z < 20 && !e.silent(); ++z) e.render(L.data(), R.data(), 48000); if (!e.silent()) no("never stops", 0);
    }
    printf("%d rolls, average %.0f ms, slowest %.0f ms, fell back %d, %s\n", total, all / total, slow, fell, bad ? "PROBLEMS" : "ALL PASS"); return bad != 0;
}
