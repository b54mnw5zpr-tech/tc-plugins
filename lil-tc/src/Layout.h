// Where everything sits on the 920 x 722 panel. skin.js reads this too, so the art and the controls always line up.
#pragma once
#include "Params.h"
namespace liltc {
struct Spot { int id, x, y, size; };
constexpr Spot spots[patch0] = {
    { shapeA, 50, 158, 54 }, { shapeB, 118, 158, 54 }, { tuneB, 186, 158, 54 }, { detune, 254, 158, 54 }, { blend, 322, 158, 54 }, { sub, 390, 158, 54 }, { noise, 458, 158, 54 }, { fm, 526, 158, 54 },
    { cutoff, 630, 158, 76 }, { reso, 716, 158, 54 }, { envAmt, 786, 158, 54 }, { drive, 856, 158, 54 },
    { attack, 51, 298, 54 }, { decay, 121, 298, 54 }, { sustain, 191, 298, 54 }, { release, 261, 298, 54 }, { snap, 331, 298, 54 },
    { lfoRate, 412, 298, 54 }, { drift, 483, 298, 54 }, { chaos, 554, 298, 54 },
    { chorus, 640, 298, 54 }, { echo, 712, 298, 54 }, { echoTime, 784, 298, 54 }, { reverb, 856, 298, 54 },
    { volume, 868, 44, 54 },
    { porta, 62, 440, 0 }, { glide, 148, 440, 54 }, { legato, 240, 440, 0 }, { bounce, 338, 440, 0 }, { bounceRate, 424, 440, 54 }, { bounceOct, 510, 440, 54 },   // size 0 is a switch
    { fold, 650, 440, 54 }, { ring, 737, 440, 54 }, { crush, 824, 440, 54 } };
constexpr int jackY = 588, sourceX = 80, sourceStep = 90, destX = 510, destStep = 85;
}
