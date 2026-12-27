// The panel: every control, what it reads for a given sound, and what moving it does to that sound.
// A control left where the sound put it changes nothing at all.
#pragma once
#include "Sounds.h"
#include "Drums.h"
namespace moon {
enum Unit { percent, hertz, slowHz, seconds, semis, cents, octs, people, db, onoff, wave, ftype, steps };
enum Id { lfoRate, lfoDepth, lfoDelay, lfoCut, wave1, pw, pwm, wave2, range2, fine2, mix2, xmod, sync_, sub, noise, air, hpf, type_, cutoff, res, fenv, fkey, players, detune, width, glide, mono, fa, fd, fs, fr, aa, ad, as, ar, drive, wah, cab, chorus, trem, echo, time_, plate, size_, touch, rsize, punch, grit, wet, volume, panelCount };
struct Info { const char* id; const char* name; float lo, hi, mid, start; Unit unit; };
inline constexpr Info info[panelCount] {
    { "lfoRate", "LFO Rate", .1f, 12, 4, 5.4f, slowHz }, { "lfoDepth", "Vibrato", 0, 100, 20, 0, cents }, { "lfoDelay", "Vibrato Delay", 0, 2, .5f, .25f, seconds }, { "lfoCut", "LFO To Filter", 0, 1, .3f, 0, percent },
    { "wave1", "VCO-1 Wave", 0, 3, 0, 0, wave }, { "pw", "Pulse Width", .05f, .95f, .5f, .5f, percent }, { "pwm", "Pulse Width Movement", 0, 1, .4f, 0, percent },
    { "wave2", "VCO-2 Wave", 0, 3, 0, 0, wave }, { "range2", "VCO-2 Range", -24, 24, 0, 0, semis }, { "fine2", "VCO-2 Fine Tune", -50, 50, 0, 0, cents }, { "mix2", "VCO Mix", 0, 1, .5f, 0, percent }, { "xmod", "Cross Mod", 0, 1, .2f, 0, percent }, { "sync", "Sync", 0, 1, 0, 0, onoff },
    { "sub", "Sub Oscillator", 0, 1, .4f, 0, percent }, { "noise", "Noise", 0, 1, .3f, 0, percent }, { "air", "Air / Breath", 0, 1, .3f, 0, percent },
    { "hpf", "Low Cut", 20, 2000, 200, 20, hertz }, { "ftype", "Filter Type", 0, 3, 0, 0, ftype }, { "cutoff", "Cutoff", 40, 16000, 1000, 2000, hertz }, { "res", "Resonance", 0, 1, .5f, .1f, percent }, { "fenv", "Filter Envelope", -4, 6, 1, 0, octs }, { "fkey", "Keyboard Follow", 0, 1, .5f, .5f, percent },
    { "players", "Players", 1, 7, 0, 1, people }, { "detune", "Detune", 0, 50, 12, 6, cents }, { "width", "Stereo Spread", 0, 1, .5f, 0, percent }, { "glide", "Glide", 0, 1, .15f, 0, seconds }, { "mono", "Mono", 0, 1, 0, 0, onoff },
    { "fa", "Filter Attack", .001f, 4, .15f, .002f, seconds }, { "fd", "Filter Decay", .02f, 6, .5f, .3f, seconds }, { "fs", "Filter Sustain", 0, 1, .5f, 0, percent }, { "fr", "Filter Release", .01f, 6, .5f, .3f, seconds },
    { "aa", "Attack", .0003f, 4, .1f, .003f, seconds }, { "ad", "Decay", .02f, 12, 1, .5f, seconds }, { "as", "Sustain", 0, 1, .5f, 1, percent }, { "ar", "Release", .01f, 6, .4f, .2f, seconds },
    { "drive", "Drive", 0, 1, .3f, 0, percent }, { "wah", "Auto Wah", 0, 1, .5f, 0, percent }, { "cab", "Amp Speaker", 0, 1, .5f, 0, percent }, { "chorus", "Chorus", 0, 1, .5f, 0, percent }, { "trem", "Tremolo", 0, 1, .4f, 0, percent }, { "echo", "Echo", 0, 1, .25f, 0, percent }, { "time", "Echo Time", .04f, 1.2f, .3f, .25f, seconds }, { "plate", "Plate Reverb", 0, 1, .2f, .05f, percent }, { "size", "Reverb Length", .3f, 6, 1.8f, 1.8f, seconds }, { "touch", "Touch", 0, 1, .5f, .5f, percent },
    { "rsize", "Room Size", 0, 1, .5f, .5f, percent }, { "punch", "Punch", 0, 1, .4f, .35f, percent }, { "grit", "Grit", 0, 1, .3f, .15f, percent },
    { "wet", "Dry / Wet", 0, 1, .5f, .5f, percent }, { "volume", "Volume", -36, 6, -9, 0, db } };
inline int panelId(const char* id) { for (int i = 0; i < panelCount; ++i) if (std::string(info[i].id) == id) return i; return -1; }
using Panel = std::array<float, panelCount>;
inline bool isDrumControl(int i) { return i >= rsize && i <= grit; }
inline bool isHis(int i) { return i == wet || i == volume; }                                        // his own taste: picking another sound leaves these where he set them
inline const Layer& mainLayer(const Instrument& n) { for (auto& l : n.layers) if (l.kind == Circuit) return l; return n.layers[0]; }
inline bool awake(int i, const Instrument& n) {   // does this control do anything on this sound?
    const bool osc = mainLayer(n).kind == Circuit; bool sings = false; for (auto& l : n.layers) sings |= l.kind == Circuit || l.kind == Fm;
    if (i >= lfoCut && i <= air) return osc;
    if (i == type_ || (i >= res && i <= width) || (i >= fa && i <= fr)) return osc;
    if (i <= lfoDelay || i == as) return sings;
    return true;
}
inline Panel panelOf(const Instrument& n) {
    Panel p; for (size_t i = 0; i < panelCount; ++i) p[i] = info[i].start; const auto& m = mainLayer(n); const auto& f = n.layers[0];
    p[lfoRate] = m.vibRate; p[lfoDepth] = m.vib; p[lfoDelay] = m.vibLate; p[lfoCut] = m.vibCut; p[xmod] = m.cross; p[air] = m.breath; p[cab] = f.speaker; p[trem] = n.pan; p[wave1] = float(m.w1); p[pw] = m.pw; p[pwm] = m.pwm; p[wave2] = float(m.w2); p[range2] = m.semi2; p[fine2] = m.cents2; p[mix2] = m.mix2; p[sync_] = m.sync; p[sub] = m.sub; p[noise] = m.noise;
    p[hpf] = f.hp; p[type_] = float(m.filter); p[cutoff] = m.kind == Circuit ? m.cut : m.kind == Fm ? 2000 : m.bright; p[res] = m.res; p[fenv] = m.env; p[fkey] = m.key; p[players] = float(m.players); p[detune] = m.spread; p[width] = m.wide; p[glide] = n.glide; p[mono] = n.mono;
    p[fa] = m.fa; p[fd] = m.fd; p[fs] = m.fs; p[fr] = m.fr; p[aa] = f.a; p[ad] = f.kind == Struck || f.kind == Plucked ? f.ring : f.d; p[as] = m.s; p[ar] = f.r; p[drive] = f.drive; p[wah] = f.wah; p[chorus] = n.chorus; p[echo] = n.echo; p[time_] = n.echoTime; p[plate] = n.plate; p[size_] = n.plateTime; p[touch] = f.feel;
    for (size_t i = 0; i < panelCount; ++i) p[i] = std::clamp(p[i], info[i].lo, info[i].hi); return p;
}
// The sound with the panel moved from b (where the sound put it) to v (where it is now). Layers keep their relationship to each other.
inline void turned(const Instrument& base, const Panel& b, const Panel& v, Instrument& out) {
    out = base; auto by = [&](int i) { return v[size_t(i)] - b[size_t(i)]; }; auto times = [&](int i) { return v[size_t(i)] / std::max(1e-4f, b[size_t(i)]); }; auto moved = [&](int i) { return std::abs(by(i)) > 1e-4f * (info[i].hi - info[i].lo) * .5f; }; auto pick = [&](int i) { return int(std::lround(v[size_t(i)])); }; auto add = [&](float x, int i) { return x > 1 ? x * times(i) : std::clamp(x + by(i), 0.0f, 1.0f); };   // a sound hotter than the knob's top keeps its heat, and the knob still sweeps it down to nothing
    const float bright = moved(cutoff) ? times(cutoff) : 1;
    for (auto& l : out.layers) {
        if (moved(lfoRate)) l.vibRate *= times(lfoRate); l.vib = std::max(0.0f, l.vib + by(lfoDepth)); l.vibLate = std::max(0.0f, l.vibLate + by(lfoDelay));
        if (moved(hpf)) l.hp = std::clamp(l.hp * times(hpf), 20.0f, 4000.0f); l.drive = add(l.drive, drive); l.wah = add(l.wah, wah); l.speaker = add(l.speaker, cab); l.feel = add(l.feel, touch);
        if (moved(aa)) l.a = std::max(.0003f, l.a + by(aa)); if (moved(ar)) l.r = std::max(.005f, l.r * times(ar)); l.s = add(l.s, as);
        if (moved(ad)) { l.d = std::clamp(l.d * times(ad), .01f, 30.0f); l.ring = std::clamp(l.ring * times(ad), .02f, 30.0f); if (l.kind == Fm) for (auto& o : l.op) o.decay = std::clamp(o.decay * times(ad), .01f, 30.0f); }
        l.bright = std::clamp(l.bright * bright, 60.0f, 18000.0f); if (l.kind == Fm) for (int i = l.wiring == 1 ? 1 : l.wiring == 3 ? 3 : 1; i < 4; i += l.wiring == 1 ? 2 : 1) l.op[i].level = std::min(2.5f, l.op[i].level * std::pow(bright, .6f));
        if (l.kind != Circuit) continue;
        if (pick(wave1) != int(b[wave1])) l.w1 = pick(wave1); if (pick(wave2) != int(b[wave2])) l.w2 = pick(wave2); if (pick(type_) != int(b[type_])) l.filter = pick(type_); if ((v[sync_] > .5f) != (b[sync_] > .5f)) l.sync = v[sync_] > .5f;
        l.pw = std::clamp(l.pw + by(pw), .05f, .95f); l.pwm = add(l.pwm, pwm); l.semi2 += float(std::lround(by(range2))); l.cents2 += by(fine2); l.mix2 = add(l.mix2, mix2); l.sub = add(l.sub, sub); l.noise = add(l.noise, noise); l.vibCut = add(l.vibCut, lfoCut); if (moved(xmod)) l.cross = add(l.cross, xmod); if (moved(air)) l.breath = add(l.breath, air);
        l.cut = std::clamp(l.cut * bright, 25.0f, 18000.0f); l.res = add(l.res, res); l.env += by(fenv); l.key = add(l.key, fkey);
        if (pick(players) != int(b[players])) l.players = std::clamp(l.players + pick(players) - int(b[players]), 1, 7); l.spread = std::max(0.0f, l.spread + by(detune)); l.wide = add(l.wide, width);
        if (moved(fa)) l.fa = std::max(.001f, l.fa + by(fa)); if (moved(fd)) l.fd = std::max(.01f, l.fd * times(fd)); l.fs = add(l.fs, fs); if (moved(fr)) l.fr = std::max(.01f, l.fr * times(fr));
    }
    out.glide = std::max(0.0f, out.glide + by(glide)); if ((v[mono] > .5f) != (b[mono] > .5f)) out.mono = v[mono] > .5f;
    out.chorus = add(out.chorus, chorus); out.pan = add(out.pan, trem); out.echo = add(out.echo, echo); out.echoTime = v[time_]; out.plate = add(out.plate, plate); out.plateTime = v[size_];
}
enum PadId { pSound, pTune, pDecay, pTone, pLevel, pPan, padCount };
struct PadInfo { const char* id; const char* name; float lo, hi, mid, start; Unit unit; };
inline constexpr PadInfo padInfo[padCount] { { "sound", "Sound", 0, 127, 0, 0, steps }, { "tune", "Tune", -24, 24, 0, 0, semis }, { "decay", "Decay", .1f, 4, 1, 1, percent }, { "tone", "Tone", -1, 1, 0, 0, percent }, { "level", "Level", 0, 2, 1, 1, percent }, { "pan", "Pan", -1, 1, 0, 0, percent } };
}
