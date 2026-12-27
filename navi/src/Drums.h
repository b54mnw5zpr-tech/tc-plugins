// The percussion side. Sixteen pads, each holding any of 64 sounds, all built on the spot from skins, metal, wood and air.
// No two hits are exactly alike, because no two hits ever are
#pragma once
#include "Dsp.h"
#include <string>
namespace moon {
struct Mode { float f, level, t; };
struct Hit {
    float bodyF0 = 0, bodyF1 = 0, bodySweep = .02f, bodyT = 0, bodyAmp = 0, bodyPush = 0; Mode mode[12] {}; int modes = 0;
    struct Air { int kind = 0; float f = 0, q = .7f, amp = 0, a = .0004f, t = .05f; int claps = 1; float gap = .011f; } air[2]; int airs = 0;
    float metal = 0, metalF = 0, metalHp = 7000, metalT = .05f;
    float throat = 0, throatF0 = 200, throatF1 = 200, throatT = .1f, mouth1 = 600, mouth2 = 1200, throatA = .005f, wobble = 0, wobbleHz = 6;   // squeaks, cries and other pitched creatures
    float level = 1, push = 0, crunch = 0, pan = 0, room = .1f, bright = 0; int group = 0; float buzz = 0, buzzF = 0;
    Hit& body(float f0, float f1, float sweep, float t, float amp, float p = 0) { bodyF0 = f0; bodyF1 = f1; bodySweep = sweep; bodyT = t; bodyAmp = amp; bodyPush = p; return *this; }
    Hit& ring(std::initializer_list<Mode> l) { for (auto& m : l) if (modes < 12) mode[modes++] = m; return *this; }
    Hit& skin(float f, float amp, float t) { return ring({ { f, amp, t }, { f * 1.593f, amp * .55f, t * .55f }, { f * 2.136f, amp * .38f, t * .4f }, { f * 2.653f, amp * .22f, t * .3f }, { f * 3.16f, amp * .14f, t * .2f } }); }
    Hit& hiss(int kind, float f, float q, float amp, float t, float a = .0004f, int claps = 1, float gap = .011f) { if (airs < 2) air[airs++] = { kind, f, q, amp, a, t, claps, gap }; return *this; }
    Hit& tin(float amp, float f, float hp, float t) { metal = amp; metalF = f; metalHp = hp; metalT = t; return *this; }
    Hit& cry(float amp, float f0, float f1, float t, float m1, float m2, float a = .005f) { throat = amp; throatF0 = f0; throatF1 = f1; throatT = t; mouth1 = m1; mouth2 = m2; throatA = a; return *this; }
    Hit& shake(float depth, float rate) { wobble = depth; wobbleHz = rate; return *this; }
    Hit& mix(float l, float p, float r) { level = l; pan = p; room = r; return *this; } Hit& dirt(float d, float c = 0) { push = d; crunch = c; return *this; } Hit& choke(int g) { group = g; return *this; }
};
struct DrumSound { const char* name; const char* group; const char* heard; Hit hit; };
inline const std::vector<DrumSound>& drumSounds() {
    static const std::vector<DrumSound> all = [] {
        std::vector<DrumSound> v; const char* g = "Drum Computer"; enum { Lo, Bp, Hi }; auto add = [&](const char* n, const char* h, Hit x) { v.push_back({ n, g, h, x }); }; auto H = [] { return Hit(); };
        // the early-80s machine: short 8-bit recordings played back a little crunchy
        add("Computer Kick", "Startin' Somethin' / Thriller drum machine", H().body(175, 54, .016f, .2f, 1.1f, .5f).hiss(Bp, 2600, .8f, .5f, .006f).ring({ { 118, .25f, .09f } }).dirt(.25f, 1).mix(1, 0, .02f));
        add("Computer Snare", "Startin' Somethin' backbeat", H().skin(186, .5f, .11f).hiss(Bp, 3300, .55f, 1.1f, .1f).hiss(Hi, 6000, .7f, .35f, .06f).dirt(.25f, 1).mix(.95f, 0, .12f));
        add("Computer Rim", "Machine side-stick", H().ring({ { 480, .5f, .03f }, { 1720, .6f, .025f }, { 2650, .25f, .015f } }).hiss(Bp, 3500, 1, .4f, .006f).dirt(.1f, 1).mix(.8f, .1f, .12f));
        add("Computer Hat", "Machine closed hat", H().tin(.7f, 412, 7200, .035f).hiss(Hi, 8200, .8f, .7f, .03f).dirt(.05f, .8f).choke(1).mix(.6f, .15f, .02f));
        add("Computer Open Hat", "Machine open hat", H().tin(.7f, 412, 6800, .32f).hiss(Hi, 7800, .8f, .55f, .28f).dirt(.05f, .8f).choke(1).mix(.55f, .15f, .04f));
        add("Computer Clap", "Machine handclap", H().hiss(Bp, 1250, 1.3f, 1.8f, .075f, .0004f, 4, .0095f).dirt(.2f, 1).mix(0.96f, 0, .18f));
        add("Computer Tom Hi", "Machine tom, tuned up", H().body(265, 172, .05f, .26f, .9f).skin(172, .25f, .15f).hiss(Bp, 1800, .8f, .3f, .012f).dirt(.15f, 1).mix(.85f, .25f, .1f));
        add("Computer Tom Lo", "Machine tom, tuned down", H().body(160, 88, .06f, .36f, 1).skin(88, .25f, .2f).hiss(Bp, 1400, .8f, .3f, .014f).dirt(.15f, 1).mix(.9f, -.25f, .1f));
        add("Computer Conga Hi", "Thriller conga loop, high", H().skin(328, .8f, .16f).hiss(Bp, 1700, 1, .4f, .009f).dirt(.12f, .9f).mix(.8f, .3f, .08f));
        add("Computer Conga Lo", "Thriller conga loop, low", H().skin(214, .85f, .24f).hiss(Bp, 1200, 1, .35f, .011f).dirt(.12f, .9f).mix(.85f, .2f, .08f));
        add("Computer Cabasa", "Machine shaker", H().hiss(Hi, 6500, .9f, .9f, .035f, .008f).dirt(.05f, .9f).mix(.6f, -.3f, .02f));
        add("Computer Tambourine", "Machine tambourine", H().ring({ { 6200, .3f, .11f }, { 7450, .3f, .14f }, { 8900, .25f, .1f }, { 10350, .2f, .08f } }).hiss(Hi, 7500, .9f, .6f, .06f).dirt(.05f, .8f).mix(.6f, -.35f, .05f));
        add("Thriller Cowbell", "Thriller cowbell", H().ring({ { 562, .6f, .11f }, { 845, .65f, .13f }, { 1690, .25f, .05f }, { 2430, .15f, .03f } }).hiss(Bp, 3000, 1, .25f, .004f).dirt(.35f, .7f).mix(.65f, -.3f, .06f));
        add("Eight-O Clap", "Billie Jean / P.Y.T. / Thriller clap", H().hiss(Bp, 1080, 1.15f, 2.3f, .03f, .0003f, 4, .0105f).hiss(Bp, 1200, .8f, .55f, .19f, .03f).mix(1.23f, 0, .14f));
        add("Eight-O Boom", "Long analog bass drum", H().body(115, 47, .014f, .85f, 1.1f, .15f).hiss(Lo, 3000, .7f, .25f, .004f).mix(1, 0, 0));
        add("Eight-O Cowbell", "Two square waves pretending to be a bell", H().ring({ { 541, .55f, .22f }, { 801, .6f, .22f }, { 1623, .2f, .1f }, { 2403, .18f, .1f } }).dirt(.9f).mix(0.94f, .25f, .05f));
        add("Purple Kick", "The Minneapolis machine: kick, tuned down", H().body(135, 43, .02f, .27f, 1.1f, .5f).hiss(Bp, 1900, .8f, .5f, .007f).dirt(.35f, 1).mix(1, 0, .02f));
        add("Purple Snare", "The Minneapolis machine: snare, tuned down until it growls", H().skin(141, .6f, .17f).hiss(Bp, 2200, .5f, 1.2f, .15f).hiss(Hi, 4600, .7f, .3f, .1f).dirt(.4f, 1).mix(.95f, 0, .14f));
        add("Purple Knock", "The famous knock: a side stick tuned way down", H().ring({ { 214, .75f, .075f }, { 742, .7f, .05f }, { 1160, .3f, .03f } }).hiss(Bp, 1700, 1, .4f, .01f).dirt(.4f, 1).mix(.85f, .1f, .16f));
        add("Purple Clap", "Clap run through a guitar pedal", H().hiss(Bp, 980, 1.2f, 2, .11f, .0004f, 4, .012f).dirt(.7f, 1).mix(.8f, 0, .2f));
        g = "Live Room";
        add("Zipped Kick", "Billie Jean: kick in a zipped cover, dry and close", H().body(150, 63, .013f, .12f, 1.15f, .35f).ring({ { 92, .35f, .06f }, { 176, .14f, .04f } }).hiss(Bp, 3400, .9f, .75f, .005f).hiss(Lo, 600, .7f, .5f, .018f).dirt(.2f).mix(1, 0, .03f));
        add("Disco Kick", "Don't Stop: four on the floor", H().body(140, 57, .02f, .2f, 1.1f, .3f).ring({ { 80, .3f, .12f } }).hiss(Bp, 2700, .8f, .6f, .007f).dirt(.15f).mix(1, 0, .06f));
        add("Pillow Kick", "Rock With You: soft and round", H().body(105, 52, .025f, .22f, 1.1f, .1f).hiss(Lo, 1200, .7f, .4f, .01f).mix(1, 0, .06f));
        add("Billie Snare", "Billie Jean: the crack behind the plywood", H().skin(206, .6f, .1f).ring({ { 1180, .12f, .05f } }).hiss(Bp, 2700, .5f, 1.25f, .085f).hiss(Hi, 5200, .7f, .5f, .11f).dirt(.3f).mix(.95f, 0, .16f));
        add("JR Snare", "Off The Wall: fat, with the ring left in", H().skin(178, .8f, .2f).ring({ { 392, .3f, .19f }, { 905, .14f, .1f } }).hiss(Bp, 2300, .5f, 1, .13f).hiss(Hi, 5600, .7f, .35f, .12f).dirt(.2f).mix(.95f, 0, .2f));
        add("Fill Snare", "The pickup that starts Rock With You", H().skin(228, .7f, .12f).hiss(Bp, 3100, .5f, .9f, .1f).dirt(.15f).mix(.85f, .05f, .22f));
        add("Ghost Snare", "Barely touched", H().skin(196, .3f, .05f).hiss(Bp, 3600, .6f, .7f, .045f).mix(.5f, 0, .1f));
        add("Side Stick", "Ballad cross-stick", H().ring({ { 418, .4f, .05f }, { 1380, .6f, .035f }, { 2210, .4f, .025f }, { 3560, .15f, .015f } }).hiss(Bp, 2400, 1, .4f, .006f).mix(.8f, .08f, .3f));
        add("Tight Hat", "Billie Jean: closed hats, steady eighths", H().tin(.55f, 520, 7600, .028f).hiss(Hi, 9000, .7f, .8f, .026f).choke(1).mix(0.66f, .22f, .04f));
        add("Half Hat", "Slightly loose, sizzling", H().tin(.55f, 520, 7000, .13f).hiss(Hi, 8000, .7f, .65f, .11f).choke(1).mix(0.62f, .22f, .05f));
        add("Disco Open Hat", "Don't Stop: the bark on the off-beat", H().tin(.6f, 505, 6400, .26f).hiss(Hi, 7200, .7f, .7f, .24f).choke(1).mix(.55f, .22f, .07f));
        add("Foot Hat", "Pedal chick", H().tin(.4f, 520, 6000, .02f).hiss(Bp, 4800, .7f, .6f, .02f, .002f).choke(1).mix(0.99f, .22f, .06f));
        add("Studio Crash", "Big, dark crash", H().tin(.65f, 318, 3400, 1.5f).hiss(Hi, 5200, .6f, .75f, 1.1f, .002f).hiss(Bp, 3000, .5f, .5f, .25f).mix(.6f, -.35f, .16f));
        add("Ride Cymbal", "Smooth ride with a stick on it", H().tin(.32f, 365, 5200, .9f).ring({ { 3160, .1f, .35f }, { 4870, .1f, .4f } }).hiss(Bp, 6000, .8f, .5f, .012f).hiss(Hi, 8000, .7f, .2f, .5f).mix(0.85f, .35f, .08f));
        add("Rack Tom", "High studio tom", H().body(240, 168, .04f, .3f, .8f).skin(168, .45f, .25f).hiss(Bp, 2200, .8f, .35f, .012f).mix(0.68f, .3f, .18f));
        add("Floor Tom", "Low studio tom", H().body(132, 82, .05f, .5f, 1).skin(82, .45f, .4f).hiss(Bp, 1600, .8f, .35f, .015f).mix(0.68f, -.3f, .18f));
        g = "Hands & Bottles";
        add("Conga Open", "Off The Wall: open tone", H().body(262, 238, .03f, .22f, .5f).skin(238, .6f, .26f).hiss(Bp, 1500, 1, .35f, .008f).mix(0.64f, -.25f, .14f));
        add("Conga Low", "The tumba underneath", H().body(180, 158, .035f, .34f, .6f).skin(158, .6f, .36f).hiss(Bp, 1100, 1, .3f, .01f).mix(0.68f, -.35f, .14f));
        add("Conga Slap", "Get On The Floor: the slap that pops out", H().skin(322, .4f, .07f).ring({ { 1020, .4f, .04f }, { 1880, .35f, .03f } }).hiss(Bp, 2600, .8f, 1, .022f).mix(.85f, -.2f, .15f));
        add("Conga Heel", "Quiet palm touches between the notes", H().skin(208, .35f, .05f).hiss(Bp, 900, .9f, .4f, .012f).mix(.6f, -.25f, .08f));
        add("Hand Claps", "Real hands, a few people, one room", H().hiss(Bp, 1500, 1, 1.5f, .042f, .0004f, 5, .0068f).hiss(Bp, 2600, .8f, .5f, .07f).mix(1.20f, .05f, .3f));
        add("Finger Snaps", "Dry snaps", H().ring({ { 1720, .3f, .02f }, { 2480, .4f, .022f } }).hiss(Bp, 2300, 2, 1.3f, .02f, .0003f, 2, .012f).mix(.65f, .1f, .28f));
        add("Cabasa", "Billie Jean: metal beads on wood", H().hiss(Hi, 5600, 1, 1, .045f, .014f).hiss(Bp, 8800, 1.3f, .7f, .03f, .004f).mix(0.77f, -.4f, .05f));
        add("Shaker", "Smooth sixteenths", H().hiss(Bp, 6400, .9f, 1, .05f, .022f).mix(1.54f, .4f, .05f));
        add("Motown Tambourine", "I Want You Back: right up front", H().ring({ { 5250, .3f, .16f }, { 6480, .35f, .2f }, { 7920, .3f, .15f }, { 9540, .25f, .12f }, { 11200, .15f, .09f } }).hiss(Hi, 6800, .8f, .7f, .07f, .001f, 2, .014f).mix(.6f, .3f, .12f));
        add("Wood Block Hi", "Off The Wall: high block", H().ring({ { 1130, .9f, .05f }, { 2760, .35f, .025f }, { 4100, .15f, .012f } }).hiss(Bp, 3500, 1, .3f, .003f).mix(.7f, .3f, .2f));
        add("Wood Block Lo", "Off The Wall: low block", H().ring({ { 790, .95f, .065f }, { 1980, .35f, .03f }, { 3050, .15f, .015f } }).hiss(Bp, 2600, 1, .3f, .004f).mix(.75f, .22f, .2f));
        add("Soda Bottle Hi", "Don't Stop: glass soda bottle", H().ring({ { 2140, .9f, .09f }, { 4980, .35f, .05f }, { 7650, .2f, .03f } }).hiss(Bp, 6000, 1, .35f, .004f).mix(.6f, .35f, .18f));
        add("Soda Bottle Mid", "Don't Stop: a little more soda in it", H().ring({ { 1720, .9f, .1f }, { 4120, .35f, .055f }, { 6480, .2f, .03f } }).hiss(Bp, 5000, 1, .35f, .004f).mix(.62f, .15f, .18f));
        add("Soda Bottle Lo", "Don't Stop: nearly full", H().ring({ { 1290, .95f, .12f }, { 3270, .35f, .06f }, { 5480, .2f, .035f } }).hiss(Bp, 4200, 1, .35f, .005f).mix(.65f, -.15f, .18f));
        add("Timbale Hi", "Startin' Somethin': cracking timbale", H().skin(436, .7f, .2f).ring({ { 1540, .25f, .12f }, { 2870, .16f, .08f } }).hiss(Bp, 3200, .8f, .5f, .012f).mix(.8f, .35f, .2f));
        add("Timbale Lo", "The big one", H().skin(292, .75f, .3f).ring({ { 1120, .22f, .14f }, { 2230, .12f, .09f } }).hiss(Bp, 2500, .8f, .45f, .014f).mix(0.68f, .25f, .2f));
        g = "Wild Cards";
        add("Agogo Hi", "Startin' Somethin': high bell", H().ring({ { 1310, .7f, .28f }, { 2630, .35f, .16f }, { 3420, .3f, .12f }, { 5210, .14f, .06f } }).hiss(Bp, 5000, 1, .2f, .003f).mix(.55f, .4f, .18f));
        add("Agogo Lo", "Startin' Somethin': low bell", H().ring({ { 905, .75f, .32f }, { 1830, .35f, .18f }, { 2440, .3f, .13f }, { 3890, .14f, .07f } }).hiss(Bp, 4000, 1, .2f, .003f).mix(.6f, .32f, .18f));
        add("Cuica High", "Startin' Somethin': the laughing drum, up", H().cry(1.4f, 520, 760, .11f, 820, 1650, .012f).hiss(Bp, 1800, .8f, .12f, .08f, .01f).mix(1.05f, -.35f, .18f));
        add("Cuica Low", "Startin' Somethin': the laughing drum, down", H().cry(1.5f, 420, 235, .17f, 560, 1150, .014f).hiss(Bp, 1200, .8f, .12f, .1f, .01f).mix(0.90f, -.35f, .18f));
        add("Berimbau", "Startin' Somethin': wire, stick and gourd", H().ring({ { 172, .55f, .5f }, { 344, .4f, .36f }, { 519, .4f, .3f }, { 1046, .24f, .2f }, { 1742, .22f, .14f }, { 2610, .2f, .1f }, { 3910, .15f, .06f } }).hiss(Bp, 3800, .8f, .6f, .012f).mix(.75f, .2f, .14f));
        { Hit h = H().ring({ { 186, .4f, .16f }, { 372, .35f, .12f }, { 1130, .3f, .09f }, { 1880, .3f, .07f }, { 2820, .25f, .06f } }).hiss(Bp, 4600, .7f, .9f, .05f, .0004f, 3, .018f).mix(.7f, .2f, .14f); add("Berimbau Buzz", "The coin rattling on the wire", h); }
        add("Stomp Board", "The bathroom stomp board: feet on plywood", H().body(118, 74, .012f, .09f, .9f, .3f).ring({ { 212, .5f, .07f }, { 347, .35f, .05f }, { 588, .25f, .035f } }).hiss(Lo, 1800, .7f, .6f, .014f, .0004f, 2, .009f).mix(.95f, 0, .34f));
        add("Suitcase", "The mystery percussion: knuckles on luggage", H().ring({ { 146, .7f, .09f }, { 263, .5f, .07f }, { 421, .3f, .045f }, { 910, .15f, .02f } }).hiss(Lo, 1500, .7f, .5f, .01f).mix(.9f, -.1f, .16f));
        add("Triangle", "Open triangle", H().ring({ { 4210, .4f, 1.3f }, { 5680, .3f, 1.1f }, { 8120, .3f, .8f }, { 10900, .18f, .5f }, { 13100, .1f, .3f } }).mix(.4f, .45f, .2f));
        add("Vibraslap", "The horror-movie rattle", H().ring({ { 2350, .1f, .1f } }).hiss(Bp, 2700, 2.5f, 1.5f, .009f, .0004f, 26, .021f).mix(1.30f, -.45f, .2f));
        add("Door Creak", "Thriller: something's opening", H().cry(1, 74, 138, 1.1f, 780, 2100, .12f).shake(.22f, 4.3f).hiss(Bp, 2400, 1.2f, .12f, .6f, .2f).mix(1.12f, .15f, .5f));
        add("Thunder", "Thriller: storm outside", H().body(58, 31, .4f, 1.7f, .7f, .5f).hiss(Lo, 240, .8f, 3.2f, 1.6f, .02f).hiss(Lo, 1300, .6f, .9f, .16f, .001f, 5, .07f).mix(.9f, -.1f, .5f));
        add("Night Howl", "Thriller: far away, getting closer", H().cry(1.1f, 290, 575, 1.5f, 620, 1050, .3f).shake(.025f, 5.2f).mix(1.02f, .3f, .7f));
        add("Hee Breath", "A sharp vocal \"hee\", made of air", H().cry(.7f, 610, 940, .1f, 950, 2700, .01f).hiss(Bp, 3600, .8f, .7f, .06f, .008f).mix(1.69f, 0, .3f));
        add("Timpani", "Can You Feel It: kettle drum", H().body(101, 98, .05f, 1.3f, .8f).ring({ { 98, .4f, 1.3f }, { 147, .4f, .9f }, { 195, .28f, .7f }, { 243, .16f, .5f } }).hiss(Lo, 700, .7f, .4f, .02f).mix(0.63f, 0, .4f));
        add("Cymbal Swell", "Rolling up into the chorus", H().tin(.5f, 330, 4200, .5f).hiss(Hi, 5400, .6f, 1.1f, .35f, .85f).mix(1.20f, .1f, .25f));
        return v;
    }();
    return all;
}
struct Kit { const char* name; const char* heard; std::array<const char*, 16> pads; float room, punch, grit; };
inline const std::vector<Kit>& kits() {
    static const std::vector<Kit> all {
        { "Billie", "Billie Jean", { "Zipped Kick", "Billie Snare", "Tight Hat", "Half Hat", "Eight-O Clap", "Cabasa", "Disco Open Hat", "Ghost Snare", "Rack Tom", "Floor Tom", "Studio Crash", "Finger Snaps", "Shaker", "Hee Breath", "Side Stick", "Foot Hat" }, .3f, .35f, .15f },
        { "Startin' Something", "Wanna Be Startin' Somethin'", { "Computer Kick", "Computer Snare", "Computer Hat", "Computer Open Hat", "Hand Claps", "Cabasa", "Cuica High", "Cuica Low", "Agogo Hi", "Agogo Lo", "Berimbau", "Berimbau Buzz", "Timbale Hi", "Timbale Lo", "Stomp Board", "Suitcase" }, .3f, .4f, .2f },
        { "Creature Feature", "Thriller", { "Computer Kick", "Billie Snare", "Computer Hat", "Computer Open Hat", "Eight-O Clap", "Computer Conga Hi", "Computer Conga Lo", "Thriller Cowbell", "Computer Tom Hi", "Computer Tom Lo", "Studio Crash", "Vibraslap", "Door Creak", "Thunder", "Night Howl", "Computer Cabasa" }, .4f, .4f, .2f },
        { "Don't You Stop", "Don't Stop 'Til You Get Enough", { "Disco Kick", "JR Snare", "Tight Hat", "Disco Open Hat", "Hand Claps", "Cabasa", "Soda Bottle Hi", "Soda Bottle Mid", "Soda Bottle Lo", "Wood Block Hi", "Rack Tom", "Floor Tom", "Studio Crash", "Conga Open", "Conga Slap", "Fill Snare" }, .35f, .35f, .12f },
        { "Pretty Young Kit", "P.Y.T.", { "Computer Kick", "Computer Snare", "Tight Hat", "Computer Open Hat", "Eight-O Clap", "Conga Open", "Conga Low", "Conga Slap", "Conga Heel", "Computer Cabasa", "Computer Tom Hi", "Computer Tom Lo", "Studio Crash", "Hand Claps", "Thriller Cowbell", "Computer Tambourine" }, .3f, .4f, .2f },
        { "Over The Wall", "Off The Wall", { "Disco Kick", "JR Snare", "Tight Hat", "Disco Open Hat", "Hand Claps", "Cabasa", "Wood Block Hi", "Wood Block Lo", "Conga Open", "Conga Low", "Conga Slap", "Fill Snare", "Rack Tom", "Floor Tom", "Studio Crash", "Triangle" }, .4f, .3f, .1f },
        { "Rock All Night", "Rock With You", { "Pillow Kick", "JR Snare", "Tight Hat", "Half Hat", "Hand Claps", "Shaker", "Side Stick", "Fill Snare", "Ghost Snare", "Rack Tom", "Floor Tom", "Studio Crash", "Ride Cymbal", "Conga Open", "Triangle", "Finger Snaps" }, .45f, .25f, .08f },
        { "Get On The Congas", "Get On The Floor", { "Disco Kick", "JR Snare", "Tight Hat", "Disco Open Hat", "Conga Open", "Conga Low", "Conga Slap", "Conga Heel", "Hand Claps", "Shaker", "Timbale Hi", "Timbale Lo", "Rack Tom", "Floor Tom", "Studio Crash", "Agogo Hi" }, .35f, .4f, .12f },
        { "Five Brothers", "I Want You Back", { "Pillow Kick", "Fill Snare", "Tight Hat", "Half Hat", "Motown Tambourine", "Hand Claps", "Conga Open", "Conga Low", "Conga Slap", "Conga Heel", "Rack Tom", "Floor Tom", "Studio Crash", "Ride Cymbal", "Finger Snaps", "Timpani" }, .5f, .5f, .35f },
        { "Triumph", "Can You Feel It", { "Disco Kick", "JR Snare", "Tight Hat", "Disco Open Hat", "Hand Claps", "Timpani", "Studio Crash", "Cymbal Swell", "Rack Tom", "Floor Tom", "Stomp Board", "Motown Tambourine", "Conga Open", "Conga Low", "Triangle", "Thunder" }, .6f, .45f, .15f },
        { "Paulinho's Table", "Every percussion toy at once", { "Conga Open", "Conga Low", "Conga Slap", "Conga Heel", "Timbale Hi", "Timbale Lo", "Agogo Hi", "Agogo Lo", "Cuica High", "Cuica Low", "Berimbau", "Berimbau Buzz", "Cabasa", "Shaker", "Wood Block Hi", "Soda Bottle Mid" }, .4f, .3f, .08f },
        { "Minneapolis", "The other genius: machine tuned way down", { "Purple Kick", "Purple Snare", "Computer Hat", "Computer Open Hat", "Purple Clap", "Purple Knock", "Computer Tom Hi", "Computer Tom Lo", "Computer Conga Hi", "Computer Conga Lo", "Computer Tambourine", "Computer Cabasa", "Eight-O Cowbell", "Finger Snaps", "Studio Crash", "Eight-O Boom" }, .3f, .45f, .35f },
        { "Drum Computer", "The whole early-80s machine", { "Computer Kick", "Computer Snare", "Computer Hat", "Computer Open Hat", "Computer Clap", "Computer Rim", "Computer Tom Hi", "Computer Tom Lo", "Computer Conga Hi", "Computer Conga Lo", "Computer Cabasa", "Computer Tambourine", "Thriller Cowbell", "Eight-O Clap", "Eight-O Boom", "Eight-O Cowbell" }, .2f, .4f, .3f } };
    return all;
}
inline int drumNamed(const char* n) { const auto& d = drumSounds(); for (size_t i = 0; i < d.size(); ++i) if (std::string(d[i].name) == n) return int(i); return -1; }

struct Pad { int sound = 0; float tune = 0, decay = 1, tone = 0, level = 1, pan = 0; };
class Drums {
public:
    static constexpr int voicesMax = 28, chunk = 16, firstNote = 36;
    std::array<Pad, 16> pads; float wet = 1, room = .35f, punch = .35f, grit = .1f, size = .7f;
    void prepare(double rate) { sr = float(rate); over = sr < 80000 ? 2 : 1; osr = sr * float(over); fallClap = std::pow(.9985f, 96000 / osr); for (auto& v : voices) v = V {}; fill = chunk; down[0] = down[1] = Half {}; plate.prepare(sr); env = 0; tail = 1; hushing = false; roomNow = room * amount(); punchNow = punch; gritNow = grit; sizeNow = size; for (auto& x : dc) x = 0; for (auto& x : lit) x = 0; }
    void allOff() { for (auto& v : voices) if (v.on) v.cut = 1; }
    float amount() const { return wet < 1 ? wet * 2.6f : 2.6f + (wet - 1) * 15; }                      // natural up to the middle, then the walls move away
    void hush() { allOff(); hushing = true; }                                                        // the room stops too
    bool silent() const { for (auto& v : voices) if (v.on) return false; return true; }
    float glow(int pad) const { return lit[size_t(pad)]; }
    void noteOn(int note, float vel) { const int p = note - firstNote; if (p >= 0 && p < 16) strike(p, vel); }
    void strike(int pad, float vel) {
        const auto& P = pads[size_t(pad)]; const auto& all = drumSounds(); const Hit& h = all[size_t(std::clamp(P.sound, 0, int(all.size()) - 1))].hit;
        for (auto& v : voices) if (v.on && ((h.group && v.group == h.group) || v.pad == pad)) v.cut = v.pad == pad ? .35f : 1;
        V* v = nullptr; for (auto& x : voices) if (!x.on) { v = &x; break; } if (!v) for (auto& x : voices) if (!v || x.age > v->age) v = &x;
        const V fresh {}; *v = fresh; v->on = true; v->pad = pad; v->h = h; v->group = h.group; lit[size_t(pad)] = 1;
        auto near = [&](float a) { return 1 + rnd.next() * a; }; const float up = std::exp2(P.tune / 12) * near(.004f), len = P.decay * near(.05f), hard = std::exp2((vel - .75f) * 1.3f + P.tone * 1.1f); auto t60 = [&](float t) { return std::pow(10.0f, -3 / (std::max(.002f, t * 2.4f * len) * osr)); };
        v->gain = std::pow(vel, 1.35f) * P.level * h.level * near(.03f); const float pan = std::clamp(h.pan + P.pan, -1.0f, 1.0f); v->l = std::sqrt(1 - pan); v->r = std::sqrt(1 + pan); v->room = h.room;
        v->n = 0; for (int i = 0; i < h.modes; ++i) { const float f = h.mode[i].f * up * near(.006f); if (f > osr * .22f) continue; const float r = t60(h.mode[i].t), w = twoPi * f / osr; const auto j = size_t(v->n++); v->c[j] = std::cos(w) * r; v->s[j] = std::sin(w) * r; v->x[j] = 1; v->y[j] = 0; v->m[j] = h.mode[i].level * (i == 0 ? 1 : std::pow(hard, .6f)) * near(.12f); }
        v->bd = t60(h.bodyT); v->bodyE = h.bodyAmp; v->bf0 = h.bodyF0 * up / osr; v->bf1 = h.bodyF1 * up / osr; v->sweep = 1; v->sd = fall(h.bodySweep, osr);
        for (int i = 0; i < h.airs; ++i) { const auto& a = h.air[i]; auto& f = v->f[i]; f.tune(std::min(a.f * std::sqrt(up) * hard * near(.05f), osr * .4f), a.q, osr); f = f; v->ad[i] = t60(a.t); v->aa[i] = 1 - fall(a.a * 1.2f, osr); v->ag[i] = a.amp * std::pow(hard, .5f); v->claps[i] = a.claps; v->next[i] = 0; }
        if (h.metal > 0) { const float R[6] = { 1, 1.342f, 1.2312f, 1.6532f, 1.9523f, 2.1523f }; for (int i = 0; i < 6; ++i) { v->md[i] = h.metalF * R[i] * up * near(.01f) / osr; v->mp[i] = rnd.unit(); } v->mhp.tune(std::min(h.metalHp * std::sqrt(hard), osr * .4f), .8f, osr); v->mbp.tune(std::min(h.metalHp * 1.35f, osr * .4f), .6f, osr); v->mdec = t60(h.metalT); v->me = h.metal; }
        if (h.throat > 0) { v->m1.tune(h.mouth1 * near(.06f), 4, osr); v->m2.tune(h.mouth2 * near(.06f), 5, osr); v->tdec = t60(h.throatT); }
        v->up = up; v->len = len; { float low = h.bodyAmp > 0 ? h.bodyF1 : 400; for (int i = 0; i < h.modes; ++i) low = std::min(low, h.mode[i].f); v->bright.tune(std::clamp(low * up * 4.5f, 180.0f, 1800.0f), .6f, osr); v->deep = low < 160; } v->tone = P.tone;   // on a kick, tone works where a kick lives
    }
    void render(float* L, float* R, int n) {   // adds nothing until a pad is hit
        for (int i = 0; i < n; ++i) {
            if (fill >= chunk) { block(); fill = 0; }
            float l, r, s; if (over == 2) { l = down[0].run(mix[0][fill], mix[0][fill + 1]); r = down[1].run(mix[1][fill], mix[1][fill + 1]); s = (mix[2][fill] + mix[2][fill + 1]) * .5f; fill += 2; } else { l = mix[0][fill]; r = mix[1][fill]; s = mix[2][fill]; ++fill; }
            float a, b; plate.run(s, .25f + sizeNow * 1.3f, .7f, 9, a, b); roomNow += (room * amount() - roomNow) * (120 / sr); punchNow += (punch - punchNow) * (120 / sr); if (hushing && (tail -= 100 / sr) <= 0) { tail = 1; hushing = false; plate.prepare(sr); } const float w = roomNow * tail, punch_ = punchNow; l += a * w; r += b * w;
            const float pk = std::max(std::abs(l), std::abs(r)); env += (pk - env) * (pk > env ? .0035f : .00018f); const float over_ = std::max(1.0f, env * 2.6f), g = std::pow(over_, -.62f * punch_) * (1 + punch_ * .55f); l *= g; r *= g;
            L[i] = block_(0, l); R[i] = block_(1, r);
        }
        const float d = std::exp(-float(n) / (sr * .12f)); for (auto& x : lit) x *= d;
        if (!std::isfinite(L[n - 1] + R[n - 1])) { std::fill(L, L + n, 0.0f); std::fill(R, R + n, 0.0f); prepare(sr); }
    }
private:
    struct V { bool on = false, deep = false; int pad = 0, group = 0, age = 0, n = 0, claps[2] {}; Hit h; float gain = 0, l = 1, r = 1, room = 0, cut = 0, fade = 1, c[12] {}, s[12] {}, x[12] {}, y[12] {}, m[12] {}, bd = 0, bodyE = 0, bf0 = 0, bf1 = 0, bp = 0, sweep = 1, sd = 0, ad[2] {}, aa[2] {}, ag[2] {}, ae[2] {}, at[2] {}, next[2] {}, md[6] {}, mp[6] {}, mdec = 0, me = 0, tp = 0, te = 0, tdec = 0, up = 1, len = 1, tone = 0, hold = 0, held = 1; Svf f[2], mhp, mbp, m1, m2, bright; };
    float block_(int i, float x) { const auto j = size_t(i); const float y = x - dc[j] + .9995f * dcv[j]; dc[j] = x; dcv[j] = y; return y; }
    void block() {
        for (auto& m : mix) std::fill(std::begin(m), std::end(m), 0.0f); { const float q = std::min(1.0f, float(chunk) / osr * 130); const auto go = [q](float& x, float to) { x = std::abs(to - x) < 1e-4f ? to : x + (to - x) * q; }; go(gritNow, grit); go(sizeNow, size); }
        for (auto& v : voices) if (v.on) {
            const Hit& h = v.h; float peak = 0; const float dt = 1 / osr, hardCut = v.cut > 0 ? fall(v.cut * .012f, osr) : 1;
            for (int s = 0; s < chunk; ++s) {
                const float t = float(v.age++) * dt; float y = 0;
                if (h.bodyAmp > 0) { v.sweep *= v.sd; v.bp += v.bf1 + (v.bf0 - v.bf1) * v.sweep; if (v.bp >= 1) v.bp -= 1; v.bodyE *= v.bd; float b = sine(v.bp) * v.bodyE; if (h.bodyPush > 0) b = soft(b * (1 + h.bodyPush * 2.5f)) / (1 + h.bodyPush * .9f); y += b * std::min(1.0f, t * 1500); }
                for (int i = 0; i < v.n; ++i) { const float a = v.x[i], q = v.y[i]; v.x[i] = a * v.c[i] - q * v.s[i]; v.y[i] = a * v.s[i] + q * v.c[i]; y += v.y[i] * v.m[i]; }
                const float nz = rnd.next();
                for (int i = 0; i < h.airs; ++i) { if (v.claps[i] > 0 && t >= v.next[i]) { v.at[i] = v.claps[i] < h.air[i].claps && h.air[i].claps > 9 ? std::pow(float(v.claps[i]) / float(h.air[i].claps), 1.2f) : 1; --v.claps[i]; v.next[i] = t + h.air[i].gap * (1 + rnd.next() * .22f) * (h.air[i].claps > 9 ? v.len : 1); if (v.claps[i] > 0 && h.air[i].claps < 9) v.at[i] *= .72f + .2f * rnd.unit(); }
                    const bool last = v.claps[i] == 0; v.at[i] *= last || h.air[i].claps > 9 ? v.ad[i] : fallClap; v.ae[i] += (v.at[i] - v.ae[i]) * v.aa[i]; auto& f = v.f[i]; f.run(nz); y += (h.air[i].kind == 0 ? f.low : h.air[i].kind == 1 ? f.band * f.k : f.high) * v.ae[i] * v.ag[i]; }
                if (v.me > 1e-6f) { float q = 0; for (int i = 0; i < 6; ++i) { v.mp[i] += v.md[i]; if (v.mp[i] >= 1) v.mp[i] -= 1; q += pulse(v.mp[i], v.md[i], .5f); } const float grain = q * .1f + q * nz * .09f; v.me *= v.mdec; y += v.mhp.runHigh(v.mbp.runBand(grain) + grain * .4f) * v.me * 1.8f; }
                if (h.throat > 0) { const float long_ = h.throatT * v.len, k = std::min(1.0f, t / (long_ * 1.1f)), bendy = k * k * (3 - 2 * k), f = h.throatF0 * std::pow(h.throatF1 / h.throatF0, bendy) * v.up * (1 + h.wobble * sine(t * h.wobbleHz)); const float d = f / osr; v.tp += d; if (v.tp >= 1) v.tp -= 1; const float in = std::min(1.0f, t / h.throatA); v.te = t < long_ * .8f ? in : v.te * v.tdec; const float g = saw(v.tp, d) * .5f + sine(v.tp) * .4f; y += (v.m1.runBand(g) * 1.7f + v.m2.runBand(g) * 1.3f + g * .12f) * v.te * h.throat; }
                if (h.push > 0) y = soft(y * (1 + h.push * 4)) / (1 + h.push * 1.8f);
                if (h.crunch > 0) { v.hold += 28000 / osr; if (v.hold >= 1) { v.hold -= 1; const float a = std::min(1.0f, std::abs(y)), mu = std::log1p(255 * a) / 5.5452f, q = std::round(mu * 127) / 127; v.held = std::copysign((std::exp(q * 5.5452f) - 1) / 255, y); } y += (v.held - y) * h.crunch; }
                if (v.tone > 0 && v.deep) { const float q = soft(y * (1 + v.tone * 4)) / (1 + v.tone * 1.4f); y += (q - y) * v.tone; }   // a deep drum has no top to turn up, so tone gives it some, like leaning on the preamp
                if (v.tone != 0) { v.bright.run(y); y += v.tone > 0 ? v.bright.high * v.tone * 1.2f : v.bright.high * v.tone * .85f; }
                if (v.cut > 0) v.fade *= hardCut; y *= v.gain * v.fade; peak = std::max(peak, std::abs(y));
                if (gritNow > .0001f) { const float g = 1 + gritNow * 5; y = soft(y * g) / (1 + gritNow * 2.2f); }
                mix[0][s] += y * v.l; mix[1][s] += y * v.r; mix[2][s] += y * v.room;
            }
            bool waiting = false; for (int i = 0; i < h.airs; ++i) waiting |= v.claps[i] > 0 || h.air[i].a > .1f;
            if (peak < 1e-5f && (v.fade < .001f || (!waiting && v.age > int(osr * .05f)) || v.age > int(osr * 8))) v.on = false;
        }
        for (int s = 0; s < chunk; ++s) for (int c = 0; c < 2; ++c) mix[c][s] = soft(mix[c][s] * .8f) * 1.25f;
    }
    float fallClap = .9985f, roomNow = 0, punchNow = 0, gritNow = 0, sizeNow = .7f, tail = 1; bool hushing = false; float sr = 48000, osr = 96000, mix[3][chunk] {}, env = 0, dc[2] {}, dcv[2] {}; int over = 2, fill = 0; Random rnd; std::array<V, voicesMax> voices; std::array<float, 16> lit {}; Half down[2]; Plate plate;
};
}
