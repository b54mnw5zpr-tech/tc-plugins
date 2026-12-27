// The factory sounds. Each one lists only what differs from the starting point. Volumes live in Levels.h (made by the test tool).
#pragma once
#include "Params.h"
#include "Levels.h"
#include <initializer_list>
#include <utility>
namespace liltc {
struct Preset { const char *name, *group; std::initializer_list<std::pair<int, float>> set; };
enum { lfo, env, rnd, touch }; enum { toPitch, toShape, toFilter, toFm, toPan };
#define CABLE(s, d) cable(s, d)
inline const Preset presets[] = {
 // short
 { "Sunday Pluck", "Plucks", { {drive,.35f},{shapeA,.6f},{shapeB,.4f},{detune,9},{sub,.25f},{cutoff,630},{reso,.22f},{envAmt,.68f},{snap,.35f},{decay,1.1f},{sustain,0},{release,.5f},{chorus,.35f},{reverb,.25f} } },
 { "Bone Dry", "Plucks", { {shapeA,.66f},{shapeB,.9f},{detune,3},{blend,.35f},{cutoff,390},{reso,.3f},{envAmt,.75f},{snap,.16f},{decay,.42f},{sustain,0},{release,.12f},{chorus,0},{reverb,0},{drive,0.50f} } },
 { "Wet Marbles", "Plucks", { {shapeA,.05f},{shapeB,0},{tuneB,12},{blend,.25f},{sub,0},{fm,.18f},{cutoff,2100},{reso,.1f},{envAmt,.4f},{snap,.12f},{decay,.5f},{sustain,0},{release,.6f},{chorus,.3f},{echo,.5f},{echoTime,.31f},{reverb,.65f},{CABLE(env,toFm),.4f},{CABLE(rnd,toPan),.6f} } },
 { "Glass Harp 2031", "Plucks", { {shapeA,0},{shapeB,0},{tuneB,19},{blend,.15f},{sub,0},{fm,.22f},{cutoff,7800},{envAmt,.2f},{decay,2.4f},{sustain,0},{release,1.8f},{snap,.5f},{chorus,.4f},{reverb,.5f},{echo,.2f},{CABLE(env,toFm),.3f} } },
 { "Rubber Band", "Plucks", { {shapeA,.85f},{shapeB,.66f},{tuneB,-12},{blend,.4f},{cutoff,300},{reso,.55f},{envAmt,.7f},{snap,.22f},{decay,.6f},{sustain,.1f},{release,.15f},{drive,0.55f},{chorus,.1f},{reverb,.05f},{CABLE(env,toPitch),.12f} } },
 // keys
 { "Velvet Couch", "Keys", { {drive,.35f},{shapeA,.42f},{shapeB,.3f},{detune,7},{sub,.3f},{cutoff,1050},{reso,.08f},{envAmt,.45f},{snap,.9f},{decay,2.4f},{sustain,.35f},{release,.45f},{chorus,.5f},{reverb,.2f},{drift,.45f},{CABLE(touch,toFilter),.2f} } },
 { "Lamp Light Electric", "Keys", { {drive,.35f},{shapeA,0},{shapeB,0},{tuneB,0},{blend,.1f},{detune,4},{sub,.08f},{fm,.3f},{cutoff,3640},{envAmt,.25f},{decay,2.8f},{sustain,.1f},{release,.4f},{snap,.8f},{chorus,.45f},{reverb,.18f},{lfoRate,4.6f},{CABLE(env,toFm),.3f},{CABLE(touch,toFm),.25f},{CABLE(lfo,toPan),.35f} } },
 { "Brown Organ", "Keys", { {shapeA,.05f},{shapeB,.08f},{tuneB,12},{blend,.4f},{detune,3},{sub,.35f},{cutoff,4480},{envAmt,.15f},{attack,.004f},{decay,.3f},{sustain,.85f},{release,.12f},{snap,.06f},{chorus,.6f},{reverb,.15f},{lfoRate,6.2f},{CABLE(lfo,toPitch),.07f},{drive,0.55f} } },
 { "Seasick Keys", "Keys", { {drive,.35f},{shapeA,.45f},{shapeB,.55f},{detune,16},{cutoff,1540},{envAmt,.35f},{snap,.7f},{decay,1.8f},{sustain,.4f},{release,.6f},{drift,1},{chorus,.6f},{reverb,.3f},{lfoRate,.6f},{CABLE(lfo,toPitch),.13f},{CABLE(rnd,toPitch),.06f} } },
 // long
 { "Warm Blanket", "Pads", { {drive,.35f},{detune,14},{sub,.3f},{cutoff,624},{reso,.1f},{envAmt,.4f},{attack,.9f},{decay,3},{sustain,.8f},{release,2.2f},{snap,3},{chorus,.6f},{reverb,.45f},{drift,.5f} } },
 { "Desert Sunrise", "Pads", { {drive,.35f},{shapeA,.7f},{shapeB,.66f},{tuneB,7},{blend,.35f},{detune,12},{cutoff,360},{reso,.25f},{envAmt,.65f},{attack,2.4f},{decay,4},{sustain,.75f},{release,3.5f},{snap,5},{chorus,.5f},{echo,.25f},{echoTime,.52f},{reverb,.6f},{lfoRate,.12f},{CABLE(lfo,toFilter),.15f} } },
 { "Underwater Choir", "Pads", { {drive,.35f},{shapeA,.3f},{shapeB,.35f},{tuneB,12},{blend,.3f},{detune,18},{noise,.12f},{cutoff,816},{reso,.4f},{envAmt,.2f},{attack,1.2f},{sustain,.9f},{release,2.8f},{snap,2},{chorus,.9f},{reverb,.8f},{lfoRate,.35f},{drift,.7f},{CABLE(lfo,toFilter),.22f},{CABLE(lfo,toPitch),.06f} } },
 { "Dry Strings '74", "Pads", { {detune,20},{sub,0},{cutoff,3360},{reso,.05f},{envAmt,.15f},{attack,.25f},{sustain,.85f},{release,.4f},{chorus,.85f},{reverb,0},{drift,.6f},{drive,.15f} } },
 { "Brass Sunset", "Pads", { {detune,11},{sub,.15f},{cutoff,456},{reso,.12f},{envAmt,.66f},{attack,.09f},{decay,1.4f},{sustain,.75f},{release,.35f},{snap,2.4f},{chorus,.35f},{reverb,.2f},{drive,0.55f},{CABLE(touch,toFilter),.2f} } },
 // bass
 { "Fat Cap Bass", "Bass", { {detune,8},{tuneB,-12},{blend,.45f},{sub,.7f},{cutoff,357},{reso,.2f},{envAmt,.6f},{snap,.3f},{decay,.8f},{sustain,.5f},{release,.12f},{drive,0.60f},{chorus,0},{reverb,0} } },
 { "Trunk Rattle", "Bass", { {shapeA,0},{shapeB,.1f},{tuneB,0},{blend,.2f},{sub,.35f},{cutoff,546},{envAmt,.4f},{snap,.12f},{decay,2.6f},{sustain,.2f},{release,.4f},{drive,0.85f},{chorus,0},{reverb,0},{glide,.06f},{CABLE(env,toPitch),.18f} } },
 { "Acid Reflux", "Bass", { {shapeB,1},{blend,.3f},{detune,2},{sub,.1f},{cutoff,462},{reso,.86f},{envAmt,.68f},{snap,.25f},{decay,.5f},{sustain,.3f},{release,.08f},{drive,0.70f},{glide,.05f},{chorus,0},{echo,.15f},{echoTime,.23f},{reverb,.05f} } },
 { "Upright Robot", "Bass", { {drive,.35f},{shapeA,.3f},{shapeB,0},{tuneB,12},{blend,.2f},{sub,.4f},{fm,.2f},{noise,.08f},{cutoff,630},{envAmt,.55f},{snap,.14f},{decay,1.3f},{sustain,0},{release,.15f},{chorus,0},{reverb,.06f},{CABLE(env,toFm),.35f} } },
 // lead
 { "Whistle Drip", "Leads", { {shapeA,0},{shapeB,0},{tuneB,12},{blend,.12f},{detune,2},{sub,0},{noise,.1f},{cutoff,5040},{envAmt,0},{attack,.03f},{sustain,.9f},{release,.25f},{glide,.12f},{lfoRate,5.4f},{echo,.35f},{echoTime,.36f},{reverb,.4f},{chorus,.1f},{CABLE(lfo,toPitch),.11f} } },
 { "Solo Cup", "Leads", { {detune,10},{sub,.35f},{cutoff,1320},{reso,.3f},{envAmt,.45f},{snap,.8f},{decay,1},{sustain,.8f},{release,.2f},{glide,.08f},{drive,0.70f},{chorus,.1f},{echo,.25f},{echoTime,.34f},{reverb,.12f},{lfoRate,5.6f},{CABLE(lfo,toPitch),.06f} } },
 // strange
 { "Broken Satellite", "Weird", { {drive,.35f},{shapeA,0},{shapeB,.2f},{tuneB,17},{blend,.1f},{sub,0},{fm,.55f},{cutoff,2880},{reso,.3f},{envAmt,.3f},{snap,.3f},{decay,.9f},{sustain,.2f},{release,1.2f},{echo,.55f},{echoTime,.19f},{reverb,.5f},{lfoRate,7},{CABLE(rnd,toFm),.6f},{CABLE(rnd,toFilter),.4f},{CABLE(rnd,toPan),.8f},{CABLE(lfo,toShape),.3f} } },
 { "Robot Bird", "Weird", { {drive,.35f},{shapeA,.05f},{shapeB,0},{tuneB,24},{blend,.05f},{sub,0},{fm,.2f},{cutoff,7200},{envAmt,.2f},{decay,.6f},{sustain,.25f},{release,.5f},{snap,.18f},{lfoRate,11},{echo,.5f},{echoTime,.13f},{reverb,.45f},{CABLE(env,toPitch),.45f},{CABLE(lfo,toPitch),.14f},{CABLE(rnd,toFm),.5f} } },
 { "Tin Rain", "Weird", { {drive,.35f},{shapeA,0},{shapeB,0},{tuneB,-7},{blend,.08f},{sub,0},{fm,.6f},{cutoff,4560},{reso,.1f},{envAmt,.3f},{snap,.08f},{decay,.35f},{sustain,0},{release,.9f},{echo,.6f},{echoTime,.16f},{reverb,.7f},{CABLE(env,toFm),.5f},{CABLE(rnd,toPan),.9f},{CABLE(rnd,toFm),.3f} } },
 { "Wah Wah Moon", "Weird", { {shapeA,.8f},{shapeB,.66f},{detune,12},{cutoff,600},{reso,.7f},{envAmt,.2f},{sustain,.85f},{release,.6f},{lfoRate,1.6f},{chorus,.45f},{echo,.3f},{echoTime,.45f},{reverb,.3f},{drive,0.50f},{CABLE(lfo,toFilter),.5f} } },
 { "Doom Forecast", "Weird", { {shapeA,1},{shapeB,.66f},{tuneB,-12},{detune,24},{sub,.5f},{cutoff,288},{reso,.4f},{envAmt,.7f},{attack,.6f},{decay,3},{sustain,.7f},{release,2.5f},{snap,3.5f},{drive,0.90f},{chorus,.5f},{echo,.2f},{echoTime,.6f},{reverb,.6f},{drift,.9f},{CABLE(lfo,toShape),.3f} } },
 // zaps: the loud snap pulls the pitch down fast, that is the pew
 { "Pew Pew", "Zaps", { {shapeA,.4f},{shapeB,.66f},{blend,.25f},{detune,4},{sub,.15f},{cutoff,2520},{reso,.35f},{envAmt,.55f},{snap,.2f},{decay,.45f},{sustain,0},{release,.25f},{drive,0.70f},{chorus,.1f},{echo,.3f},{echoTime,.21f},{reverb,.25f},{CABLE(env,toPitch),.85f},{CABLE(rnd,toPan),.4f} } },
 { "Laser Nap", "Zaps", { {shapeA,.1f},{shapeB,.05f},{tuneB,7},{blend,.2f},{sub,0},{fm,.3f},{cutoff,4760},{reso,.2f},{envAmt,.3f},{snap,.55f},{decay,1.2f},{sustain,0},{release,1},{drive,0.45f},{chorus,.45f},{echo,.5f},{echoTime,.38f},{reverb,.55f},{CABLE(env,toPitch),.62f},{CABLE(env,toFm),.45f},{CABLE(rnd,toPitch),.05f} } },
 { "Blaster Bass", "Bass", { {shapeA,.7f},{shapeB,.95f},{tuneB,-12},{blend,.4f},{detune,5},{sub,.55f},{cutoff,504},{reso,.42f},{envAmt,.72f},{snap,.17f},{decay,.55f},{sustain,.3f},{release,.12f},{drive,0.85f},{chorus,0},{reverb,.04f},{CABLE(env,toPitch),.5f} } },
 { "Comet Keys", "Keys", { {shapeA,.5f},{shapeB,.1f},{tuneB,12},{blend,.35f},{detune,7},{sub,.2f},{fm,.16f},{cutoff,1260},{reso,.45f},{envAmt,.58f},{snap,.28f},{decay,1.5f},{sustain,.25f},{release,.35f},{drive,0.60f},{lfoRate,5.8f},{chorus,.4f},{echo,.2f},{echoTime,.29f},{reverb,.2f},{CABLE(env,toPitch),.14f},{CABLE(touch,toFilter),.3f},{CABLE(rnd,toFilter),.15f} } },
 { "Saturn Lounge", "Keys", { {shapeA,.08f},{shapeB,.36f},{tuneB,19},{blend,.38f},{detune,9},{sub,.4f},{fm,.12f},{cutoff,2940},{reso,.3f},{envAmt,.25f},{snap,.15f},{attack,.003f},{decay,.5f},{sustain,.75f},{release,.18f},{drive,0.70f},{lfoRate,6.6f},{drift,.6f},{chorus,.7f},{echo,.15f},{echoTime,.17f},{reverb,.3f},{CABLE(lfo,toPitch),.09f},{CABLE(lfo,toFilter),.12f} } },
};
constexpr int numPresets = int(sizeof(presets) / sizeof(presets[0]));
inline Values valuesOf(int i) {
    Values v = initial(); for (auto& s : presets[i].set) v[size_t(s.first)] = s.second;
    v[volume] = i < int(sizeof(levels) / sizeof(levels[0])) ? levels[i] : -6.0f; return v;
}
}
