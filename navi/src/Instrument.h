// What an instrument is made of: up to three layers, each one a different way of making sound
#pragma once
#include "Dsp.h"
#include <string>
namespace moon {
enum Kind { Circuit, Fm, Struck, Plucked };                    // synth circuit, FM, things you hit, things you pluck
enum Wave { Saw, Pulse, Tri, Sine };
enum Filter { Low24, Low12, Band12, High12 };
enum Body { NoBody, Fiddle, Cello, Trumpet, Bone, Horn, Sax, BigSax, Wood, Ooh, Aah, Ehh, Speaker, Pickup, Board, Tape };
enum Modes { PianoWire, Tine, Reed, Bar, Bell, Tube, Glass, Stage };   // Stage: a tine swinging past a real pickup, set by measuring a 1977 stage piano
struct Op { float ratio = 1, level = 0, decay = 1, keep = 0; };
struct Layer {
    Kind kind = Circuit; float gain = 1, semi = 0, pan = 0, late = 0, feel = .5f;               // feel: how much harder playing opens it up
    // circuit
    int w1 = Saw, w2 = Saw; float semi2 = 0, cents2 = 0, mix2 = 0, sub = 0, noise = 0, pw = .5f, pwm = 0, pwmRate = .6f; bool sync = false; float cross = 0;
    int filter = Low24; float cut = 2000, res = .1f, key = .5f, env = 0, fa = .002f, fd = .3f, fs = 0, fr = .3f, hp = 20;
    float a = .003f, d = .5f, s = 1, r = .2f, vib = 0, vibRate = 5.4f, vibLate = .25f, vibCut = 0, scoop = 0, scoopTime = .05f;
    int players = 1; float spread = 6, wide = 0, breath = 0, breathHz = 3000, growl = 0;
    // fm
    Op op[4]; int wiring = 0; float feedback = 0;
    // struck and plucked
    int modes = PianoWire; float ring = 1, bright = 3000, spot = .12f, mute = 0, snap = 0, bark = 0, tremble = 0, knock = 0;
    // everything the layer runs through
    int body = NoBody; float bodyAmt = 1, drive = 0, speaker = 0, wah = 0;
};
struct Instrument {
    const char* name = ""; const char* group = ""; const char* heard = ""; std::vector<Layer> layers;
    float chorus = 0, plate = .12f, plateTime = 1.8f, echo = 0, echoTime = .25f, pan = 0, panRate = 5; bool mono = false; float glide = 0; int low = 36, high = 84; float trim = 1;
};
// Short spellings so the list of sounds reads like patch notes
struct L : Layer {
    L(Kind k = Circuit) { kind = k; if (k != Circuit) { a = k == Fm ? .001f : .0004f; s = 1; r = .15f; } }
    L& osc(int x, int y, float semi_, float cents_, float mix_) { w1 = x; w2 = y; semi2 = semi_; cents2 = cents_; mix2 = mix_; return *this; }
    L& width(float w, float m = 0, float rate = .6f) { pw = w; pwm = m; pwmRate = rate; return *this; }
    L& under(float x) { sub = x; return *this; } L& hiss(float x) { noise = x; return *this; } L& hard(float x = 0) { sync = true; cross = x; return *this; } L& ring_(float x) { cross = x; return *this; }
    L& flt(int f, float c, float q, float e = 0, float k = .5f) { filter = f; cut = c; res = q; env = e; key = k; return *this; }
    L& fenv(float a_, float d_, float s_, float r_) { fa = a_; fd = d_; fs = s_; fr = r_; return *this; }
    L& amp(float a_, float d_, float s_, float r_) { a = a_; d = d_; s = s_; r = r_; return *this; }
    L& cutlow(float x) { hp = x; return *this; }
    L& wob(float cents, float rate = 5.4f, float late_ = .25f) { vib = cents; vibRate = rate; vibLate = late_; return *this; }
    L& bend(float st, float t) { scoop = st; scoopTime = t; return *this; }
    L& crew(int n, float cents, float w) { players = n; spread = cents; wide = w; return *this; }
    L& air(float x, float h) { breath = x; breathHz = h; return *this; } L& rasp(float x) { growl = x; return *this; }
    L& ops(Op a_, Op b_ = {}, Op c_ = {}, Op d_ = {}, int w = 0, float fb = 0) { op[0] = a_; op[1] = b_; op[2] = c_; op[3] = d_; wiring = w; feedback = fb; return *this; }
    L& hit(int m, float ring_, float b, float spot_ = .12f, float bark_ = 0, float knock_ = 0) { modes = m; ring = ring_; bright = b; spot = spot_; bark = bark_; knock = knock_; return *this; }
    // ring 1 = as long as the real one, tone in Hz, where the pickup sits (0 dead centre: octave and bell, 1 off to the side: round), how hard it is driven, hammer noise, chime at the front of the note
    L& stage(float ring_, float tone, float where, float bark_ = 1, float knock_ = .05f, float chime = 1) { modes = Stage; ring = ring_; bright = tone; spot = where; bark = bark_; knock = knock_; tremble = chime; return *this; }
    L& pick(float ring_, float b, float spot_, float mute_ = 0, float snap_ = 0) { ring = ring_; bright = b; spot = spot_; mute = mute_; snap = snap_; return *this; }
    L& through(int b, float amt = 1) { body = b; bodyAmt = amt; return *this; } L& push(float d_, float cab = 0) { drive = d_; speaker = cab; return *this; } L& quack(float w) { wah = w; return *this; }
    L& at(float g, float st = 0, float p = 0) { gain = g; semi = st; pan = p; return *this; } L& touch(float f) { feel = f; return *this; } L& behind(float t) { late = t; return *this; }
};
}
