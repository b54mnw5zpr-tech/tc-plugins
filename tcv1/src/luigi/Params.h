// Every control on Luigi, in one place. Saved songs store the ids: after the first release add new ones at the end, never rename or remove.
// New ones need version hint 2 or higher, and adding a choice to a list moves automation written for it.
#pragma once
#include <array>
#include <stddef.h>
namespace lui {
enum P { model, klevel, bark, bell, knock, decay, angle, hum, swell, click, perc, d1, d2, d3, d4, d5, d6, d7, d8, d9, amp, wah, spin, fast, solo, drive,
         w1, w2, level, mix, tune, detune, sub, noise, cutoff, res, fenv, fkey, touch, glide, bend, players, width, fa, fd, fs, fr, aa, ad, as_, ar,
         srate, spitch, sfilt, span, chord, lag, drift, phase, chorus, trem, echo, time_, tape, spring, room, wet, volume, count };
enum Unit { percent, bipolar, semis, cents, hertz, seconds, lfoHz, decibels, onoff, list, whole, stops };
inline constexpr const char* modelNames[] = { "Tine", "Reed", "Clav", "Upright", "Vibes", "Kalimba", "Guitar" };
inline constexpr const char* waveNames[] = { "Saw", "Pulse", "Triangle", "Sine", "Moving Pulse", "Strings", "Ahh Choir", "Ooh Choir", "Horns" };
inline constexpr const char* chordNames[] = { "Off", "Minor 9", "Major 9", "Thirteen", "Minor 11", "Nine Sus", "Sharp 9", "Six Nine", "Diminished", "Sunday" };
inline constexpr const char* timeNames[] = { "1/16", "1/8T", "1/8", "1/8D", "1/4", "1/4D", "1/2" };
inline constexpr float timeBeats[] = { .25f, 1 / 3.f, .5f, .75f, 1, 1.5f, 2 };
inline constexpr int chordNotes[][5] = { { 0, 99, 99, 99, 99 }, { 0, 3, 7, 10, 14 }, { 0, 4, 7, 11, 14 }, { 0, 4, 10, 14, 21 }, { 0, 3, 10, 14, 17 }, { 0, 5, 7, 10, 14 }, { 0, 4, 10, 15, 99 }, { 0, 4, 9, 14, 99 }, { 0, 3, 6, 9, 99 }, { -12, 0, 4, 7, 12 } };
struct Info { const char *id, *name; float lo, hi, start, mid; Unit unit; const char* const* names; };
#define PCT(id, name, start) { id, name, 0, 1, start, 0, percent, nullptr }
inline constexpr Info info[count] = {
    { "model", "Keys Model", 0, 6, 0, 0, list, modelNames }, PCT("klevel", "Keys Level", 0), PCT("bark", "Bark", .4f), PCT("bell", "Bell", .4f), PCT("knock", "Knock", .2f), PCT("decay", "Keys Decay", .5f), PCT("angle", "Pickup Angle", .4f), PCT("hum", "Hum", 0),
    PCT("swell", "Organ Swell", 0), PCT("click", "Organ Click", .3f), PCT("perc", "Organ Percussion", 0),
    { "d1", "Drawbar 16", 0, 1, 1, 0, stops, nullptr }, { "d2", "Drawbar 5 1/3", 0, 1, 1, 0, stops, nullptr }, { "d3", "Drawbar 8", 0, 1, 1, 0, stops, nullptr }, { "d4", "Drawbar 4", 0, 1, 0, 0, stops, nullptr }, { "d5", "Drawbar 2 2/3", 0, 1, 0, 0, stops, nullptr }, { "d6", "Drawbar 2", 0, 1, 0, 0, stops, nullptr }, { "d7", "Drawbar 1 3/5", 0, 1, 0, 0, stops, nullptr }, { "d8", "Drawbar 1 1/3", 0, 1, 0, 0, stops, nullptr }, { "d9", "Drawbar 1", 0, 1, 0, 0, stops, nullptr },
    { "amp", "Tube Amp", 0, 1, 0, 0, onoff, nullptr }, { "wah", "Touch Wah", 0, 1, 0, 0, onoff, nullptr }, { "spin", "Spinning Speaker", 0, 1, 0, 0, onoff, nullptr }, { "fast", "Spin Fast", 0, 1, 0, 0, onoff, nullptr }, { "solo", "Solo", 0, 1, 0, 0, onoff, nullptr }, PCT("drive", "Drive", .1f),
    { "w1", "Wave 1", 0, 8, 0, 0, list, waveNames }, { "w2", "Wave 2", 0, 8, 0, 0, list, waveNames }, PCT("level", "Oscillators", 0), PCT("mix", "Osc Mix", .5f), { "tune", "Osc 2 Tune", -24, 24, 0, 0, semis, nullptr }, { "detune", "Detune", 0, 60, 8, 14, cents, nullptr }, PCT("sub", "Sub", 0), PCT("noise", "Noise", 0),
    { "cutoff", "Cutoff", 30, 18000, 9000, 1100, hertz, nullptr }, PCT("res", "Resonance", .05f), { "fenv", "Filter Env", -1, 1, 0, 0, bipolar, nullptr }, PCT("fkey", "Key Follow", .4f), PCT("touch", "Touch", .6f), { "glide", "Glide", 0, 1.5f, 0, .15f, seconds, nullptr }, { "bend", "Bend Range", 1, 24, 2, 0, whole, nullptr }, { "players", "Players", 1, 7, 1, 0, whole, nullptr }, { "width", "Width", 0, 2, 1, 0, percent, nullptr },
    { "fa", "Filter Attack", .001f, 5, .002f, .3f, seconds, nullptr }, { "fd", "Filter Decay", .01f, 6, .4f, .6f, seconds, nullptr }, PCT("fs", "Filter Sustain", .3f), { "fr", "Filter Release", .01f, 6, .3f, .6f, seconds, nullptr },
    { "aa", "Attack", .001f, 5, .002f, .3f, seconds, nullptr }, { "ad", "Decay", .01f, 8, 2, .8f, seconds, nullptr }, PCT("as", "Sustain", 1), { "ar", "Release", .01f, 6, .14f, .5f, seconds, nullptr },
    { "srate", "Sway Rate", .05f, 12, 1.2f, 1.6f, lfoHz, nullptr }, PCT("spitch", "Sway Pitch", 0), PCT("sfilt", "Sway Filter", 0), PCT("span", "Sway Pan", 0), { "chord", "Chord", 0, 9, 0, 0, list, chordNames }, PCT("lag", "Lag", 0), PCT("drift", "Drift", .12f),
    PCT("phase", "Phase", 0), PCT("chorus", "Chorus", 0), PCT("trem", "Tremolo", 0), PCT("echo", "Echo", 0), { "time", "Echo Time", 0, 6, 3, 0, list, timeNames }, PCT("tape", "Tape", .1f), PCT("spring", "Spring", 0), PCT("room", "Room", .15f), { "wet", "Dry / Wet", 0, 2, 1, 0, percent, nullptr }, { "volume", "Volume", -48, 6, -6, -9, decibels, nullptr } };
#undef PCT
constexpr bool isSwitch(int i) { return info[i].unit == list || info[i].unit == onoff || info[i].unit == whole; }
constexpr bool isHis(int i) { return i == wet || i == volume || i == bend; }   // stays where he put it when the sound changes
using Values = std::array<float, size_t(count)>;
inline Values initial() { Values v {}; for (int i = 0; i < count; ++i) v[size_t(i)] = info[i].start; return v; }
}
