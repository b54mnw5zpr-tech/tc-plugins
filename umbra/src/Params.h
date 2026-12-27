// Every control on Umbra, in one place. Saved songs store the ids: add new ones at the end, never rename or remove.
#pragma once
#include <array>
#include <cstring>
namespace umbra {
enum P { shapeA, shapeB, tuneB, detune, blend, sub, noise, fm, cutoff, reso, envAmt, drive, attack, decay, sustain, release, snap,
         lfoRate, drift, glide, chorus, echo, echoTime, reverb, volume,
         porta, legato, bounce, bounceRate, bounceOct, chaos, fold, ring, crush, patch0, count = patch0 + 64 };
enum Unit { percent, semis, cents, hertz, seconds, bipolar, decibels, lfoHz, onoff, beats, octaves };
struct Info { const char *id, *name; float lo, hi, start, mid; Unit unit; };
constexpr Info info[patch0] = {
    { "shapeA", "Shape A", 0, 1, .66f, .5f, percent }, { "shapeB", "Shape B", 0, 1, .66f, .5f, percent },
    { "tuneB", "Tune B", -24, 24, 0, 0, semis }, { "detune", "Detune", 0, 50, 8, 15, cents }, { "blend", "Blend", 0, 1, .5f, .5f, percent },
    { "sub", "Sub", 0, 1, .2f, .5f, percent }, { "noise", "Noise", 0, 1, 0, .5f, percent }, { "fm", "FM", 0, 1, 0, .5f, percent },
    { "cutoff", "Cutoff", 40, 18000, 2000, 900, hertz }, { "reso", "Reso", 0, 1, .15f, .5f, percent }, { "envAmt", "Env", -1, 1, .3f, 0, bipolar }, { "drive", "Drive", 0, 1, .2f, .5f, percent },
    { "attack", "Attack", .001f, 6, .005f, .4f, seconds }, { "decay", "Decay", .01f, 8, .6f, .8f, seconds }, { "sustain", "Sustain", 0, 1, .6f, .5f, percent },
    { "release", "Release", .01f, 10, .3f, 1, seconds }, { "snap", "Snap", .01f, 6, .4f, .5f, seconds },
    { "lfoRate", "LFO Speed", .05f, 20, 4, 2, lfoHz }, { "drift", "Drift", 0, 1, .3f, .5f, percent }, { "glide", "Glide", .005f, 2, .08f, .2f, seconds },
    { "chorus", "Chorus", 0, 1, .2f, .5f, percent }, { "echo", "Echo", 0, 1, 0, .5f, percent }, { "echoTime", "Echo Time", .04f, 1.2f, .35f, .4f, seconds }, { "reverb", "Reverb", 0, 1, .15f, .5f, percent },
    { "volume", "Volume", -36, 12, -6, -6, decibels },
    { "porta", "Porta", 0, 1, 0, .5f, onoff }, { "legato", "Legato", 0, 1, 0, .5f, onoff }, { "bounce", "Bounce", 0, 1, 0, .5f, onoff }, { "bounceRate", "Speed", 0, 5, 3, 2.5f, beats }, { "bounceOct", "Octaves", 1, 4, 2, 2.5f, octaves },
    { "chaos", "Chaos", 0, 1, 0, .5f, percent }, { "fold", "Fold", 0, 1, 0, .5f, percent }, { "ring", "Ring", 0, 1, 0, .5f, percent }, { "crush", "Crush", 0, 1, 0, .5f, percent } };
constexpr const char* beatNames[6] = { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
constexpr float beatLengths[6] = { 1, .5f, 1 / 3.f, .25f, 1 / 6.f, .125f };
// Patch cables: 8 sources into 8 places. The first version had 4 x 5, so those 20 keep their old spots and the other 44 follow.
constexpr const char* sources[8] = { "LFO", "Env", "Random", "Touch", "Slow", "Steps", "Key", "Wheel" };
constexpr const char* dests[8] = { "Pitch", "Shape", "Filter", "FM", "Pan", "Reso", "Fold", "Level" };
constexpr int cable(int s, int d) { return patch0 + (s >= 4 ? 32 + (s - 4) * 8 + d : d >= 5 ? 20 + s * 3 + d - 5 : s * 5 + d); }
constexpr int sourceOf(int i) { i -= patch0; return i >= 32 ? 4 + (i - 32) / 8 : i >= 20 ? (i - 20) / 3 : i / 5; }
constexpr int destOf(int i) { i -= patch0; return i >= 32 ? (i - 32) % 8 : i >= 20 ? 5 + (i - 20) % 3 : i % 5; }
using Values = std::array<float, count>;
inline Values initial() { Values v {}; for (int i = 0; i < patch0; ++i) v[size_t(i)] = info[i].start; return v; }
}
