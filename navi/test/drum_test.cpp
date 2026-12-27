// Hits every drum sound soft and hard, checks it speaks, stops, and that every kit points at real sounds
#include "fast.h"
#include "../src/Drums.h"
#include <cstdio>
#include <cstring>
#include <chrono>
using namespace moon;
int main(int argc, char**) {
    int bad = 0, i = 0; const float sr = 48000;
    for (auto& k : kits()) for (auto* p : k.pads) if (drumNamed(p) < 0) { printf("kit %s: no sound called %s\n", k.name, p); ++bad; }
    for (auto& d : drumSounds()) {
        Drums e; e.prepare(sr); e.pads[0].sound = i; e.room = 0; e.punch = 0; e.grit = 0; std::vector<float> l(size_t(sr * 9)), r(l.size()); e.strike(0, .8f); e.render(l.data(), r.data(), int(l.size()));
        float pk = 0, tail = 0; double en = 0; size_t last = 0; bool fine = true; for (size_t k = 0; k < l.size(); ++k) { const float a = std::max(std::abs(l[k]), std::abs(r[k])); fine &= std::isfinite(a); pk = std::max(pk, a); if (a > .003f) last = k; if (k > l.size() - 4800) tail = std::max(tail, a); if (k < 9600) en += double(a) * a; }
        Drums q; q.prepare(sr); q.pads[0].sound = i; q.room = q.punch = q.grit = 0; std::vector<float> a(9600), b(9600); q.strike(0, .3f); q.render(a.data(), b.data(), 9600); float soft_ = 0; for (float x : a) soft_ = std::max(soft_, std::abs(x));
        const bool wrong = !fine || pk < .12f || pk > 1.6f || tail > .002f; bad += wrong; if (argc > 1 || wrong) printf("%2d %-20s peak %.2f soft %.2f rms200 %.3f length %.2fs%s\n", i, d.name, pk, soft_, std::sqrt(en / 9600), float(last) / sr, wrong ? "  <<<" : ""); ++i;
    }
    Drums e; e.prepare(sr); for (int p = 0; p < 16; ++p) e.pads[size_t(p)].sound = drumNamed(kits()[2].pads[size_t(p)]); std::vector<float> l(480), r(480); const auto t0 = std::chrono::steady_clock::now(); for (int k = 0; k < 400; ++k) { if (k % 6 == 0) for (int p = 0; p < 16; ++p) e.strike(p, .9f); e.render(l.data(), r.data(), 480); }
    const float load = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count() / 4 * 100; printf("%d drum sounds, %d kits, all pads at once %.1f%% of one core, %s\n", i, int(kits().size()), load, bad ? "PROBLEMS" : "ALL PASS"); return bad != 0;
}
