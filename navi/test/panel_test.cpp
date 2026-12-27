// The panel against every sound: untouched it changes nothing, and turned to its limits nothing breaks
#include "fast.h"
#include "../src/Synth.h"
#include "../src/Panel.h"
#include <cstdio>
using namespace moon;
static std::vector<float> play(const Instrument& i, float wetness = 1, int n = 16000) { Synth s; s.prepare(48000); s.chooseNow(i); s.wet = wetness; std::vector<float> l(static_cast<size_t>(n)), r(l.size()); const int m = (i.low + i.high) / 2; s.noteOn(m, .8f); s.render(l.data(), r.data(), n * 3 / 4); s.noteOff(m); s.render(l.data() + n * 3 / 4, r.data() + n * 3 / 4, n / 4); return l; }
int main(int argc, char** argv) {
    int bad = 0, idx = 0, heard[panelCount] {}, able[panelCount] {}; const int part = argc > 1 ? atoi(argv[1]) : 0, parts = argc > 2 ? atoi(argv[2]) : 1;
    for (auto& i : sounds()) {
        if (idx++ % parts != part) continue;
        const Panel b = panelOf(i); Instrument out; turned(i, b, b, out); const auto x = play(i), y = play(out); for (size_t k = 0; k < x.size(); ++k) if (std::abs(x[k] - y[k]) > 1e-4f) { printf("%s changes with the panel untouched\n", i.name); ++bad; break; }
        for (int c = 0; c < rsize; ++c) for (int e = 0; e < 2; ++e) {
            Panel v = b; const auto j = size_t(c); v[j] = e ? info[c].hi : info[c].lo; if (std::abs(v[j] - b[j]) < .02f * (info[c].hi - info[c].lo)) continue; turned(i, b, v, out); const auto z = play(out); float pk = 0; double d = 0, t = 1e-9; bool fine = true;
            for (size_t k = 0; k < z.size(); ++k) { fine &= std::isfinite(z[k]); pk = std::max(pk, std::abs(z[k])); d += std::pow(double(z[k] - x[k]), 2); t += double(x[k]) * x[k]; }
            if (!fine || pk > 1.6f) { printf("%s: %s at %s gives %.2f\n", i.name, info[c].name, e ? "max" : "min", pk); ++bad; } if (awake(c, i)) { ++able[c]; heard[c] += std::sqrt(d / t) > .01; } else if (d / t > 1e-6 && !(c == as)) { printf("%s: %s moves but shows as asleep\n", i.name, info[c].name); ++bad; }
        }
        const auto dry = play(i, 0); Instrument none = i; none.echo = none.plate = 0; const auto z = play(none); for (size_t k = 0; k < z.size(); ++k) if (std::abs(z[k] - dry[k]) > 1e-4f) { printf("%s is not fully dry at zero\n", i.name); ++bad; break; }
    }
    for (int c = 0; c < rsize; ++c) if (able[c] && heard[c] * 5 < able[c]) printf("note: %s is audible on only %d of %d tries\n", info[c].name, heard[c], able[c]);
    printf("%s\n", bad ? "PROBLEMS" : "ALL PASS"); return bad != 0;
}
