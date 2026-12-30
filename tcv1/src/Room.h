// Made by tcv1/art/pack.py. Where the three little screens are in the picture of the room, and how the frames of each flight are named
#pragma once
namespace room {
constexpr int flightSteps = 16;
struct Little { float view[3][4]; float x, y, w, h; };
inline constexpr Little screens[3] { { { { 11.7303085f, 2.13512564f, 87.5338821f, 17716.4355f }, { 1.57315767f, 7.33691311f, -797.731628f, 25683.7891f }, { 0.00653805118f, -0.00311866193f, -0.689404428f, 65.0689697f } }, 1030.00f, 86.00f, 178.00f, 40.00f }, { { { 10.9539804f, 0.31865555f, -477.848206f, 41551.207f }, { 0.368060023f, 10.124342f, -415.991943f, 23811.0195f }, { 0.00152965949f, 7.19504023e-05f, -0.988205314f, 76.6979294f } }, 1064.00f, 294.00f, 140.00f, 42.00f }, { { { 6.70547819f, -3.44435835f, -927.890503f, 61704.3438f }, { -0.953704655f, 8.54371357f, -678.513855f, 27439.293f }, { -0.00396360131f, -0.00249625789f, -0.88350755f, 76.7178345f } }, 640.00f, 90.00f, 188.00f, 40.00f } };   // Navi, Luigi, Daxter
}
