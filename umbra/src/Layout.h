// Where everything sits on the 920 x 722 panel. skin.js reads this too, so the art and the controls always line up.
#pragma once
#include "Params.h"
namespace umbra {
struct Spot { int id, x, y, size; };
constexpr Spot spots[patch0] = {
    { shapeA, 58, 118, 54 }, { shapeB, 132, 118, 54 }, { tuneB, 206, 118, 54 }, { detune, 280, 118, 54 }, { blend, 58, 206, 54 }, { sub, 132, 206, 54 }, { noise, 206, 206, 54 }, { fm, 280, 206, 54 },
    { cutoff, 460, 150, 112 }, { reso, 696, 118, 54 }, { envAmt, 779, 118, 54 }, { drive, 862, 118, 54 },
    { fold, 696, 206, 54 }, { ring, 779, 206, 54 }, { crush, 862, 206, 54 },
    { attack, 58, 382, 54 }, { decay, 126, 382, 54 }, { sustain, 194, 382, 54 }, { release, 262, 382, 54 }, { snap, 330, 382, 54 },
    { lfoRate, 412, 382, 54 }, { drift, 480, 382, 54 }, { chaos, 548, 382, 54 },
    { chorus, 634, 382, 54 }, { echo, 710, 382, 54 }, { echoTime, 786, 382, 54 }, { reverb, 862, 382, 54 },
    { volume, 866, 36, 42 },
    { porta, 225, 482, 0 }, { glide, 315, 482, 54 }, { legato, 405, 482, 0 }, { bounce, 515, 482, 0 }, { bounceRate, 605, 482, 54 }, { bounceOct, 695, 482, 54 } };   // size 0 is a switch
constexpr int jackY = 600, sourceX = 42, sourceStep = 52, destX = 514, destStep = 52;
constexpr int sourceSlot[8] = { 0, 3, 4, 5, 1, 2, 6, 7 }, destSlot[8] = { 0, 1, 2, 4, 7, 3, 5, 6 };   // left-to-right place of each jack
}
