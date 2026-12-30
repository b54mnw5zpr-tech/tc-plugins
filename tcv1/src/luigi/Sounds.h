// Luigi's sounds. Each one only says what is different from a plain, quiet starting point.
#pragma once
#include "Params.h"
#include <algorithm>
#include <iterator>
#include <utility>
#include <vector>
#if __has_include("Levels.h")
#include "Levels.h"
#else
namespace lui { inline constexpr float levels[] = { 1 }; }
#endif
namespace lui {
struct Sound { const char *name, *group, *heard; int low, high; std::vector<std::pair<int, float>> set; };
inline const std::vector<Sound>& sounds() {
    static const std::vector<Sound> all = [] {
        std::vector<Sound> v; const char* g = ""; int lo = 40, hi = 84;
        auto add = [&](const char* n, const char* h, std::vector<std::pair<int, float>> s) { v.push_back({ n, g, h, lo, hi, std::move(s) }); };
        enum { tine, reed, clav, upright, vibes, kalimba, guitar }; enum { saw, pulse_, tri_, sine_, moving, bow, ahh, ooh, horns }; enum { off, min9, maj9, thirteen, min11, sus9, sharp9, sixnine, dim, sunday };
        // ---- KEYS: tines, reeds, claws and hammers
        g = "Keys"; lo = 40; hi = 84;
        add("Brown Sugar Tines", "Warm suitcase electric piano, the one everybody leans on", { {klevel,.8f},{model,tine},{bark,.42f},{bell,.45f},{angle,.4f},{knock,.25f},{ar,.16f},{trem,.28f},{chorus,.12f},{tape,.2f},{drive,.12f},{cutoff,5200},{room,.14f} });
        add("Backphrase", "Soft tines that land just behind the beat", { {klevel,.8f},{model,tine},{bark,.3f},{bell,.25f},{angle,.5f},{lag,.42f},{cutoff,3000},{touch,.7f},{tape,.35f},{drift,.3f},{drive,.14f},{room,.12f} });
        add("Worldwide Underground", "Dark tines swimming through a slow phaser", { {klevel,.8f},{model,tine},{bark,.5f},{bell,.3f},{phase,.7f},{cutoff,3600},{tape,.25f},{drive,.16f},{room,.2f},{lag,.15f} });
        add("Incense & Ivory", "Bell-heavy tines, late night, one lamp on", { {klevel,.8f},{model,tine},{bark,.2f},{bell,.85f},{angle,.25f},{decay,.65f},{chorus,.35f},{span,.35f},{srate,1.1f},{room,.32f},{cutoff,8000} });
        add("Bark At The Moon Lamp", "Hit it hard and the tines growl back", { {klevel,.85f},{model,tine},{bark,.95f},{bell,.35f},{angle,.62f},{knock,.4f},{drive,.38f},{amp,1},{touch,.85f},{room,.1f} });
        add("Rainy Window Reeds", "Reedy little piano with a slow shiver", { {klevel,.8f},{model,reed},{bark,.45f},{bell,.4f},{trem,.62f},{tape,.3f},{cutoff,4800},{drive,.12f},{room,.16f} });
        add("Beauty Shop Reeds", "Nasal and proud, straight out of a small amp", { {klevel,.85f},{model,reed},{bark,.8f},{bell,.35f},{amp,1},{drive,.3f},{spring,.22f},{touch,.75f} });
        add("Sunday Dinner Reed", "Round reeds, soft hands, food on the stove", { {klevel,.8f},{model,reed},{bark,.18f},{bell,.2f},{cutoff,2600},{trem,.25f},{chorus,.2f},{lag,.2f},{tape,.25f},{room,.15f} });
        add("Broken Speaker Reeds", "Overloaded reeds about to blow the cone", { {klevel,.85f},{model,reed},{bark,1},{drive,.62f},{amp,1},{trem,.35f},{spring,.3f},{tape,.4f},{touch,.6f} });
        lo = 36; hi = 79;
        add("Higher Clav", "Funky, clucking strings under your fingers", { {klevel,.85f},{model,clav},{bark,.45f},{bell,.6f},{angle,.25f},{decay,.42f},{knock,.3f},{ar,.02f},{drive,.2f},{touch,.7f},{room,.06f} });
        add("Stank Face Clav", "Clav through a wah that opens when you dig in", { {klevel,.85f},{model,clav},{bark,.6f},{bell,.7f},{angle,.15f},{wah,1},{drive,.35f},{ar,.02f},{touch,.85f},{amp,1},{room,.06f} });
        add("Pimp Cup Clav", "Slow, phased, leaning all the way back", { {klevel,.85f},{model,clav},{bark,.4f},{bell,.4f},{angle,.5f},{phase,.8f},{tape,.3f},{drive,.18f},{ar,.03f},{echo,.18f},{time_,3},{room,.1f} });
        lo = 36; hi = 86;
        add("Basement Upright", "Old felt piano in a room with carpet on the walls", { {klevel,.85f},{model,upright},{bark,.25f},{bell,.25f},{knock,.45f},{cutoff,2800},{tape,.4f},{drift,.35f},{room,.16f},{hum,.12f} });
        add("Conservatory Dropout", "Clear, honest piano with a little wood in it", { {klevel,.85f},{model,upright},{bark,.7f},{bell,.55f},{knock,.3f},{decay,.6f},{cutoff,9000},{room,.3f},{touch,.75f} });
        add("Dusty Loop Piano", "Sampled off a record nobody has the name of", { {klevel,.85f},{model,upright},{bark,.55f},{bell,.4f},{tape,.75f},{drift,.5f},{cutoff,2300},{drive,.3f},{hum,.25f},{room,.1f} });
        add("Heavy Hands Piano", "Loud, thick, a bit out of tune on purpose", { {klevel,.9f},{model,upright},{bark,.85f},{bell,.6f},{drive,.34f},{detune,14},{chorus,.18f},{knock,.4f},{room,.2f},{touch,.8f} });
        lo = 48; hi = 88;
        add("Sunshine Everywhere", "Sunny vibraphone with the motor turning", { {klevel,.85f},{model,vibes},{bark,0},{bell,.5f},{trem,.5f},{decay,.55f},{room,.3f},{cutoff,9000},{ar,.5f} });
        add("Blue Note Vibes", "Soft mallets, small club, smoke in the light", { {klevel,.85f},{model,vibes},{bark,.15f},{bell,.18f},{decay,.7f},{cutoff,3400},{tape,.2f},{room,.35f},{ar,.8f} });
        add("Thumb Piano Prayer", "Kalimba over a bed of quiet voices", { {klevel,.8f},{model,kalimba},{bell,.6f},{level,.34f},{w1,ooh},{w2,ooh},{mix,.4f},{players,3},{aa,.02f},{ar,.7f},{echo,.25f},{time_,3},{room,.4f},{cutoff,7000} });
        add("Mothership Kalimba", "Plucked metal with a wobble in the tape", { {klevel,.85f},{model,kalimba},{bark,.5f},{bell,.8f},{tape,.55f},{drift,.5f},{phase,.4f},{echo,.35f},{time_,2},{room,.2f},{ar,.4f} });
        lo = 40; hi = 79;
        add("Detroit Guitar Player", "Chicken-pick guitar chopped short", { {klevel,.9f},{model,guitar},{bark,.3f},{bell,.35f},{decay,.2f},{ar,.05f},{amp,1},{drive,.16f},{spring,.25f},{tape,.2f} });
        add("Glass Guitar In Church", "Glassy guitar chords through a spinning speaker", { {klevel,.9f},{model,guitar},{bark,.2f},{bell,.6f},{spin,1},{decay,.6f},{amp,1},{drive,.2f},{spring,.35f},{room,.2f},{ar,.3f} });
        add("Quiet Storm Nylon", "Fingers on soft strings, windows open", { {klevel,.9f},{model,guitar},{bark,0},{bell,.1f},{angle,.7f},{decay,.55f},{cutoff,3400},{room,.35f},{ar,.4f},{touch,.7f} });
        lo = 40; hi = 72;
        add("One Finger Wonder", "Press one key: a whole minor nine on tines", { {klevel,.7f},{model,tine},{bark,.4f},{bell,.4f},{chord,min9},{lag,.35f},{trem,.25f},{chorus,.2f},{tape,.2f},{cutoff,4400},{room,.18f} });
        add("Love Jones Chords", "One finger, major nine, both hands free for the glass", { {klevel,.7f},{model,tine},{bark,.25f},{bell,.55f},{chord,maj9},{lag,.5f},{phase,.35f},{tape,.2f},{room,.3f} });
        add("Thirteen Candles", "Reeds that already know the jazz chord", { {klevel,.7f},{model,reed},{bark,.4f},{bell,.3f},{chord,thirteen},{lag,.3f},{trem,.4f},{tape,.3f},{drive,.12f},{room,.15f} });
        add("Sharp Nine Tailor", "One finger of mean, wah'd clav chord", { {klevel,.75f},{model,clav},{bark,.5f},{bell,.6f},{chord,sharp9},{lag,.12f},{wah,1},{drive,.25f},{ar,.03f},{touch,.8f} });
        lo = 40; hi = 84;
        add("Tines And Strings", "Electric piano with an orchestra asleep behind it", { {klevel,.75f},{model,tine},{bark,.3f},{bell,.5f},{level,.44f},{w1,bow},{w2,bow},{tune,12},{mix,.35f},{players,5},{detune,12},{aa,.002f},{ar,.7f},{room,.34f},{cutoff,6500} });
        add("Ghost Of The Suitcase", "Tines dragged backwards through the spring tank", { {klevel,.8f},{model,tine},{bark,.35f},{bell,.7f},{aa,.12f},{ar,1.1f},{spring,.75f},{tape,.55f},{drift,.6f},{echo,.4f},{time_,5},{cutoff,2600},{room,.4f} });
        add("Outer Space Rhodeo", "Tines, fast phaser, ping from another planet", { {klevel,.8f},{model,tine},{bark,.6f},{bell,.9f},{phase,1},{spitch,.12f},{srate,5},{echo,.45f},{time_,3},{spring,.3f},{room,.25f} });
        // ---- SYNTHS
        g = "Synths"; lo = 48; hi = 88;
        add("Whistle While You Lurk", "The high sine lead that floats over every beat", { {level,.8f},{w1,sine_},{w2,tri_},{mix,.3f},{solo,1},{glide,.09f},{cutoff,6000},{spitch,.10f},{srate,5.4f},{aa,.012f},{ar,.12f},{echo,.28f},{time_,3},{tape,.2f},{room,.2f} });
        add("Mini Me", "Fat three-voice lead with butter on the filter", { {level,.8f},{w1,saw},{w2,pulse_},{mix,.45f},{detune,9},{sub,.4f},{solo,1},{glide,.06f},{cutoff,1100},{res,.35f},{fenv,.5f},{fd,.45f},{fs,.35f},{drive,.28f},{ar,.1f},{echo,.15f} });
        add("Smoke Ring Lead", "Round, hollow, sliding between the notes", { {level,.8f},{w1,tri_},{w2,pulse_},{mix,.35f},{tune,-12},{solo,1},{glide,.16f},{cutoff,1500},{res,.2f},{fenv,.25f},{drive,.2f},{phase,.4f},{room,.25f},{aa,.02f} });
        add("Talk Box Uncle", "A synth lead that opens its mouth at you", { {level,.85f},{w1,saw},{w2,ahh},{mix,.55f},{solo,1},{glide,.05f},{wah,1},{drive,.4f},{cutoff,4200},{res,.3f},{fenv,.3f},{touch,.8f},{ar,.08f},{room,.12f} });
        lo = 41; hi = 82;
        add("Velvet Junipers", "Soft chorus pad, every chord feels expensive", { {level,.75f},{w1,moving},{w2,saw},{mix,.4f},{sub,.25f},{players,2},{detune,8},{cutoff,1500},{fenv,.18f},{fa,.4f},{aa,.12f},{ar,.9f},{chorus,.8f},{room,.3f} });
        add("Prophet Of Funk", "Punchy poly brass for the hook", { {level,.8f},{w1,saw},{w2,saw},{detune,12},{players,2},{cutoff,900},{res,.18f},{fenv,.6f},{fa,.012f},{fd,.35f},{fs,.35f},{ar,.18f},{drive,.18f},{chorus,.2f},{room,.15f},{touch,.7f} });
        add("Jackswing Stabs", "New jack hits: bright, short, wide", { {level,.8f},{w1,saw},{w2,horns},{mix,.5f},{players,4},{detune,16},{cutoff,3400},{fenv,.45f},{fd,.16f},{fs,.1f},{ad,.35f},{as_,.12f},{ar,.1f},{drive,.2f},{room,.35f},{chorus,.3f},{width,1.4f} });
        add("Drum Machine's Friend", "Hollow digital keys with a knock on the front", { {klevel,.55f},{model,kalimba},{bell,.6f},{knock,.7f},{level,.55f},{w1,pulse_},{w2,sine_},{tune,19},{mix,.45f},{cutoff,4200},{fenv,.35f},{fd,.18f},{fs,0},{ad,.8f},{as_,.1f},{ar,.2f},{chorus,.5f},{room,.3f} });
        add("Silk Bonnet Pad", "Warm hush that sits under a voice", { {level,.75f},{w1,tri_},{w2,saw},{mix,.35f},{players,4},{detune,9},{cutoff,900},{aa,.35f},{ar,1.4f},{chorus,.5f},{tape,.3f},{room,.45f},{drift,.35f} });
        add("Melted Vinyl Pad", "A chord left on the dashboard in July", { {level,.75f},{w1,saw},{w2,moving},{players,3},{detune,14},{cutoff,1300},{res,.2f},{spitch,.22f},{srate,.5f},{tape,.9f},{drift,.9f},{aa,.2f},{ar,1.2f},{phase,.4f},{room,.35f} });
        add("Four Leaf Clover Comp", "Mellow poly keys for lazy Sundays", { {level,.8f},{w1,pulse_},{w2,tri_},{mix,.5f},{cutoff,950},{fenv,.4f},{fd,.6f},{fs,.15f},{ad,1.4f},{as_,.35f},{ar,.25f},{chorus,.35f},{trem,.25f},{tape,.25f},{room,.2f} });
        add("Lava Lamp", "Slow blobs of filter rising and falling", { {level,.8f},{w1,saw},{w2,saw},{tune,-12},{players,3},{detune,15},{cutoff,600},{res,.5f},{sfilt,.75f},{srate,.16f},{aa,.25f},{ar,1.5f},{phase,.5f},{drive,.2f},{room,.4f},{width,1.5f} });
        add("Pew Pew Perm", "Laser zaps in a silk shirt", { {level,.85f},{w1,pulse_},{w2,saw},{tune,12},{cutoff,160},{res,.8f},{fenv,.95f},{fa,.001f},{fd,.13f},{fs,0},{ad,.5f},{as_,0},{ar,.2f},{echo,.45f},{time_,1},{spring,.4f},{drive,.25f} });
        add("Saturn Doo-Wop", "Ooh voices arriving by spaceship", { {level,.85f},{w1,ooh},{w2,sine_},{tune,12},{mix,.35f},{players,3},{detune,10},{glide,.12f},{spitch,.10f},{srate,4.6f},{echo,.4f},{time_,5},{tape,.4f},{room,.45f},{aa,.05f},{ar,.8f} });
        add("Purple Beret Pads", "Purple, glossy, wide as the stage", { {level,.8f},{w1,pulse_},{w2,saw},{tune,12},{mix,.35f},{players,4},{detune,13},{cutoff,3600},{fenv,.2f},{aa,.03f},{ar,.6f},{chorus,.6f},{room,.35f},{width,1.5f} });
        add("Sticky Note", "Tiny plucky synth for counter-lines", { {level,.85f},{w1,saw},{w2,pulse_},{tune,12},{cutoff,500},{res,.35f},{fenv,.6f},{fd,.13f},{fs,0},{ad,.3f},{as_,0},{ar,.12f},{echo,.35f},{time_,3},{drive,.2f},{room,.15f} });
        lo = 41; hi = 72;
        add("Minor Eleven Cloud", "One key, one giant floating chord", { {level,.7f},{w1,saw},{w2,moving},{players,2},{detune,10},{chord,min11},{lag,.6f},{cutoff,1100},{fenv,.25f},{fa,.6f},{fd,1.5f},{aa,.1f},{ar,1.3f},{chorus,.6f},{room,.45f} });
        add("Sus Chord Situation", "One key that never quite resolves", { {level,.7f},{w1,pulse_},{w2,tri_},{chord,sus9},{lag,.25f},{cutoff,1700},{fenv,.3f},{fd,.5f},{fs,.3f},{ad,1.6f},{as_,.4f},{ar,.4f},{phase,.55f},{tape,.3f},{room,.25f} });
        add("Six Nine Slide", "One key of candlelight, gliding", { {level,.7f},{w1,tri_},{w2,saw},{mix,.3f},{chord,sixnine},{glide,.12f},{cutoff,1500},{aa,.03f},{ar,.6f},{chorus,.5f},{trem,.3f},{room,.3f} });
        lo = 48; hi = 84;
        add("Transistor Love Letter", "Small, sad, hissing radio synth", { {level,.8f},{w1,pulse_},{w2,tri_},{noise,.12f},{amp,1},{tape,.8f},{drift,.6f},{cutoff,2400},{spitch,.08f},{srate,4},{ar,.4f},{spring,.3f},{hum,.3f} });
        // ---- BASS
        g = "Bass"; lo = 24; hi = 55;
        add("Voodoo Low End", "Round, deep, just behind the drummer", { {klevel,.7f},{model,guitar},{bark,0},{bell,.05f},{angle,.8f},{decay,.35f},{sub,.45f},{cutoff,900},{drive,.25f},{ar,.06f},{solo,1},{tape,.2f},{room,.03f} });
        add("Mama's Fat Synth", "Three fat waves and a filter with hips", { {level,.8f},{w1,saw},{w2,pulse_},{detune,7},{sub,.45f},{solo,1},{glide,.04f},{cutoff,240},{res,.3f},{fenv,.55f},{fd,.28f},{fs,.25f},{drive,.35f},{ar,.07f},{room,0} });
        add("Flashlight Under Water", "The bubbling synth bass from the mothership", { {level,.85f},{w1,saw},{w2,saw},{detune,10},{solo,1},{glide,.05f},{cutoff,170},{res,.62f},{fenv,.72f},{fd,.22f},{fs,.1f},{drive,.35f},{ar,.06f},{chorus,.12f},{touch,.8f},{room,0} });
        add("Fretless Pocket", "Fretless, vocal, sliding into the note", { {klevel,.75f},{model,guitar},{bark,.1f},{bell,.15f},{angle,.45f},{decay,.55f},{level,.35f},{w1,tri_},{mix,0},{solo,1},{glide,.07f},{cutoff,1100},{drive,.2f},{chorus,.2f},{ar,.08f},{room,.05f} });
        add("Thump Therapy", "Slapped strings and a mean attitude", { {klevel,.85f},{model,clav},{bark,.5f},{bell,.85f},{knock,.7f},{decay,.4f},{sub,.35f},{drive,.35f},{solo,1},{ar,.03f},{touch,.85f},{cutoff,6500},{room,.02f} });
        add("Jackswing Boom", "Dancefloor bass, tight and rude", { {level,.8f},{w1,pulse_},{w2,saw},{mix,.35f},{sub,.5f},{cutoff,420},{res,.25f},{fenv,.5f},{fd,.12f},{fs,.12f},{ad,.5f},{as_,.5f},{ar,.05f},{drive,.4f},{solo,1},{room,0} });
        add("Two Turntables Sub", "Nothing but weight", { {level,.6f},{w1,sine_},{w2,sine_},{sub,.8f},{solo,1},{glide,.03f},{cutoff,500},{drive,.3f},{ar,.08f},{room,0},{tape,.15f} });
        add("Eight-Oh-Soul", "Long booming drop with warm tape around it", { {level,.6f},{w1,sine_},{w2,sine_},{sub,.75f},{knock,.8f},{klevel,.4f},{model,kalimba},{bell,.1f},{ad,3.2f},{as_,0},{ar,.35f},{drive,.45f},{tape,.3f},{solo,1},{glide,.05f},{cutoff,1200},{room,0} });
        add("Organ Pedal Pusher", "Left foot of the church", { {swell,.85f},{click,.4f},{d1,1},{d2,.35f},{d3,.75f},{sub,.35f},{drive,.3f},{solo,1},{cutoff,1600},{ar,.05f},{room,.08f} });
        add("Rubber Band Man", "Stretchy little bass that snaps back", { {level,.8f},{w1,tri_},{w2,pulse_},{mix,.4f},{cutoff,260},{res,.5f},{fenv,.6f},{fa,.03f},{fd,.18f},{fs,0},{ad,.7f},{as_,.3f},{solo,1},{glide,.08f},{drive,.3f},{ar,.06f},{room,0} });
        add("Fuzz Uncle", "Bass guitar with its collar on fire", { {klevel,.85f},{model,guitar},{bark,.8f},{bell,.4f},{sub,.4f},{drive,.8f},{amp,1},{solo,1},{ar,.05f},{decay,.5f},{room,.04f} });
        add("Upright Citizen", "Woody, dark, plucked with two fingers", { {klevel,.85f},{model,guitar},{bark,0},{bell,0},{angle,1},{knock,.6f},{decay,.22f},{sub,.25f},{cutoff,1000},{ar,.07f},{tape,.25f},{room,.14f},{solo,1} });
        add("Reed Between The Lines", "Electric piano left hand, growling", { {klevel,.9f},{model,reed},{bark,.8f},{bell,.1f},{sub,.3f},{drive,.4f},{cutoff,1700},{ar,.06f},{solo,1},{tape,.2f},{room,.03f} });
        add("Tine Bomb", "Electric piano bass that barks when you mean it", { {klevel,.9f},{model,tine},{bark,.85f},{bell,.2f},{angle,.55f},{sub,.3f},{drive,.35f},{cutoff,2600},{ar,.07f},{touch,.85f},{solo,1},{room,.03f} });
        add("Cosmic Slop Bucket", "Phased, wah'd, thoroughly filthy", { {level,.85f},{w1,saw},{w2,saw},{tune,-12},{solo,1},{wah,1},{phase,.6f},{drive,.6f},{cutoff,1300},{res,.3f},{fenv,.3f},{glide,.06f},{ar,.07f},{room,0} });
        add("Slow Jam Submarine", "Soft, sliding, felt before it's heard", { {level,.75f},{w1,tri_},{w2,sine_},{sub,.55f},{solo,1},{glide,.22f},{cutoff,380},{aa,.015f},{ar,.15f},{drive,.2f},{tape,.3f},{room,.02f} });
        add("Acid Jazz Hands", "Squelching sixteenth-note trouble", { {level,.85f},{w1,saw},{w2,saw},{solo,1},{glide,.05f},{cutoff,210},{res,.85f},{fenv,.7f},{fd,.16f},{fs,0},{drive,.45f},{touch,.95f},{ar,.04f},{room,0} });
        add("Bass Face", "Moving pulse with a chest cold", { {level,.8f},{w1,moving},{w2,moving},{detune,16},{sub,.5f},{solo,1},{cutoff,700},{res,.2f},{fenv,.3f},{fd,.4f},{drive,.5f},{ar,.08f},{chorus,.2f},{room,0} });
        add("Warped Record Bass", "Low end from a record that sat in the sun", { {klevel,.7f},{model,upright},{bark,.1f},{bell,0},{sub,.45f},{tape,.85f},{drift,.8f},{cutoff,700},{drive,.35f},{solo,1},{ar,.08f},{room,.02f} });
        add("Elephant In The Pocket", "Two octaves of slow heavy saw", { {level,.85f},{w1,saw},{w2,saw},{tune,-12},{detune,18},{sub,.4f},{solo,1},{glide,.09f},{cutoff,330},{res,.35f},{fenv,.35f},{fa,.05f},{fd,.6f},{drive,.65f},{ar,.1f},{room,.03f} });
        // ---- STRINGS
        g = "Strings"; lo = 43; hi = 88;
        add("Philly Curtain", "Big soulful section, curtains going up", { {level,.8f},{w1,bow},{w2,bow},{tune,12},{mix,.4f},{players,7},{detune,16},{aa,.09f},{ar,.55f},{cutoff,7500},{room,.38f},{width,1.4f},{touch,.7f} });
        add("Chicago Weather", "Eerie chamber strings from Chicago", { {level,.8f},{w1,bow},{w2,bow},{players,4},{detune,9},{aa,.16f},{ar,.8f},{cutoff,4200},{tape,.45f},{drift,.5f},{spring,.35f},{room,.35f} });
        add("Hot Buttered Bows", "Low, dark, dramatic, wearing chains", { {level,.8f},{w1,bow},{w2,bow},{tune,-12},{players,6},{detune,13},{aa,.12f},{ar,.7f},{cutoff,2400},{drive,.2f},{tape,.25f},{room,.4f} });
        add("Pizzicato Pocket", "Plucked strings, quick and neat", { {klevel,.7f},{model,guitar},{bell,.25f},{angle,.6f},{decay,.12f},{level,.55f},{w1,bow},{w2,bow},{players,3},{ad,.16f},{as_,0},{ar,.1f},{cutoff,4000},{room,.35f} });
        add("Sampled Off The Radio", "String loop with dust in the grooves", { {level,.8f},{w1,bow},{w2,bow},{tune,12},{players,5},{detune,18},{tape,1},{drift,.7f},{cutoff,2600},{hum,.25f},{amp,1},{aa,.05f},{ar,.3f},{drive,.3f},{room,.2f} });
        add("String Machine Sunset", "Seventies string machine, wide and swirly", { {level,.8f},{w1,saw},{w2,saw},{tune,12},{mix,.45f},{players,2},{detune,7},{cutoff,5200},{aa,.08f},{ar,.7f},{chorus,1},{phase,.35f},{room,.3f},{width,1.4f} });
        add("Lonely Cello", "One player, one light, one chair", { {level,.85f},{w1,bow},{w2,bow},{mix,0},{players,1},{solo,1},{glide,.07f},{cutoff,3200},{aa,.07f},{ar,.3f},{room,.42f},{touch,.85f} });
        add("Violins On The Roof", "High shimmer for the last chorus", { {level,.8f},{w1,bow},{w2,bow},{tune,12},{mix,.6f},{players,7},{detune,14},{aa,.22f},{ar,1},{cutoff,12000},{room,.5f},{width,1.6f} });
        add("Strings From The Deep", "Swells up out of nothing", { {level,.8f},{w1,bow},{w2,bow},{tune,-12},{players,6},{detune,20},{aa,1.4f},{ar,1.8f},{cutoff,500},{fenv,.55f},{fa,1.8f},{fd,3},{fs,.8f},{tape,.4f},{room,.5f} });
        add("Horns At Harlem Square", "Tight little brass section on the hits", { {level,.8f},{w1,horns},{w2,horns},{detune,11},{players,4},{cutoff,1600},{fenv,.5f},{fa,.02f},{fd,.3f},{fs,.45f},{aa,.012f},{ar,.1f},{drive,.18f},{room,.22f},{touch,.8f} });
        add("Muted Horn, Eyes Closed", "One trumpet, mute in, eyes closed", { {level,.85f},{w1,horns},{w2,pulse_},{mix,.2f},{solo,1},{glide,.05f},{cutoff,2200},{res,.42f},{fenv,.25f},{fa,.05f},{aa,.03f},{ar,.14f},{echo,.25f},{time_,5},{spring,.2f},{room,.3f} });
        add("Butter Horns", "Slow, soft low brass that breathes", { {level,.8f},{w1,horns},{w2,horns},{tune,-12},{players,4},{detune,9},{cutoff,900},{fenv,.3f},{fa,.18f},{fd,1},{fs,.6f},{aa,.07f},{ar,.35f},{tape,.2f},{room,.3f} });
        add("Harp On It", "Glassy plucks that roll like a harp", { {klevel,.85f},{model,guitar},{bark,0},{bell,.7f},{angle,.9f},{decay,.6f},{lag,.7f},{ar,1.2f},{room,.45f},{echo,.15f},{cutoff,9000} });
        add("Orchestra In A Shoebox", "Tiny strings, tiny amp, big feelings", { {level,.8f},{w1,bow},{w2,horns},{mix,.35f},{players,5},{detune,15},{amp,1},{tape,.6f},{spring,.4f},{aa,.04f},{ar,.3f},{drive,.25f},{trem,.2f} });
        add("Tremble And Rise", "Shivering bows, tension with nowhere to go", { {level,.8f},{w1,bow},{w2,bow},{tune,7},{mix,.35f},{players,6},{detune,22},{trem,.75f},{aa,.3f},{ar,.9f},{cutoff,5000},{phase,.3f},{room,.45f} });
        // ---- CHURCH
        g = "Church"; lo = 40; hi = 86;
        add("Offering Plate", "The Sunday organ: first drawbars out, slow spin", { {swell,.85f},{click,.4f},{d1,1},{d2,1},{d3,1},{spin,1},{drive,.2f},{room,.22f},{ar,.04f},{touch,.1f} });
        add("Take 'Em To Church", "Everything pulled, speaker flying, hands up", { {swell,.9f},{click,.5f},{d1,1},{d2,1},{d3,1},{d4,1},{d5,1},{d6,1},{d7,1},{d8,1},{d9,1},{spin,1},{fast,1},{drive,.5f},{room,.28f},{ar,.04f},{touch,.1f} });
        add("Quiet Prayer Drawbars", "Two soft stops under the preacher talking", { {swell,.8f},{click,.12f},{d1,.75f},{d2,0},{d3,1},{d4,.2f},{spin,1},{cutoff,2600},{room,.35f},{ar,.08f},{touch,.1f} });
        add("Smoke At The Jimmy", "Jazz organ with the percussion popping", { {swell,.85f},{click,.65f},{perc,.85f},{d1,1},{d2,1},{d3,1},{spin,0},{drive,.28f},{amp,1},{spring,.15f},{ar,.03f},{touch,.1f} });
        add("Shout Music", "Fast, hot and climbing", { {swell,.9f},{click,.6f},{perc,.4f},{d1,1},{d2,1},{d3,1},{d4,1},{d9,.8f},{spin,1},{fast,1},{drive,.62f},{room,.2f},{ar,.03f},{touch,.1f} });
        add("Mass Choir Ahh", "Forty robes taking a breath together", { {level,.85f},{w1,ahh},{w2,ahh},{tune,12},{mix,.35f},{players,7},{detune,22},{aa,.09f},{ar,.7f},{cutoff,9000},{room,.5f},{width,1.5f} });
        add("Humming In The Pews", "Low oohs from the back row", { {level,.85f},{w1,ooh},{w2,ooh},{tune,-12},{mix,.4f},{players,6},{detune,17},{aa,.14f},{ar,.9f},{cutoff,3000},{room,.5f},{tape,.2f} });
        add("Children's Choir", "Small bright voices, slightly late", { {level,.85f},{w1,ahh},{w2,ooh},{tune,12},{mix,.6f},{players,5},{detune,14},{lag,.35f},{aa,.06f},{ar,.6f},{cutoff,10000},{room,.45f} });
        lo = 41; hi = 72;
        add("Sunday Reharm", "One key: rolled gospel chord on piano and organ", { {klevel,.7f},{model,upright},{bark,.7f},{bell,.4f},{swell,.5f},{d1,.8f},{d3,1},{d4,.4f},{spin,1},{chord,sunday},{lag,.3f},{room,.3f} });
        add("Diminished Returns", "One key of the chord right before the good one", { {swell,.75f},{d1,1},{d2,.9f},{d3,1},{d4,.6f},{chord,dim},{lag,.2f},{spin,1},{fast,1},{drive,.35f},{room,.28f},{ar,.05f} });
        add("Altar Call Major Nine", "One key: choir and tines holding you up", { {klevel,.6f},{model,tine},{bell,.6f},{level,.5f},{w1,ooh},{mix,0},{players,2},{detune,14},{chord,maj9},{lag,.45f},{aa,.02f},{ar,1},{room,.5f},{chorus,.25f} });
        lo = 36; hi = 86;
        add("Fellowship Hall Piano", "The upright by the coffee urn", { {klevel,.9f},{model,upright},{bark,.6f},{bell,.45f},{knock,.4f},{detune,18},{drift,.4f},{spring,.18f},{room,.28f},{tape,.15f} });
        add("Piano And The Holy Ghost", "Bright piano with a choir behind the wall", { {klevel,.8f},{model,upright},{bark,.8f},{bell,.5f},{level,.42f},{w1,ahh},{w2,ooh},{tune,12},{players,4},{detune,18},{ar,.8f},{room,.5f} });
        lo = 48; hi = 86;
        add("Pipes Of Peace", "Tall pipe organ in a stone room", { {level,.7f},{w1,tri_},{w2,pulse_},{tune,12},{mix,.35f},{players,3},{detune,5},{swell,.6f},{click,0},{d1,.9f},{d3,1},{d4,.9f},{d6,.8f},{d9,.5f},{cutoff,6500},{aa,.03f},{ar,.4f},{room,.8f},{touch,.1f} });
        add("Tambourine Section", "Organ, claps of air, everybody standing", { {swell,.85f},{click,1},{perc,.7f},{d1,.8f},{d3,1},{d4,.8f},{d6,.6f},{noise,.10f},{trem,.4f},{spin,1},{fast,1},{drive,.4f},{room,.4f},{ar,.04f},{touch,.2f} });
        return v;
    }();
    return all;
}
inline Values valuesOf(int i) { Values v = initial(); for (auto& [k, x] : sounds()[size_t(i)].set) v[size_t(k)] = x; return v; }
inline float levelOf(int i) { return size_t(i) < std::size(levels) ? levels[i] : 1; }
}
