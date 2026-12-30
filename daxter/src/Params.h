// Every control on Daxter, in one place. Saved songs store the ids: after the first release add new ones at the end, never rename or remove.
// New ones need version hint 2 or higher in Plugin.cpp (Logic's order depends on it), and adding a choice to a list moves automation written for it.
#pragma once
#include <array>
#include <stddef.h>
namespace dax {
enum P { w1, t1, s1, v1, w2, t2, f2, s2, v2, sub, noise, sync, fm, ring, players, detune, spread, mode, glide, bendr,
         ftype, cutoff, reso, fenv, fkey, bite, fa, fd, fs, fr, aa, ad, as_, ar, penv, ptime,
         lwave, lrate, lsync, lpitch, lcut, lshape, lamp, arp, amode, arate, aoct, agate, aswing, apat,
         dtype, dist, dtone, cab, crush, phaser, chorus, echo, etime, efeed, reverb, size_, bloom, pump, touch, width, rage, wet, volume, count };
enum Unit { percent, bipolar, semis, cents, hertz, seconds, lfoHz, decibels, onoff, list, whole };
inline constexpr const char* waveNames[] = { "Saw", "Pulse", "Tri", "Sine", "Glass", "Voice", "Metal", "Teeth" };
inline constexpr const char* modeNames[] = { "Poly", "Mono", "Slide" };
inline constexpr const char* filterNames[] = { "Low 24", "Low 12", "Band", "High", "Comb", "Talk" };
inline constexpr const char* lfoNames[] = { "Sine", "Fall", "Square", "Random" };
inline constexpr const char* arpNames[] = { "Up", "Down", "Up Down", "Random", "Played", "Chord" };
inline constexpr const char* beatNames[] = { "1/4", "1/8D", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
inline constexpr float beatLengths[] = { 1, .75f, .5f, 1 / 3.f, .25f, 1 / 6.f, .125f };
inline constexpr const char* patternNames[] = { "Straight", "Gallop", "Tresillo", "Offbeat", "Broken", "Leaps", "Stutter", "Machine" };
inline constexpr const char* distNames[] = { "Tube", "Fuzz", "Fold", "Octave" };
inline constexpr const char* echoNames[] = { "1/16", "1/8T", "1/8", "1/8D", "1/4", "1/4D", "1/2" };
inline constexpr float echoBeats[] = { .25f, 1 / 3.f, .5f, .75f, 1, 1.5f, 2 };
struct Info { const char *id, *name; float lo, hi, start, mid; Unit unit; const char* const* names; };
inline constexpr Info info[count] = {
    { "w1", "Osc 1 Wave", 0, 7, 0, 0, list, waveNames }, { "t1", "Osc 1 Tune", -24, 24, 0, 0, semis, nullptr }, { "s1", "Osc 1 Shape", 0, 1, 0, 0, percent, nullptr }, { "v1", "Osc 1 Level", 0, 1, .8f, 0, percent, nullptr },
    { "w2", "Osc 2 Wave", 0, 7, 0, 0, list, waveNames }, { "t2", "Osc 2 Tune", -24, 24, 0, 0, semis, nullptr }, { "f2", "Osc 2 Fine", -50, 50, 7, 0, cents, nullptr }, { "s2", "Osc 2 Shape", 0, 1, 0, 0, percent, nullptr }, { "v2", "Osc 2 Level", 0, 1, .6f, 0, percent, nullptr },
    { "sub", "Sub", 0, 1, 0, 0, percent, nullptr }, { "noise", "Noise", 0, 1, 0, 0, percent, nullptr }, { "sync", "Hard Sync", 0, 1, 0, 0, onoff, nullptr }, { "fm", "FM", 0, 1, 0, 0, percent, nullptr }, { "ring", "Ring", 0, 1, 0, 0, percent, nullptr },
    { "players", "Unison", 1, 7, 1, 0, whole, nullptr }, { "detune", "Detune", 0, 60, 10, 15, cents, nullptr }, { "spread", "Spread", 0, 1, .6f, 0, percent, nullptr }, { "mode", "Mode", 0, 2, 0, 0, list, modeNames }, { "glide", "Glide", 0, 1.5f, 0, .15f, seconds, nullptr }, { "bendr", "Bend Range", 1, 24, 2, 0, whole, nullptr },
    { "ftype", "Filter Type", 0, 5, 0, 0, list, filterNames }, { "cutoff", "Cutoff", 30, 18000, 3000, 900, hertz, nullptr }, { "reso", "Resonance", 0, 1, .15f, 0, percent, nullptr }, { "fenv", "Filter Env", -1, 1, 0, 0, bipolar, nullptr }, { "fkey", "Key Follow", 0, 1, .4f, 0, percent, nullptr }, { "bite", "Bite", 0, 1, .15f, 0, percent, nullptr },
    { "fa", "Filter Attack", .001f, 5, .002f, .3f, seconds, nullptr }, { "fd", "Filter Decay", .01f, 6, .4f, .6f, seconds, nullptr }, { "fs", "Filter Sustain", 0, 1, .2f, 0, percent, nullptr }, { "fr", "Filter Release", .01f, 6, .3f, .6f, seconds, nullptr },
    { "aa", "Attack", .001f, 5, .003f, .3f, seconds, nullptr }, { "ad", "Decay", .01f, 6, .5f, .6f, seconds, nullptr }, { "as", "Sustain", 0, 1, .8f, 0, percent, nullptr }, { "ar", "Release", .01f, 6, .15f, .6f, seconds, nullptr },
    { "penv", "Pitch Env", -36, 36, 0, 0, semis, nullptr }, { "ptime", "Pitch Time", .005f, 2, .06f, .15f, seconds, nullptr },
    { "lwave", "LFO Wave", 0, 3, 0, 0, list, lfoNames }, { "lrate", "LFO Rate", .05f, 24, 5, 3, lfoHz, nullptr }, { "lsync", "LFO To Beat", 0, 1, 0, 0, onoff, nullptr }, { "lpitch", "LFO Pitch", 0, 1, 0, 0, percent, nullptr }, { "lcut", "LFO Filter", 0, 1, 0, 0, percent, nullptr }, { "lshape", "LFO Shape", 0, 1, 0, 0, percent, nullptr }, { "lamp", "LFO Level", 0, 1, 0, 0, percent, nullptr },
    { "arp", "Arp", 0, 1, 0, 0, onoff, nullptr }, { "amode", "Arp Order", 0, 5, 0, 0, list, arpNames }, { "arate", "Arp Speed", 0, 6, 4, 0, list, beatNames }, { "aoct", "Arp Octaves", 1, 4, 2, 0, whole, nullptr }, { "agate", "Arp Gate", .05f, 1, .6f, 0, percent, nullptr }, { "aswing", "Arp Swing", 0, 1, 0, 0, percent, nullptr }, { "apat", "Arp Pattern", 0, 7, 0, 0, list, patternNames },
    { "dtype", "Destroy Type", 0, 3, 0, 0, list, distNames }, { "dist", "Destroy", 0, 1, 0, 0, percent, nullptr }, { "dtone", "Destroy Tone", 0, 1, .7f, 0, percent, nullptr }, { "cab", "Amp", 0, 1, 0, 0, percent, nullptr }, { "crush", "Crush", 0, 1, 0, 0, percent, nullptr },
    { "phaser", "Phaser", 0, 1, 0, 0, percent, nullptr }, { "chorus", "Chorus", 0, 1, 0, 0, percent, nullptr }, { "echo", "Echo", 0, 1, 0, 0, percent, nullptr }, { "etime", "Echo Time", 0, 6, 3, 0, list, echoNames }, { "efeed", "Echo Repeats", 0, 1, .4f, 0, percent, nullptr }, { "reverb", "Reverb", 0, 1, .1f, 0, percent, nullptr }, { "size", "Reverb Size", .3f, 9, 2, 2.5f, seconds, nullptr }, { "bloom", "Bloom", 0, 1, 0, 0, percent, nullptr }, { "pump", "Pump", 0, 1, 0, 0, percent, nullptr },
    { "touch", "Touch", 0, 1, .5f, 0, percent, nullptr }, { "width", "Width", 0, 2, 1, 0, percent, nullptr }, { "rage", "RAGE", 0, 1, 0, 0, percent, nullptr }, { "wet", "Dry / Wet", 0, 2, 1, 0, percent, nullptr }, { "volume", "Volume", -48, 6, -6, -9, decibels, nullptr } };
constexpr bool isSwitch(int i) { return info[i].unit == list || info[i].unit == onoff || info[i].unit == whole; }
constexpr bool isHis(int i) { return i == wet || i == volume || i == bendr; }   // stays where he put it when the sound changes. RAGE doesn't: he wants it back at its default on every new sound
using Values = std::array<float, size_t(count)>;
inline Values initial() { Values v {}; for (int i = 0; i < count; ++i) v[size_t(i)] = info[i].start; return v; }
}
