// Plays every sound and measures it: loud enough, not clipping, in tune, dies away, cheap. "levels part parts" measures them, numbered; test/luigi_levels.sh writes src/luigi/Levels.h, "list" prints all
#include "fast.h"
#include "../src/luigi/Engine.h"
#include "../src/luigi/Sounds.h"
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
using namespace lui; constexpr int sr = 44100;
struct Out { std::vector<float> l, r; };
static Out play(Values v, float trim, std::vector<int> notes, float held, float total, float vel = .8f) { Engine e; e.set(v, trim); e.prepare(sr); e.clockFrom(120, 0, false); for (int n : notes) e.noteOn(n, vel); Out o; o.l.resize(size_t(total * sr)); o.r = o.l; const int h = int(held * sr); e.render(o.l.data(), o.r.data(), h); for (int n : notes) e.noteOff(n); e.render(o.l.data() + h, o.r.data() + h, int(o.l.size()) - h); return o; }
static float peak(const Out& o) { float p = 0; for (size_t i = 0; i < o.l.size(); ++i) p = std::max({ p, std::abs(o.l[i]), std::abs(o.r[i]) }); return p; }
static float loud(const Out& o) { float best = 0; const size_t w = sr / 5; for (size_t a = 0; a + w <= o.l.size(); a += w / 4) { double s = 0; float x = 0, y = 0; for (size_t i = a; i < a + w; ++i) { x += (o.l[i] - x) * .012f; y += (o.r[i] - y) * .012f; const float p = o.l[i] - x * .55f, q = o.r[i] - y * .55f; s += p * p + q * q; } best = std::max(best, float(std::sqrt(s / double(w * 2)))); } return best; }
static float apart(const Out& o, float f0) {   // how far the note is from where it should be: phase drift of its first overtones
    float best = 1e9f; for (int h : { 1, 2, 3 }) { const float f = f0 * float(h); std::vector<double> ph; double was = 0; const int hop = 2048, w = 4096; for (int a = sr / 4; a + w < sr * 5 / 4; a += hop) { double c = 0, s = 0; for (int i = 0; i < w; ++i) { const double t = 6.283185307179586 * double(f) * double(a + i) / sr, win = .5 - .5 * std::cos(6.283185307 * i / w), x = o.l[size_t(a + i)] + o.r[size_t(a + i)]; c += x * win * std::cos(t); s += x * win * std::sin(t); } double p = std::atan2(-s, c); if (!ph.empty()) { while (p - was > 3.14159265) p -= 6.28318531; while (p - was < -3.14159265) p += 6.28318531; } was = p; ph.push_back(p); } const double hz_ = (ph.back() - ph.front()) / 6.283185307 / (double(hop) * double(ph.size() - 1) / sr); const float c = float(1200 * std::log2(1 + hz_ / double(f))); if (std::abs(c) < std::abs(best)) best = c; } return best;
}
int main(int argc, char** argv) {
    const bool levels_ = argc > 1 && !std::strcmp(argv[1], "levels"), list = argc > 1 && !std::strcmp(argv[1], "list"); bool ok = true; float slow = 0; int i = 0, done = 0; const int part = argc > 2 ? std::atoi(argv[argc - 2]) : 0, parts = argc > 2 ? std::max(1, std::atoi(argv[argc - 1])) : 1; std::set<std::string> names;
    for (auto& s : sounds()) {
        auto v = valuesOf(i); v[volume] = 0; const int mid = (s.low + s.high) / 2; const std::vector<int> one { mid }, chord { mid, mid + 3, mid + 7, mid + 10 }; const bool bass = s.high < 60;
        if (levels_) { if (i % parts != part) { ++i; continue; } float t = 1; for (int k = 0; k < 7; ++k) { const auto o = play(v, t, bass ? one : std::vector<int> { mid, mid + 7 }, 1.6f, 2); t = std::clamp(t * std::pow(.235f / std::max(1e-5f, loud(o)), .9f), .05f, 8.0f); } printf("%d %.3ff\n", i, double(t)); ++i; continue; }
        if (!names.insert(s.name).second) { printf("%s is there twice\n", s.name); ok = false; } if (i % parts != part) { ++i; continue; } ++done;
        const float t = levelOf(i); const float most_ = std::getenv("CI") ? 60.0f : 25.0f; float cpu = 1e9f; Out c; for (int go = 0; go < 6 && cpu > most_; ++go) { const auto a = std::clock(); c = play(v, t, chord, 2, 3); cpu = std::min(cpu, float(std::clock() - a) * 1000 / float(CLOCKS_PER_SEC) / 30); } slow = std::max(slow, cpu);   // its own work only, and a second look before blaming it: the test Macs are shared
        const auto o = play(v, t, one, 1.5f, 24); const float p = peak(o), pc = peak(c), l = loud(o); float tail = 0; for (size_t k = o.l.size() - sr / 2; k < o.l.size(); ++k) tail = std::max(tail, std::abs(o.l[k]));
        auto w = v; for (int k : { int(spitch), int(sfilt), int(span), int(detune), int(room), int(spring), int(echo), int(chorus), int(phase), int(glide), int(noise), int(trem), int(tape), int(drift), int(lui::chord), int(spin), int(wah), int(bell), int(knock), int(hum) }) w[size_t(k)] = 0; w[ad] = 3; w[as_] = 1; w[players] = 1; const float off = apart(play(w, t, one, 1.4f, 1.5f), hz(float(mid)));
        std::string why; if (std::strlen(s.name) > 26) why += " LONG NAME"; if (p < .12f) why += " QUIET"; if (p > 1.6f || pc > 1.7f || !std::isfinite(p + pc)) why += " HOT"; if (l < .1f || l > .42f) why += " UNEVEN"; if (tail > .003f) why += " RINGS ON"; if (cpu > most_) why += " SLOW"; if (std::abs(off) > 14) why += " OUT OF TUNE";
        for (auto& [k, x] : s.set) if (k < 0 || k >= count || x < info[k].lo || x > info[k].hi) why += std::string(" RANGE ") + info[k].id;
        if (list || !why.empty()) printf("%3d %-24s %-16s note %d peak %.2f loud %.3f tail %.4f %+6.1f cents chord %.2f cpu %.1f%%%s\n", i, s.name, s.group, mid, double(p), double(l), double(tail), double(off), double(pc), double(cpu), why.c_str()); ok &= why.empty(); ++i;
    }
    if (levels_) return 0;
    printf("%d sounds, slowest chord %.1f%% of one core, %s\n", done, double(slow), ok ? "ALL PASS" : "PROBLEMS"); return ok ? 0 : 1;
}
