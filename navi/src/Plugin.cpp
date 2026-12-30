#include <juce_audio_utils/juce_audio_utils.h>
#include "BinaryData.h"
#include "Synth.h"
#include "Panel.h"
#include "Layout.h"
using namespace moon;
using juce::String;

constexpr int padFirst = panelCount, count = panelCount + 16 * padCount;
static bool isPad(int i) { return i >= padFirst; }
static int padParam(int pad, int what) { return padFirst + pad * padCount + what; }
static const PadInfo& padOf(int i) { return padInfo[(i - padFirst) % padCount]; }
static String idOf(int i) { return isPad(i) ? "pad" + String((i - padFirst) / padCount + 1) + padOf(i).id : String(info[i].id); }
static String nameOf(int i) { return isPad(i) ? "Pad " + String((i - padFirst) / padCount + 1) + " " + padOf(i).name : String(info[i].name); }
static const char* const waveNames[] { "Saw", "Pulse", "Triangle", "Sine" }; static const char* const typeNames[] { "Low 24 dB", "Low 12 dB", "Band", "High" };
static String show(int i, float v) {
    const auto n = juce::roundToInt(v); const auto sign = String(v > 0 ? "+" : "");
    if (isPad(i) && (i - padFirst) % padCount == pTone) return sign + String(juce::roundToInt(v * 100)) + "%";
    if (isPad(i) && (i - padFirst) % padCount == pPan) return std::abs(v) < .01f ? String("Center") : String(juce::roundToInt(std::abs(v) * 100)) + (v < 0 ? "% left" : "% right");
    if (i == wet) return n == 0 && v < .005f ? String("Totally dry") : v > .995f ? String("Swimming") : String(juce::roundToInt(v * 100)) + "% wet";
    switch (isPad(i) ? padOf(i).unit : info[i].unit) {
        case hertz: return v < 1000 ? String(n) + " Hz" : String(v / 1000, 1) + " kHz";
        case slowHz: return String(v, 1) + " Hz"; case seconds: return v < 1 ? String(v * 1000, v < .01f ? 1 : 0) + " ms" : String(v, 2) + " s";
        case semis: return sign + String(n) + " st"; case cents: return String(v, 1) + " ct"; case octs: return sign + String(v, 1) + " oct"; case people: return String(n) + (n == 1 ? " player" : " players");
        case db: return String(v, 1) + " dB"; case onoff: return v > .5f ? "On" : "Off"; case wave: return waveNames[juce::jlimit(0, 3, n)]; case ftype: return typeNames[juce::jlimit(0, 3, n)];
        case steps: return n < int(drumSounds().size()) ? String(drumSounds()[size_t(juce::jmax(0, n))].name) : "-"; case percent: break;
    }
    return String(juce::roundToInt(v * 100)) + "%";
}
static float parse(int i, const String& t) {
    const float v = t.getFloatValue(); const auto u = isPad(i) ? padOf(i).unit : info[i].unit; auto among = [&t, v](const char* const* names) { for (int k = 0; k < 4; ++k) if (t.trim().equalsIgnoreCase(names[k])) return float(k); return v; };
    if (isPad(i) && (i - padFirst) % padCount == pPan) return t.startsWithIgnoreCase("c") ? 0 : t.containsIgnoreCase("left") ? -v / 100 : v / 100;
    if (i == wet) return t.startsWithIgnoreCase("t") ? 0 : t.startsWithIgnoreCase("s") ? 1 : v / 100;
    switch (u) {
        case percent: return v / 100; case hertz: return t.containsIgnoreCase("k") ? v * 1000 : v; case seconds: return t.containsIgnoreCase("ms") ? v / 1000 : v; case onoff: return t.equalsIgnoreCase("on") ? 1.0f : t.equalsIgnoreCase("off") ? 0.0f : v;
        case wave: return among(waveNames); case ftype: return among(typeNames); case steps: if (const int n = drumNamed(t.trim().toRawUTF8()); n >= 0) return float(n); return v;
        case slowHz: case semis: case cents: case octs: case people: case db: break;
    }
    return v;
}
static const int allSounds = int(sounds().size()), numSounds = [] { int n = 0; for (auto& i : sounds()) n += *i.group != 0; return n; }(), numKits = int(kits().size());
using Values = std::array<float, size_t(count)>;
struct Scene { bool drums = false; int sound = 0, kit = 0; String mine; Values v {}; };                 // everything the instrument is set to at one moment

class MoonProcessor final : public juce::AudioProcessor {
public:
    MoonProcessor() : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), state(*this, nullptr, "Moon", layout()) {
        for (int i = 0; i < count; ++i) raw[size_t(i)] = state.getRawParameterValue(idOf(i)); live.layers.reserve(3);
    }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
        juce::AudioProcessorValueTreeState::ParameterLayout l; const auto first = panelOf(sounds()[0]);
        for (int i = 0; i < count; ++i) {
            const bool q = isPad(i); const int k = q ? (i - padFirst) % padCount : 0, pad = q ? (i - padFirst) / padCount : 0; const float lo = q ? padInfo[k].lo : info[i].lo, hi = q ? padInfo[k].hi : info[i].hi, mid = q ? padInfo[k].mid : info[i].mid; const Unit u = q ? padInfo[k].unit : info[i].unit;
            juce::NormalisableRange<float> range(lo, hi); const bool whole = u == onoff || u == wave || u == ftype || u == people || u == steps || i == range2; if (whole) range.interval = 1; else if (mid > lo && mid < hi) range.setSkewForCentre(mid);
            const float start = !q ? (isDrumControl(i) || isHis(i) ? info[i].start : first[size_t(i)]) : k == pSound ? float(drumNamed(kits()[0].pads[size_t(pad)])) : padInfo[k].start;
            l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(idOf(i), 1), nameOf(i), range, start, juce::AudioParameterFloatAttributes().withAutomatable(k != pSound || !q).withStringFromValueFunction([i](float v, int) { return show(i, v); }).withValueFromStringFunction([i](const String& t) { return parse(i, t); })));
        }
        return l;
    }
    void prepareToPlay(double rate, int) override { sr = rate; synth.prepare(rate); drums.prepare(rate); chosen = -1; quietSynth = quietDrums = 1e9; push(); foot = false; wasHeld = hold; synth.pedal(hold); gain = target(); ready = true; }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override { return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals quiet; const int n = audio.getNumSamples(); audio.clear(); if (!ready || audio.getNumChannels() < 2) return; if (n > 0) keys.processNextMidiBuffer(midi, 0, n, true); push();
        auto *l = audio.getWritePointer(0), *r = audio.getWritePointer(1); int at = 0;
        const bool d = drumSide; if (d != wasDrums) { if (wasDrums) drums.allOff(); else { synth.allOff(); synth.pedal(foot || hold); } wasDrums = d; }
        const bool h = hold; if (h != wasHeld) { wasHeld = h; synth.pedal(foot || h); } const auto stop = [&] { synth.hush(); synth.pedal(foot || hold); drums.hush(); }; if (panic.exchange(false)) { foot = false; stop(); }
        for (const auto m : midi) {
            const int to = juce::jlimit(at, n, m.samplePosition); play(l + at, r + at, to - at); at = to; const auto e = m.getMessage();
            if (e.isNoteOn()) { if (d) { drums.noteOn(e.getNoteNumber(), e.getFloatVelocity()); quietDrums = 0; } else { synth.noteOn(e.getNoteNumber(), e.getFloatVelocity()); quietSynth = 0; } }
            else if (e.isNoteOff()) { if (!d) synth.noteOff(e.getNoteNumber()); }
            else if (e.isAllSoundOff()) stop(); else if (e.isAllNotesOff()) { synth.allOff(); drums.allOff(); foot = false; synth.pedal(h); }
            else if (e.isSustainPedalOn() || e.isSustainPedalOff()) { foot = e.isSustainPedalOn(); synth.pedal(foot || h); }
            else if (e.isPitchWheel()) synth.pitchBend(float(e.getPitchWheelValue() - 8192) / 4096.0f);
            else if (e.isController() && e.getControllerNumber() == 1) synth.wheel(float(e.getControllerValue()) / 127.0f);
            else if (e.isChannelPressure()) synth.wheel(float(e.getChannelPressureValue()) / 127.0f);
        }
        play(l + at, r + at, n - at); if (n == 0) return;
        const float g = target(), step = (g - gain) / float(n); float peak = 0;
        for (int i = 0; i < n; ++i) { gain += step; for (auto* x : { l + i, r + i }) { const float y = *x * gain, a = std::abs(y); *x = a < .8f ? y : std::copysign(.8f + .2f * std::tanh((a - .8f) * 5), y); } peak = juce::jmax(peak, std::abs(l[i])); if ((++tick & 1) == 0) { scope[size_t(scopeAt)] = (l[i] + r[i]) * .5f; scopeAt = (scopeAt + 1) % int(scope.size()); } }
        gain = g; loud = peak; for (int p = 0; p < 16; ++p) glow[size_t(p)] = drums.glow(p);
    }
    void processBlockBypassed(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override { processBlock(audio, midi); audio.clear(); loud = 0; for (auto& x : glow) x = 0; }   // still hears keys being let go, so nothing sticks
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const String getName() const override { return JucePlugin_Name; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return numSounds + numKits; } int getCurrentProgram() override { return drumSide ? numSounds + kit.load() : sound < numSounds ? sound.load() : 0; }
    const String getProgramName(int i) override { return juce::isPositiveAndBelow(i, numSounds) ? sounds()[size_t(i)].name : juce::isPositiveAndBelow(i - numSounds, numKits) ? String("Kit: ") + kits()[size_t(i - numSounds)].name : String(); }
    void changeProgramName(int, const String&) override {}
    void setCurrentProgram(int i) override { if (juce::isPositiveAndBelow(i, numSounds + numKits)) { Scene s = now(); s.mine = {}; if (i < numSounds) start(s, i); else startKit(s, i - numSounds); load(s); } }
    static void start(Scene& s, int i) { s.drums = false; s.sound = i; const auto p = panelOf(sounds()[size_t(i)]); for (int k = 0; k < panelCount; ++k) if (!isHis(k) && !isDrumControl(k)) s.v[size_t(k)] = p[size_t(k)]; }
    static void startKit(Scene& s, int i) { s.drums = true; s.kit = i; const auto& k = kits()[size_t(i)]; s.v[rsize] = info[rsize].start; s.v[punch] = k.punch; s.v[grit] = k.grit; for (int p = 0; p < 16; ++p) { for (int w = 0; w < padCount; ++w) s.v[size_t(padParam(p, w))] = padInfo[w].start; s.v[size_t(padParam(p, pSound))] = float(drumNamed(k.pads[size_t(p)])); } }
    Scene now() const { Scene s { drumSide, sound, kit, mine(), {} }; for (int i = 0; i < count; ++i) s.v[size_t(i)] = value(i); return s; }
    void load(const Scene& s) {
        busy = true; for (int k = 0; k < count; ++k) if (!isHis(k)) { auto* p = param(k); const float x = p->convertTo0to1(s.v[size_t(k)]); if (std::abs(p->getValue() - x) > 1e-6f) p->setValueNotifyingHost(x); }
        sound = s.sound; kit = s.kit; drumSide = s.drums; setMine(s.mine); busy = false; ++version;
    }
    void side(bool d) { if (d != drumSide) { drumSide = d; setMine({}); ++version; } }

    // His own sounds: one small file each, in the standard Mac preset folder, so plugin updates never touch them
    struct Saved { String name; Scene scene; juce::File file; };
    static juce::File folder() {
        const auto home = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
       #if JUCE_MAC
        return home.getChildFile("Audio/Presets/TC").getChildFile(JucePlugin_Name);
       #else
        return home.getChildFile("TC").getChildFile(JucePlugin_Name);
       #endif
    }
    static void write(juce::XmlElement& x, const Scene& s) { x.setAttribute("side", s.drums ? "drums" : "synth"); x.setAttribute("sound", sounds()[size_t(s.sound)].name); x.setAttribute("kit", kits()[size_t(s.kit)].name); for (int i = 0; i < count; ++i) { if (isPad(i) && (i - padFirst) % padCount == pSound) x.setAttribute(idOf(i), drumSounds()[size_t(juce::jlimit(0, int(drumSounds().size()) - 1, int(s.v[size_t(i)])))].name); else x.setAttribute(idOf(i), double(s.v[size_t(i)])); } }   // by name, so sounds can be added or reordered later
    static bool read(const juce::XmlElement& x, Scene& s) {
        bool known = false; for (int i = 0; i < allSounds; ++i) if (x.getStringAttribute("sound") == sounds()[size_t(i)].name) { s.sound = i; known = true; } for (int i = 0; i < numKits; ++i) if (x.getStringAttribute("kit") == kits()[size_t(i)].name) s.kit = i;
        s.drums = x.getStringAttribute("side") == "drums"; if (!known) { s.sound = 0; } start(s, s.sound); const bool d = x.getStringAttribute("side") == "drums"; startKit(s, s.kit); s.drums = d;
        for (int i = 0; i < count; ++i) if (x.hasAttribute(idOf(i))) { const float lo = isPad(i) ? padOf(i).lo : info[i].lo, hi = isPad(i) ? padOf(i).hi : info[i].hi; const auto t = x.getStringAttribute(idOf(i)); float v = float(x.getDoubleAttribute(idOf(i))); if (isPad(i) && (i - padFirst) % padCount == pSound) { const int n = drumNamed(t.toRawUTF8()); if (n < 0) continue; v = float(n); } if (std::isfinite(v)) s.v[size_t(i)] = juce::jlimit(lo, hi, v); }
        return known;
    }
    static std::vector<Saved> saved() {
        std::vector<Saved> all; for (const auto& f : folder().findChildFiles(juce::File::findFiles, false, "*.sound")) if (const auto x = juce::parseXML(f); x && x->hasTagName("Sound")) { Saved s { x->getStringAttribute("name", f.getFileNameWithoutExtension()), {}, f }; read(*x, s.scene); s.scene.mine = s.name; all.push_back(s); }
        std::sort(all.begin(), all.end(), [](const Saved& a, const Saved& b) { return a.name.compareNatural(b.name) < 0; }); return all;
    }
    static String tidy(const String& n) { return n.trim().substring(0, 28).trim(); }
    static juce::File taken(const String& n) { for (auto& s : saved()) if (s.name.equalsIgnoreCase(n)) return s.file; return {}; }
    String save(const String& wanted, bool replace) {   // a name already in use gets a number, unless he chose to replace that sound
        String name = tidy(wanted); if (name.isEmpty()) return {}; auto file = replace ? taken(wanted.trim()) : juce::File(); if (file != juce::File()) name = wanted.trim();
        if (file == juce::File()) { const auto first = name; for (int n = 2; taken(name) != juce::File(); ++n) { const auto tail = " " + String(n); name = first.substring(0, 28 - tail.length()).trim() + tail; } const auto legal = juce::File::createLegalFileName(name).trimCharactersAtStart("."); file = folder().getNonexistentChildFile(legal.isEmpty() ? String("Sound") : legal, ".sound", false); }
        juce::XmlElement x("Sound"); x.setAttribute("name", name); write(x, now()); if (!folder().createDirectory() || !x.writeTo(file)) return {}; setMine(name); return name;
    }
    bool rename(const String& old, const String& wanted) {
        const auto name = tidy(wanted); const auto file = taken(old), other = taken(name); if (name.isEmpty() || file == juce::File() || (other != juce::File() && other != file)) return false;
        const auto x = juce::parseXML(file); if (!x) return false; x->setAttribute("name", name); if (!x->writeTo(file)) return false; for (auto& m : past) if (m.mine == old) m.mine = name; if (mine() == old) setMine(name); return true;
    }
    static constexpr const char* unnamed = " Untitled";   // a shuffled sound, until he saves it. Real names never start with a space
    void shuffle() {
        auto& q = juce::Random::getSystemRandom(); Scene s = now(); auto nudge = [&](int k, float octaves) { auto& v = s.v[size_t(k)]; v = juce::jlimit(info[k].lo, info[k].hi, v * std::exp2((q.nextFloat() * 2 - 1) * octaves)); }; auto add = [&](int k, float most) { auto& v = s.v[size_t(k)]; v = juce::jlimit(info[k].lo, info[k].hi, v + (q.nextFloat() * 2 - 1) * most); };
        if (!s.drums) {
            start(s, q.nextInt(numSounds)); nudge(cutoff, 1.1f); nudge(ad, 1); nudge(ar, 1); nudge(fd, 1.2f); nudge(detune, 1); nudge(time_, .6f); add(res, .3f); add(fenv, 1.2f); add(pw, .2f); add(pwm, .3f); add(mix2, .3f); add(sub, .25f); add(chorus, .35f); add(drive, .3f); if (q.nextInt(4) == 0) s.v[lfoCut] = q.nextFloat() * .6f; if (q.nextInt(6) == 0) s.v[xmod] = q.nextFloat() * .5f; if (q.nextInt(4) == 0) s.v[trem] = q.nextFloat() * .6f; if (q.nextInt(5) == 0) s.v[air] = q.nextFloat() * .5f; if (q.nextInt(3) == 0) s.v[wave1] = float(q.nextInt(3)); if (q.nextInt(3) == 0) s.v[wave2] = float(q.nextInt(4)); if (q.nextInt(4) == 0) s.v[range2] = float((q.nextInt(4) - 2) * 12 + (q.nextInt(3) == 0 ? 7 : 0)); if (q.nextInt(6) == 0) s.v[type_] = float(q.nextInt(3)); if (q.nextInt(5) == 0) s.v[wah] = q.nextFloat(); s.v[range2] = juce::jlimit(-24.0f, 24.0f, s.v[range2]);
        } else for (int p = 0; p < 16; ++p) {   // each pad borrows from the same spot of another kit, so a kick stays a kick
            auto& v = s.v[size_t(padParam(p, pSound))]; v = float(drumNamed(kits()[size_t(q.nextInt(numKits))].pads[size_t(p)])); s.v[size_t(padParam(p, pTune))] = float(q.nextInt(9) - 4); s.v[size_t(padParam(p, pDecay))] = std::exp2(q.nextFloat() * 1.4f - .8f); s.v[size_t(padParam(p, pTone))] = q.nextFloat() * .6f - .3f; }
        s.mine = unnamed; load(s);
    }
    std::vector<Scene> past;   // undo: how everything stood before each change he makes
    static bool alike(const Scene& a, const Scene& b) { return a.drums == b.drums && a.sound == b.sound && a.kit == b.kit && a.mine == b.mine && a.v == b.v; }
    void remember() { const auto s = now(); if (!past.empty() && alike(past.back(), s)) return; if (past.size() >= 100) past.erase(past.begin()); past.push_back(s); }
    bool undo() { while (!past.empty()) { const auto s = past.back(); past.pop_back(); if (alike(s, now())) continue; load(s); for (int k : { int(wet), int(volume) }) param(k)->setValueNotifyingHost(param(k)->convertTo0to1(s.v[size_t(k)])); return true; } return false; }
    String mine() const { const juce::ScopedLock l(nameLock); return mineName; } void setMine(const String& n) { const juce::ScopedLock l(nameLock); mineName = n; }
    void getStateInformation(juce::MemoryBlock& d) override { juce::XmlElement x("Moon"); write(x, now()); x.setAttribute("mine", mine()); x.setAttribute("window", width); copyXmlToBinary(x, d); }
    void setStateInformation(const void* d, int n) override {
        const auto x = getXmlFromBinary(d, n); if (!x || !x->hasTagName("Moon")) return; Scene s = now(); const bool known = read(*x, s); s.mine = x->getStringAttribute("mine"); if (!known && s.mine.isEmpty()) s.mine = x->getStringAttribute("sound"); width = juce::jlimit(700, 3000, x->getIntAttribute("window", width)); load(s); for (int k : { int(wet), int(volume) }) param(k)->setValueNotifyingHost(param(k)->convertTo0to1(s.v[size_t(k)]));
    }
    float value(int i) const { return *raw[size_t(i)]; } juce::RangedAudioParameter* param(int i) const { return state.getParameter(idOf(i)); }
    juce::AudioProcessorValueTreeState state; juce::MidiKeyboardState keys; std::atomic<bool> drumSide { false }, hold { false }, panic { false }; std::atomic<int> sound { 0 }, kit { 0 }, version { 0 }; std::array<std::atomic<float>, 16> glow {}; std::array<std::atomic<float>, 512> scope {}; std::atomic<int> scopeAt { 0 }; std::atomic<float> loud { 0 }; int width = 1200;
private:
    float target() const { return juce::Decibels::decibelsToGain(value(volume), info[volume].lo); }
    void play(float* l, float* r, int n) {   // a side that has gone quiet, echoes and all, costs nothing
        if (n <= 0) return; const double tail = sr * 9;
        if (quietSynth < tail) { synth.render(l, r, n); quietSynth = synth.silent() ? quietSynth + n : 0; }
        if (quietDrums < tail) for (int at = 0; at < n;) { float a[256], b[256]; const int k = juce::jmin(256, n - at); drums.render(a, b, k); for (int i = 0; i < k; ++i) { l[at + i] += a[i]; r[at + i] += b[i]; } quietDrums = drums.silent() ? quietDrums + k : 0; at += k; }
    }
    void push() {   // the panel to the engine
        if (busy) return; Panel p; for (size_t i = 0; i < panelCount; ++i) p[i] = *raw[i]; const int s = sound; const bool fresh = s != chosen; const float w = p[wet] * 2;
        if (fresh) { chosen = s; base = panelOf(sounds()[size_t(s)]); } if (fresh || p != shown) { turned(sounds()[size_t(s)], base, p, live); if (fresh) synth.choose(live); else synth.turn(live); shown = p; }
        synth.wet = w; drums.wet = w; drums.room = kits()[size_t(kit.load())].room; drums.size = p[rsize]; drums.punch = p[punch]; drums.grit = p[grit]; const int most = int(drumSounds().size()) - 1;
        for (int k = 0; k < 16; ++k) { auto at = [&](int i) { return raw[size_t(padParam(k, i))]->load(); }; drums.pads[size_t(k)] = { juce::jlimit(0, most, juce::roundToInt(at(pSound))), at(pTune), at(pDecay), at(pTone), at(pLevel), at(pPan) }; }
    }
    juce::CriticalSection nameLock; String mineName; std::array<std::atomic<float>*, size_t(count)> raw {}; std::atomic<bool> busy { false }; Synth synth; Drums drums; Instrument live; Panel base {}, shown {}; int chosen = -1; bool wasDrums = false, wasHeld = false, foot = false, ready = false; double sr = 48000, quietSynth = 1e9, quietDrums = 1e9; float gain = 1; unsigned tick = 0;
};

static juce::Font type(float px, bool bold = true) {   // Helvetica comes with every Mac, so it is used from there and never packed into the plugin
   #if JUCE_MAC
    const char* const face = "Helvetica";
   #else
    const char* const face = "Nimbus Sans";
   #endif
    return juce::Font(juce::FontOptions(face, bold ? "Bold" : "Regular", px)).withPointHeight(px * .92f);
}
using Pt = juce::Point<float>;
// The machine is drawn at an angle. A View turns a spot on one of its two flat faces, and a height above it, into a place on the picture
struct View {
    const float (*m)[4];
    Pt at(float x, float y, float z = 0) const { const auto row = [&](int i) { return m[i][0] * x + m[i][1] * y + m[i][2] * z + m[i][3]; }; const float w = row(2); return { row(0) / w, row(1) / w }; }
    juce::AffineTransform stand(float x, float y, float z = 0) const { const auto c = at(x, y, z), u = at(x + 1, y, z) - at(x - 1, y, z), v = at(x, y + 1, z) - at(x, y - 1, z); return { u.x / 2, v.x / 2, c.x, u.y / 2, v.y / 2, c.y }; }   // for writing on it
    juce::Path box(float x0, float y0, float x1, float y1, float z, float base) const {   // the outline of a block: its top, plus the front you can see
        juce::Path p; p.startNewSubPath(at(x0, y0, z)); for (auto q : { at(x1, y0, z), at(x1, y1, z), at(x1, y1, base), at(x0, y1, base), at(x0, y1, z) }) p.lineTo(q); p.closeSubPath(); return p;
    }
    Pt flat(Pt q, float z) const { float x = 640, y = 400; for (int i = 0; i < 12; ++i) { const auto t = stand(x, y, z), b = t.inverted(); const auto d = q.transformedBy(b); x += d.x; y += d.y; } return { x, y }; }   // and back again
};
static const View panel { panelView }, deck { deckView };
static void write(juce::Graphics& g, const View& v, const String& t, float x, float y, float z, float w, float px, juce::Colour c, juce::Justification how = juce::Justification::centred, bool bold = true, float space = 0) {
    juce::Graphics::ScopedSaveState keep(g); g.addTransform(v.stand(x, y, z)); g.setColour(c); g.setFont(type(px, bold).withExtraKerningFactor(space)); const float left = how.testFlags(juce::Justification::left) ? 0 : how.testFlags(juce::Justification::right) ? -w : -w / 2;
    juce::GlyphArrangement a; a.addFittedText(g.getCurrentFont(), t, left, -px, w, px * 2, how, 1, .6f); a.draw(g);
}
static const juce::Colour lilac { 0xffd9ccff }, dusk { 0xff9a8ad6 }, amber { 0xffe09a3e }, crt { 0xffffc98a }, crtDim { 0xffc98f55 }, bone { 0xfff3eee2 }, violet { 0xffa06bff }, ink { 0xff17131f };

constexpr float knobTop(Look l) { return l == Look::big ? .252f : .445f; }

// A knob, a fader or the ember. Bodies are in the picture already; this draws the pointer, the lights and the moving cap, and follows the mouse
struct Dial final : juce::Slider {
    Dial(const Spot& s, const juce::Image& caps, bool middle) : spot(s), sheet(caps), centred(middle) {
        setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0); setScrollWheelEnabled(true); setPopupMenuEnabled(false); onValueChange = [this] { if (touched && (isMouseOverOrDragging() || held)) touched(); };
        juce::Rectangle<float> r; bool first = true; const auto grow = [&](Pt p) { const juce::Rectangle<float> q(p.x, p.y, .01f, .01f); r = first ? q : r.getUnion(q); first = false; };
        if (s.look == Look::slider) { for (float x : { -16.0f, 16.0f }) for (float y : { s.y0 - 8, s.y1 + 8 }) for (float z : { 0.0f, .27f }) grow(panel.at(s.x + x, y, z)); for (auto& c : capAt[s.cap]) { grow({ c[0], c[1] }); grow({ c[0] + float(capW), c[1] + float(capH) }); } }
        else { const float a = s.look == Look::big ? 47.0f : 33.0f; for (int k = 0; k < 24; ++k) for (float z : { 0.0f, .3f }) grow(panel.at(s.x + a * std::cos(float(k) * .2618f), middle_() + a * std::sin(float(k) * .2618f), z)); }
        setBounds(r.expanded(1).getSmallestIntegerContainer());
    }
    ~Dial() override { if (held && drag) drag(false); }   // the window can close in the middle of a turn
    std::function<void()> touched, remember; std::function<void(bool)> drag; Spot spot; bool asleep = false;
    float middle_() const { return (spot.y0 + spot.y1) / 2; } float capY(float v) const { return spot.y1 - 10 - (spot.y1 - spot.y0 - 20) * v; }
    bool hitTest(int x, int y) override { const auto q = panel.flat({ float(x + getX()), float(y + getY()) }, spot.look == Look::slider ? .1f : .2f); return spot.look == Look::slider ? std::abs(q.x - spot.x) <= juce::jmin(14.0f, spot.w / 2) && q.y > spot.y0 - 10 && q.y < spot.y1 + 8 : q.getDistanceFrom({ spot.x, middle_() }) < (spot.look == Look::big ? 46 : 32); }
    void mouseEnter(const juce::MouseEvent& e) override { Slider::mouseEnter(e); if (touched) touched(); repaint(); }
    void mouseExit(const juce::MouseEvent& e) override { Slider::mouseExit(e); repaint(); }
    void mouseDown(const juce::MouseEvent& e) override { if (remember) remember(); from = e.position; was = valueToProportionOfLength(getValue()); held = true; if (drag) drag(true); }
    void mouseDrag(const juce::MouseEvent& e) override { if (!held) return; const double up = double(from.y - e.position.y), px = spot.look == Look::slider ? up : up + double(e.position.x - from.x) * .6; from = e.position; was = juce::jlimit(0.0, 1.0, was + px / (spot.look == Look::slider ? 64 : 170) * (e.mods.isShiftDown() ? .15 : 1)); setValue(proportionOfLengthToValue(was), juce::sendNotificationSync); }
    void mouseUp(const juce::MouseEvent&) override { if (held && drag) drag(false); held = false; repaint(); }
    void mouseDoubleClick(const juce::MouseEvent&) override { if (isDoubleClickReturnEnabled()) { if (drag && !held) drag(true); setValue(getDoubleClickReturnValue(), juce::sendNotificationSync); if (drag && !held) drag(false); was = valueToProportionOfLength(getValue()); } }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { const auto t = juce::Time::getMillisecondCounter(); if (remember && t - lastWheel > 600) remember(); lastWheel = t; if (getInterval() < 1) { Slider::mouseWheelMove(e, w); return; }   // one undo per scroll
        swipe += (std::abs(w.deltaX) > std::abs(w.deltaY) ? -w.deltaX : w.deltaY) * (w.isReversed ? -1.0f : 1.0f); if (std::abs(swipe) < .12f) return; if (drag && !held) drag(true); setValue(getValue() + (swipe > 0 ? 1 : -1), juce::sendNotificationSync); if (drag && !held) drag(false); swipe = 0; }
    void valueChanged() override { repaint(); }
    void paint(juce::Graphics& g) override {
        g.addTransform(juce::AffineTransform::translation(float(-getX()), float(-getY()))); const float v = float(valueToProportionOfLength(getValue())), cy = middle_(); const bool hot = (isMouseOver() || held) && !asleep; const auto lamp = hot ? amber.brighter(.35f) : amber;
        if (spot.look == Look::slider) {   // the cap was photographed at five heights: take the nearest, and lay it exactly where the value is
            const float y = capY(v); const int k = juce::jlimit(0, capSteps - 1, juce::roundToInt(v * float(capSteps - 1))); const auto& c = capAt[spot.cap][k]; const auto there = panel.stand(spot.x, capY(float(k) / float(capSteps - 1)), .14f), here = panel.stand(spot.x, y, .14f);
            if (!asleep && spot.y1 - 6 - y > 9) { g.setColour(lamp.withAlpha(hot ? 1.0f : .8f)); g.drawLine({ panel.at(spot.x, y + 7, .008f), panel.at(spot.x, spot.y1 - 3, .008f) }, 2.0f); }
            juce::Graphics::ScopedSaveState keep(g); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.setOpacity(asleep ? .4f : 1); g.addTransform(there.inverted().followedBy(here)); g.reduceClipRegion(juce::Rectangle<float>(c[0], c[1], float(capW), float(capH)).getSmallestIntegerContainer()); g.drawImageTransformed(sheet, juce::AffineTransform::scale(.5f).translated(c[0] - float(k * capW), c[1] - float(spot.cap * capH)));
            if (hot) { g.setColour(juce::Colours::white.withAlpha(.9f)); g.drawLine({ panel.at(spot.x - 8, capY(float(k) / float(capSteps - 1)), .277f), panel.at(spot.x + 8, capY(float(k) / float(capSteps - 1)), .277f) }, 2); } return;
        }
        const bool large = spot.look == Look::big; const float r = large ? 27.0f : 20.0f, z = knobTop(spot.look); const auto around = [&](float q, float t, float h) { const float a = juce::degreesToRadians(large ? 130.0f + 280 * t : 135.0f + 270 * t); return panel.at(spot.x + q * std::cos(a), cy + q * std::sin(a), h); };
        const float zero = centred ? .5f : 0, lo = juce::jmin(v, zero) - .001f, hi = juce::jmax(v, zero) + .001f; const int dots = large ? 30 : 10;   // lights up to where it stands. A knob with a middle lights up from the middle
        if (!asleep) for (int i = 0; i <= dots; ++i) { const float t = float(i) / float(dots); if (t < lo || t > hi) continue; g.setColour(lamp); if (large) g.drawLine({ around(41.9f, t, .004f), around(i % 5 ? 44.3f : 46.1f, t, .004f) }, 1.6f); else g.fillEllipse(juce::Rectangle<float>(3.2f, 3.2f).withCentre(around(29, t, .003f))); }
        if (large) { const Pt a = around(30.3f, v, z), b = around(35.8f, v, z); g.setColour(amber.withAlpha(.4f)); g.drawLine({ a, b }, 6); g.setColour(asleep ? juce::Colour(0xff6b6470) : lamp); g.drawLine({ a, b }, 3.2f); return; }
        const auto dead = juce::Colour(0xff5b5663); g.setColour(asleep ? dead : hot ? juce::Colour(0xffa85a10) : ink); g.drawLine({ around(2, v, z), around(14.4f, v, z) }, 2.6f); g.setColour(asleep ? dead : hot ? lamp : bone); g.drawLine({ around(16, v, z - .06f), around(20, v, z - .06f) }, 2.6f);
    }
private:
    juce::Image sheet; bool centred = false; Pt from; double was = 0; bool held = false; float swipe = 0; juce::uint32 lastWheel = 0;
};

class Face final : public juce::Component, private juce::Timer {
public:
    explicit Face(MoonProcessor& pr) : p(pr) {
        loadPictures(); setSize(panelW, panelH); setWantsKeyboardFocus(true); setOpaque(true);
        naming.setFont(type(20)); naming.setInputRestrictions(28); naming.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff140d08)); naming.setColour(juce::TextEditor::textColourId, crt); naming.setColour(juce::TextEditor::highlightColourId, juce::Colour(0xff7a4a16)); naming.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white); naming.setColour(juce::CaretComponent::caretColourId, crt); naming.setColour(juce::TextEditor::outlineColourId, amber); naming.setColour(juce::TextEditor::focusedOutlineColourId, amber); naming.setSelectAllWhenFocused(true); naming.onReturnKey = [this] { finish(true); }; naming.onEscapeKey = [this] { finish(false); }; naming.onFocusLost = [this] { finish(false); }; addChildComponent(naming); naming.setBounds(0, 0, 290, 30); naming.setTransform(juce::AffineTransform::translation(-145, -15).followedBy(panel.stand(glassX - 3, glassY + 6, .162f)));
        menus.setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff1d1233)); menus.setColour(juce::PopupMenu::textColourId, lilac); menus.setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff5a2fa8)); menus.setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white); menus.setColour(juce::PopupMenu::headerTextColourId, amber);
        rebuild(); startTimerHz(30);
    }
    ~Face() override { for (int n : { mouseNote, strumNote }) if (n >= 0) p.keys.noteOff(1, n, 0); for (auto& r : ringing) p.keys.noteOff(1, r.first, 0); }
    void strike(int n, float vel) { ringing.erase(std::remove_if(ringing.begin(), ringing.end(), [n](const auto& r) { return r.first == n; }), ringing.end()); p.keys.noteOn(1, n, vel); }   // struck again, it isn't cut short by the time left from before
    enum Art { aSynth, aSynthLit, aDrums, aDrumsLit, aHot, aSpin, aCaps, aBlack, aCool, artCount };
    void loadPictures() {   // unpacked once and shared by every open Navi window
        static const char* const files[] { "synth_jpg", "synthlit_jpg", "drums_jpg", "drumslit_jpg", "hot_jpg", "spin_jpg", "caps_png", "black_jpg", "cool_jpg" };
        for (int i = 0; i < artCount; ++i) {
            const auto key = juce::int64(0x6e61766900) + i; art[i] = juce::ImageCache::getFromHashCode(key); if (art[i].isValid()) continue; int n = 0; const auto* d = BinaryData::getNamedResource(files[i], n); if (!d) { jassertfalse; continue; } auto im = juce::SoftwareImageType().convert(juce::ImageFileFormat::loadFrom(d, size_t(n)));
            if (i == aHot) { im = im.convertedToFormat(juce::Image::ARGB); print(im, { -hotArea.x0, -hotArea.y0 }, false); int k = 0; const auto* q = BinaryData::getNamedResource("hotmask_png", k); const auto mask = juce::SoftwareImageType().convert(juce::ImageFileFormat::loadFrom(q, size_t(k)).rescaled(im.getWidth(), im.getHeight())).convertedToFormat(juce::Image::RGB); juce::Image::BitmapData a(im, juce::Image::BitmapData::readWrite); const juce::Image::BitmapData b(mask, juce::Image::BitmapData::readOnly); for (int y = 0; y < im.getHeight(); ++y) for (int x = 0; x < im.getWidth(); ++x) a.setPixelColour(x, y, a.getPixelColour(x, y).withAlpha(b.getPixelColour(x, y).getRed())); }
            else if (i <= aDrumsLit) print(im, {}, i >= aDrums);
            art[i] = juce::NativeImageType().convert(im); juce::ImageCache::addImageToCache(art[i], key);
        }
    }
    static void print(juce::Image& im, Pt shift, bool kit) {   // all lettering, set in the Mac's own Helvetica
        juce::Graphics g(im); g.addTransform(juce::AffineTransform::translation(shift).scaled(2));
        const auto label = [&g](const String& t, float x, float y, float w, float px, float space = 0) { write(g, panel, t, x + .7f, y + .9f, .004f, w, px, juce::Colour(0xff1d0d45).withAlpha(.75f), juce::Justification::centred, true, space); write(g, panel, t, x, y, .004f, w, px, bone, juce::Justification::centred, true, space); };
        const auto strips = [&](const auto& all) { for (auto& t : all) write(g, panel, t.text, (t.x0 + t.x1) / 2, t.y, .014f, t.x1 - t.x0 - 6, 11, bone); }; const auto spots = [&](const auto& all) { for (auto& s : all) { label(s.label, s.x, s.look == Look::knob ? (s.y0 + s.y1) / 2 + 41 : s.y1 + 11, s.w - 2, s.w < 46 ? 9.4f : 10); if (s.look == Look::choice) for (int i = 0; i < 4; ++i) write(g, panel, s.options[i], s.x, optionY(s, i), .104f, 29, 9.2f, ink); } };
        if (kit) { strips(drumStrips); spots(drumSpots); } else { strips(synthStrips); spots(synthSpots); }
        for (auto& b : pushes) write(g, deck, b.label, (b.x0 + b.x1) / 2, 505.8f, .104f, b.x1 - b.x0 - 6, 13, ink); label(String(JucePlugin_Name).toUpperCase(), 640, 144, 240, 16, .34f);
    }
    static float optionY(const Spot& s, int i) { return s.y0 + (s.y1 - s.y0) / 4 * (float(i) + .5f); }
    // ---- what is on the panel right now
    void rebuild() {
        links.clear(); dials.clear(); drumsShown = p.drumSide; seen = p.version;
        const auto add = [this](const Spot& s) {
            if (s.look == Look::choice || s.look == Look::toggle) return; const int id = paramFor(s.id); auto d = std::make_unique<Dial>(s, art[aCaps], isPad(id) ? padOf(id).lo < 0 : info[id].lo < 0 && id != volume); auto* w = d.get(); addAndMakeVisible(*d); links.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state, idOf(id), *d));
            d->touched = [this, id, w] { say(w->asleep ? String(nameOf(id)) + ": not part of this sound" : nameOf(id) + "   " + show(id, p.value(id))); }; d->remember = [this] { p.remember(); }; d->drag = [this, id](bool on) { if (auto* q = p.param(id)) { if (on) q->beginChangeGesture(); else q->endChangeGesture(); } }; dials.push_back(std::move(d)); };
        if (drumsShown) for (auto& s : drumSpots) add(s); else for (auto& s : synthSpots) add(s); refresh(); if (naming.isVisible()) naming.toFront(true); repaint();
    }
    int paramFor(const String& id) const { for (int k = 0; k < padCount; ++k) if (drumsShown && id == padInfo[k].id) return padParam(selected, k); return panelId(id.toRawUTF8()); }
    void refresh() {   // which controls matter for this sound, and what double-click returns them to
        const auto& n = sounds()[size_t(p.sound.load())]; const auto b = panelOf(n);
        for (auto& d : dials) { const int id = paramFor(d->spot.id); if (isPad(id)) d->setDoubleClickReturnValue(true, padOf(id).start); else { d->asleep = !drumsShown && !awake(id, n); const auto& k = kits()[size_t(p.kit.load())]; d->setDoubleClickReturnValue(true, id == punch ? k.punch : id == grit ? k.grit : isHis(id) || isDrumControl(id) ? info[id].start : b[size_t(id)]); } }
    }
    static juce::Path shape(int b) { return deck.box(pushes[b].x0, 495, pushes[b].x1, 515, .10f, 0); } static juce::Path pad(int i) { const auto& b = padBoxes[i]; return panel.box(b.x0, b.y0, b.x1, b.y1, .15f, .0f); }
    static juce::Path part(const Spot& s, int i) { const float y = i < 0 ? (s.y0 + s.y1) / 2 : optionY(s, i), w = i < 0 ? 12.0f : 15.0f, h = i < 0 ? 12.0f : 8.0f; return panel.box(s.x - w, y - h, s.x + w, y + h, .10f, 0); }
    static juce::Path white(int i) { const auto& b = whiteKeys[i]; return deck.box(b.x0 + .9f, b.y0, b.x1 - .9f, b.y1, .14f, 0); } static juce::Path black(int i) { const auto& b = blackKeys[i]; return deck.box(b.x0, b.y0, b.x1, b.y1, .33f, .145f); }
    static juce::Path screenShape() { juce::Path q; for (int i = 0; i < 64; ++i) { const float t = float(i) * .0981748f, c = std::cos(t), s = std::sin(t); const auto at = panel.at(glassX + (glassW - 4) * std::copysign(std::pow(std::abs(c), .4f), c), glassY + (glassH - 2) * std::copysign(std::pow(std::abs(s), .4f), s), .155f); if (i) q.lineTo(at); else q.startNewSubPath(at); } q.closeSubPath(); return q; }
    static juce::Rectangle<float> screen() { return screenShape().getBounds(); }
    String title() const { const auto m = p.mine(); return m.isNotEmpty() ? m.trim() : drumsShown ? String(kits()[size_t(p.kit.load())].name) : String(sounds()[size_t(p.sound.load())].name); }
    int octave() const { return drumsShown ? 0 : oct; }
    int noteOfWhite(int i) const { static const int st[] { 0, 2, 4, 5, 7, 9, 11 }; return 36 + 12 * octave() + i / 7 * 12 + st[i % 7]; }
    static int whiteBefore(int b) { static const int w[] { 0, 1, 3, 4, 5 }; return b / 5 * 7 + w[b % 5]; }
    int noteOfBlack(int b) const { return noteOfWhite(whiteBefore(b)) + 1; }
    int keyAt(Pt q) const { for (int b = 0; b < int(std::size(blackKeys)); ++b) if (black(b).contains(q)) return noteOfBlack(b); for (int i = 0; i < int(std::size(whiteKeys)); ++i) if (white(i).contains(q)) return noteOfWhite(i); return -1; }
    static int buttonAt(Pt q) { for (int i = 0; i < buttonCount; ++i) if (shape(i).contains(q)) return i; return -1; }
    int padAt(Pt q) const { if (drumsShown) for (int i = 0; i < 16; ++i) if (pad(i).contains(q)) return i; return -1; }
    static Pt onNeck(Pt q) { const auto f = panel.flat(q, .16f); return { (f.x - neckArea.x0) / (neckArea.x1 - neckArea.x0), (f.y - neckArea.y0) / (neckArea.y1 - neckArea.y0) }; }
    static bool overNeck(Pt q) { const auto t = onNeck(q); return t.x > 0 && t.x < 1 && t.y > 0 && t.y < 1; }
    // ---- drawing
    static juce::Path outside(const juce::Path& hole) { juce::Path all; all.setUsingNonZeroWinding(false); all.addRectangle(0.0f, 0.0f, float(panelW), float(panelH)); all.addPath(hole); return all; }
    void lit(juce::Graphics& g, const juce::Path& where, float alpha = 1, const juce::Path* without = nullptr) const { juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(where); if (without) g.reduceClipRegion(outside(*without)); g.setOpacity(alpha); g.drawImage(art[drumsShown ? aDrumsLit : aSynthLit], getLocalBounds().toFloat()); }
    void paint(juce::Graphics& g) override {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.setOpacity(1); g.drawImage(art[drumsShown ? aDrums : aSynth], getLocalBounds().toFloat()); const auto clip = g.getClipBounds().toFloat();
        const juce::Rectangle<float> spill { hotArea.x0, hotArea.y0, hotArea.x1 - hotArea.x0, hotArea.y1 - hotArea.y0 }; if (!drumsShown && glowStep > 0 && spill.intersects(clip)) { juce::Graphics::ScopedSaveState keep(g); g.setOpacity(float(glowStep) / glowSteps); g.drawImage(art[aHot], spill); }   // the ember's light on the panel and the keys
        for (int i = 0; i < int(std::size(whiteKeys)); ++i) if (down(noteOfWhite(i))) {   // a white key that is down, with the black ones that stay up left alone
            const auto k = white(i); if (!k.getBounds().intersects(clip)) continue; juce::Path up; for (int b = 0; b < int(std::size(blackKeys)); ++b) if (!down(noteOfBlack(b)) && black(b).getBounds().intersects(k.getBounds())) up.addPath(black(b)); lit(g, k, 1, &up);
            juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(k); g.reduceClipRegion(outside(up)); const auto& q = whiteKeys[i]; const auto a = deck.at((q.x0 + q.x1) / 2, q.y0 + 60, .05f), b = deck.at((q.x0 + q.x1) / 2, q.y1, .05f); g.setGradientFill({ violet.withAlpha(.0f), a.x, a.y, juce::Colour(0xff8a45ff).withAlpha(.68f), b.x, b.y, false }); g.fillPath(deck.box(q.x0 + 1.5f, q.y0, q.x1 - 1.5f, q.y1, .055f, .005f)); }
        for (int i = 0; i < int(std::size(blackKeys)); ++i) if (down(noteOfBlack(i))) { const auto k = black(i); if (!k.getBounds().intersects(clip)) continue; juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(k); g.setOpacity(1); g.drawImage(art[aBlack], juce::Rectangle<float>(blackArea.x0, blackArea.y0, blackArea.x1 - blackArea.x0, blackArea.y1 - blackArea.y0)); const auto& q = blackKeys[i]; const auto a = deck.at((q.x0 + q.x1) / 2, q.y0 + 30, .23f), b = deck.at((q.x0 + q.x1) / 2, q.y1, .2f); g.setGradientFill({ violet.withAlpha(.0f), a.x, a.y, violet.withAlpha(.8f), b.x, b.y, false }); g.fillPath(k); }
        for (int i = 0; i < buttonCount; ++i) { const auto k = shape(i); if (!k.getBounds().intersects(clip)) continue; const bool on = (i == bSynth && !drumsShown) || (i == bDrums && drumsShown) || (i == bHold && p.hold && !drumsShown) || i == pressed; if (on) lit(g, k); else if (i == over) { g.setColour(juce::Colours::white.withAlpha(.35f)); g.fillPath(k); } if ((i == bUndo && p.past.empty()) || (drumsShown && (i == bOctdown || i == bOctup || i == bHold))) { g.setColour(juce::Colour(0xff2a1850).withAlpha(.55f)); g.fillPath(k); } }
        if (drumsShown) paintPads(g, clip); else { for (auto& s : synthSpots) if (s.look == Look::choice || s.look == Look::toggle) paintSwitch(g, s); paintEmber(g, clip); }
        paintNeck(g); paintScreen(g);
    }
    void paintSwitch(juce::Graphics& g, const Spot& s) const {
        const int id = panelId(s.id); const bool sleepy = !awake(id, sounds()[size_t(p.sound.load())]); const int v = juce::roundToInt(p.value(id)); const auto dim = [&g](const juce::Path& k) { g.setColour(juce::Colour(0xff35176a).withAlpha(.6f)); g.fillPath(k); };
        if (s.look == Look::toggle) { const auto k = part(s, -1); if (v && !sleepy) lit(g, k); if (sleepy) dim(k); return; }
        for (int i = 0; i < 4; ++i) { const auto k = part(s, i); if (i == v && !sleepy) lit(g, k); if (sleepy) dim(k); }
    }
    static const Spot& ember() { for (auto& s : synthSpots) if (s.look == Look::big) return s; return synthSpots[0]; }
    void paintEmber(juce::Graphics& g, juce::Rectangle<float> clip) const {   // the wound-up wire under the glass turns while there is sound, and burns with the cutoff
        const juce::Rectangle<float> box { orbArea.x0, orbArea.y0, orbArea.x1 - orbArea.x0, orbArea.y1 - orbArea.y0 }; if (!box.intersects(clip) || !art[aSpin].isValid()) return; juce::Path glass; const auto& s = ember(); for (int i = 0; i < 48; ++i) { const float t = float(i) * .1309f; const auto at = panel.at(s.x + 26.2f * std::cos(t), (s.y0 + s.y1) / 2 + 26.2f * std::sin(t), .262f); if (i) glass.lineTo(at); else glass.startNewSubPath(at); } glass.closeSubPath();
        const float at = turn - std::floor(turn / spinSteps) * spinSteps; const int a = int(at) % spinSteps, b = (a + 1) % spinSteps; juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(glass);
        const float e = juce::jlimit(0.0f, 1.0f, (float(glowStep) / glowSteps - .1f) * 1.3f), mix = at - std::floor(at);
        const auto put = [&](Art sheet, int f, float alpha) { if (alpha < .01f) return; g.setOpacity(alpha); g.drawImageTransformed(art[sheet], juce::AffineTransform::scale(.5f).translated(box.getX() - box.getWidth() * float(f % spinCols), box.getY() - box.getHeight() * float(f / spinCols))); };
        put(aCool, a, 1); put(aCool, b, mix); if (e > .01f) { g.beginTransparencyLayer(e); put(aSpin, a, 1); put(aSpin, b, mix); g.endTransparencyLayer(); }
    }
    void paintPads(juce::Graphics& g, juce::Rectangle<float> clip) {
        for (int i = 0; i < 16; ++i) { const auto k = pad(i); if (!k.getBounds().intersects(clip)) continue; const auto& b = padBoxes[i]; const float a = juce::jlimit(0.0f, 1.0f, p.glow[size_t(i)].load()), cx = (b.x0 + b.x1) / 2, cy = (b.y0 + b.y1) / 2; if (a > .02f) lit(g, k, a);
            juce::Path rim; rim.addRoundedRectangle(b.x0 + 3 - cx, b.y0 + 3 - cy, b.x1 - b.x0 - 6, b.y1 - b.y0 - 6, 7); rim.applyTransform(panel.stand(cx, cy, .15f)); if (i == selected) { g.setColour(amber); g.strokePath(rim, juce::PathStrokeType(1.8f)); } else if (i == overPad) { g.setColour(juce::Colours::white.withAlpha(.3f)); g.strokePath(rim, juce::PathStrokeType(1.2f)); }
            { juce::Graphics::ScopedSaveState keep(g); g.addTransform(panel.stand(cx, cy, .152f)); g.setColour(a > .4f ? juce::Colour(0xff1c0f3a) : bone); g.setFont(type(13)); g.drawFittedText(show(padParam(i, pSound), p.value(padParam(i, pSound))), -37, -30, 74, 60, juce::Justification::centred, 3, .8f); g.setColour(a > .4f ? juce::Colour(0xff1c0f3a) : dusk.brighter(.2f)); g.setFont(type(10.5f, false)); g.drawText(juce::MidiMessage::getMidiNoteName(36 + i, true, true, 3), -34, -50, 40, 13, juce::Justification::topLeft);
              if (i == selected || i == overPad) { juce::Path t; t.addTriangle(23, -46, 34, -46, 28.5f, -39); g.setColour(amber); g.fillPath(t); } } }
    }
    static bool onArrow(int i, Pt q) { const auto f = panel.flat(q, .15f); const auto& b = padBoxes[i]; return f.x > b.x1 - 30 && f.y < b.y0 + 28; }
    void paintNeck(juce::Graphics& g) const {
        for (int s = 0; s < 6; ++s) { const float e = shake[size_t(s)]; if (e < .02f) continue; const float y = neckArea.y0 + 9 + float(s) * (neckArea.y1 - neckArea.y0 - 18) / 5; juce::Path q; for (int k = 0; k <= 60; ++k) { const float x = float(k) / 60; const auto at = panel.at(neckArea.x0 + (neckArea.x1 - neckArea.x0) * x, y + std::sin(x * 3.14159f * float(2 + s % 3)) * e * 3.6f * std::cos(phase * (3 + float(s))), .2f); if (k) q.lineTo(at); else q.startNewSubPath(at); } g.setColour(amber.brighter(.3f).withAlpha(juce::jmin(1.0f, e))); g.strokePath(q, juce::PathStrokeType(1.8f)); }
    }
    void paintScreen(juce::Graphics& g) {
        const auto s = screenShape(); if (!s.getBounds().intersects(g.getClipBounds().toFloat())) return; juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(s); constexpr float z = .162f; const auto& n = sounds()[size_t(p.sound.load())]; const auto& k = kits()[size_t(p.kit.load())]; const auto m = p.mine(); const bool fresh = m == p.unnamed;
        const auto line = [&](const String& t, float y, float px, juce::Colour c, bool bold = true) { juce::Graphics::ScopedSaveState k2(g); g.addTransform(panel.stand(glassX - 60, y, z)); g.setColour(c); juce::GlyphArrangement a; a.addFittedText(type(px, bold), t, -100, -px, 222, px * 2, juce::Justification::centredLeft, 1, .55f); a.draw(g); };
        if (naming.isVisible()) { line(clash ? "THAT NAME IS TAKEN, TRY ANOTHER" : renaming.isNotEmpty() ? "NEW NAME, THEN PRESS RETURN" : "NAME IT, THEN PRESS RETURN", glassY - 24, 10.5f, crtDim); return; }
        line((m.isNotEmpty() ? (fresh ? "RANDOM, FROM " + String(drumsShown ? k.name : n.name) : String("MY SOUNDS")) : (drumsShown ? "PERCUSSION KITS   " + String(p.kit.load() + 1) + " / " + String(numKits) : p.sound >= numSounds ? String("FROM AN EARLIER VERSION") : String(n.group) + "   " + String(p.sound.load() + 1) + " / " + String(numSounds))).toUpperCase(), glassY - 24, 10.5f, crtDim);
        line(title(), glassY - 5, 23, crt); line(note.isNotEmpty() ? note : m.isNotEmpty() ? (fresh ? String("Press SAVE to keep it") : "Based on " + String(drumsShown ? k.name : n.name)) : String(drumsShown ? k.heard : n.heard), glassY + 17, 12, note.isNotEmpty() ? juce::Colour(0xffffe7cc) : crtDim, note.isNotEmpty());
        juce::Path q; const int size = int(p.scope.size()), from = p.scopeAt; int zero = 0; for (int i = 1; i < size / 2; ++i) if (p.scope[size_t((from + i - 1) % size)] < 0 && p.scope[size_t((from + i) % size)] >= 0) { zero = i; break; }
        for (int i = 0; i < size / 2; ++i) { const auto at = panel.at(glassX + 72 + 84 * float(i) / float(size / 2 - 1), glassY - 2 - 24 * juce::jlimit(-1.0f, 1.0f, p.scope[size_t((from + zero + i) % size)].load() * 1.5f), z); if (i) q.lineTo(at); else q.startNewSubPath(at); } g.setColour(crt.withAlpha(.25f)); g.strokePath(q, juce::PathStrokeType(4)); g.setColour(crt); g.strokePath(q, juce::PathStrokeType(1.5f));
    }
    bool down(int n) const { return n >= 0 && n < 128 && p.keys.isNoteOnForChannels(0xffff, n); }
    // ---- hands
    void mouseMove(const juce::MouseEvent& e) override { const auto q = e.position; const int o = buttonAt(q), k = padAt(q); if (o != over || k != overPad) { over = o; overPad = k; repaint(buttonStrip()); if (drumsShown) repaint(padArea()); } if (overNeck(q)) say("Drag across the strings to strum"); setMouseCursor(o >= 0 || k >= 0 || screenShape().contains(q) || switchAt(q).first ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (const auto s = switchAt(q); s.first) say(nameOf(panelId(s.first->id)) + "   " + show(panelId(s.first->id), p.value(panelId(s.first->id)))); }
    void mouseExit(const juce::MouseEvent&) override { over = overPad = -1; repaint(buttonStrip()); if (drumsShown) repaint(padArea()); }
    std::pair<const Spot*, int> switchAt(Pt q) const { if (!drumsShown) for (auto& s : synthSpots) { if (s.look == Look::toggle && part(s, -1).contains(q)) return { &s, -1 }; if (s.look == Look::choice) for (int i = 0; i < 4; ++i) if (part(s, i).contains(q)) return { &s, i }; } return { nullptr, -1 }; }
    void mouseDown(const juce::MouseEvent& e) override {
        const auto q = e.position; finish(false); focus();
        if (screenShape().contains(q)) { soundMenu(); return; }
        if (const int b = buttonAt(q); b >= 0) { pressed = b; repaint(buttonStrip()); press(b); return; }
        if (const auto s = switchAt(q); s.first) { const int id = panelId(s.first->id); p.remember(); set(id, s.second < 0 ? (p.value(id) > .5f ? 0.0f : 1.0f) : float(s.second)); say(nameOf(id) + "   " + show(id, p.value(id))); repaint(); return; }
        if (const int k = padAt(q); k >= 0) { select(k); if (e.mods.isPopupMenu() || onArrow(k, q)) { padMenu(k); return; } const auto& r = padBoxes[k]; hit(36 + k, juce::jlimit(.3f, 1.0f, .45f + .55f * (panel.flat(q, .15f).y - r.y0) / (r.y1 - r.y0))); return; }
        if (overNeck(q)) { strumming = true; lastString = -1; strum(q); return; }
        if (const int n = keyAt(q); n >= 0) playKey(n, q);
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (strumming) strum(e.position); else if (mouseNote >= 0 && !onPad) if (const int n = keyAt(e.position); n >= 0 && n != mouseNote) playKey(n, e.position); }
    void mouseUp(const juce::MouseEvent&) override { if (mouseNote >= 0) p.keys.noteOff(1, mouseNote, 0); mouseNote = -1; onPad = strumming = false; if (pressed >= 0) { pressed = -1; repaint(buttonStrip()); } }
    void playKey(int n, juce::Point<float> q) { if (mouseNote >= 0) p.keys.noteOff(1, mouseNote, 0); mouseNote = n; strike(n, juce::jlimit(.35f, 1.0f, .4f + .6f * (deck.flat(q, .14f).y - whiteKeys[0].y0) / (whiteKeys[0].y1 - whiteKeys[0].y0))); }
    void hit(int n, float v) { playKeyRaw(n, v); onPad = true; }
    void playKeyRaw(int n, float v) { if (mouseNote >= 0) p.keys.noteOff(1, mouseNote, 0); mouseNote = n; strike(n, v); }
    void strum(juce::Point<float> q) {   // six strings, tuned like a guitar, frets evenly spaced
        const auto t = onNeck(q); const int s = juce::jlimit(0, 5, int(t.y * 6)), fret = juce::jlimit(0, 11, int(t.x * 12)); if (t.y < -.4f || t.y > 1.4f || (s == lastString && fret == lastFret)) return;
        static const int open[] { 40, 45, 50, 55, 59, 64 }; const int from = lastString < 0 || fret != lastFret ? s : lastString + (s > lastString ? 1 : -1), step = s >= from ? 1 : -1;
        for (int k = from;; k += step) { const int n = drumsShown ? 36 + (fret + k * 3) % 16 : juce::jlimit(0, 127, open[5 - k] + fret + 12 * oct); if (strumNote >= 0) { ringing.push_back({ strumNote, 14 }); } strike(n, .72f); strumNote = n; shake[size_t(k)] = 1; if (k == s) break; } lastString = s; lastFret = fret; ringing.push_back({ strumNote, 26 }); strumNote = -1;
    }
    bool keyPressed(const juce::KeyPress& k) override { if (k == juce::KeyPress::leftKey || k == juce::KeyPress::upKey) { step(-1); return true; } if (k == juce::KeyPress::rightKey || k == juce::KeyPress::downKey) { step(1); return true; } return false; }
    void press(int b) {
        if (b == bSynth || b == bDrums) { p.remember(); p.side(b == bDrums); rebuild(); } if (b == bPrev) step(-1); if (b == bNext) step(1); if (b == bSave) saveMenu(); if (b == bShuffle) { p.remember(); p.shuffle(); } if (b == bUndo) say(p.undo() ? "Took that back" : "Nothing to undo");
        if (!drumsShown && (b == bOctdown || b == bOctup)) { oct = juce::jlimit(-2, 3, oct + (b == bOctup ? 1 : -1)); say("Keyboard starts at " + juce::MidiMessage::getMidiNoteName(noteOfWhite(0), true, true, 3)); repaint(); } if (b == bHold && !drumsShown) { p.hold = !p.hold; say(p.hold ? "Notes hold until you turn this off" : "Hold is off"); } if (b == bPanic) { p.hold = false; for (int c = 1; c <= 16; ++c) p.keys.allNotesOff(c); p.panic = true; say("Everything stopped"); }
    }
    void set(int id, float v) { auto* q = p.param(id); q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1(v)); q->endChangeGesture(); }
    void select(int k) { if (k == selected) return; selected = k; rebuild(); }
    // ---- sounds
    std::vector<Scene> list() const { std::vector<Scene> v; Scene s = p.now(); s.mine = {}; if (drumsShown) for (int i = 0; i < numKits; ++i) { MoonProcessor::startKit(s, i); v.push_back(s); } else for (int i = 0; i < numSounds; ++i) { MoonProcessor::start(s, i); v.push_back(s); } for (auto& m : MoonProcessor::saved()) if (m.scene.drums == drumsShown) v.push_back(m.scene); return v; }
    void step(int by) { const auto all = list(); int at = drumsShown ? p.kit.load() : p.sound < numSounds ? p.sound.load() : by > 0 ? -1 : 0; const auto m = p.mine(); for (int i = 0; i < int(all.size()); ++i) if (m.isNotEmpty() && all[size_t(i)].mine == m) at = i; const int n = int(all.size()); choose(all[size_t((at + by + n) % n)]); }
    void choose(const Scene& s) { p.remember(); p.load(s); p.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true)); note.clear(); repaint(); focus(); }
    juce::PopupMenu::Options under(juce::Rectangle<float> r) { return juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(r.toNearestInt())); }
    void soundMenu() {
        juce::PopupMenu m; m.setLookAndFeel(&menus); const auto his = MoonProcessor::saved(); juce::PopupMenu own; for (size_t i = 0; i < his.size(); ++i) own.addItem(1000 + int(i), his[i].name, true, his[i].name == p.mine()); if (!his.empty()) { m.addSubMenu("My sounds", own); m.addSeparator(); }
        String g; juce::PopupMenu sub; for (int i = 0; i <= numSounds; ++i) { const String next = i < numSounds ? sounds()[size_t(i)].group : ""; if (next != g) { if (g.isNotEmpty()) m.addSubMenu(g, sub); sub.clear(); g = next; } if (i < numSounds) sub.addItem(1 + i, sounds()[size_t(i)].name, true, !drumsShown && i == p.sound); } m.addSeparator(); juce::PopupMenu k; for (int i = 0; i < numKits; ++i) k.addItem(500 + i, kits()[size_t(i)].name, true, drumsShown && i == p.kit); m.addSubMenu("Percussion kits", k);
        m.showMenuAsync(under(screen()), [safe = juce::Component::SafePointer<Face>(this), his](int r) { if (!safe || r == 0) return; Scene s = safe->p.now(); s.mine = {}; if (r >= 1000) s = his[size_t(r - 1000)].scene; else if (r >= 500) MoonProcessor::startKit(s, r - 500); else MoonProcessor::start(s, r - 1); safe->choose(s); });
    }
    void padMenu(int pad) {
        juce::PopupMenu m; m.setLookAndFeel(&menus); const auto& d = drumSounds(); const int at = juce::roundToInt(p.value(padParam(pad, pSound))); String g; juce::PopupMenu sub; for (int i = 0; i <= int(d.size()); ++i) { const String next = i < int(d.size()) ? d[size_t(i)].group : ""; if (next != g) { if (g.isNotEmpty()) m.addSubMenu(g, sub); sub.clear(); g = next; } if (i < int(d.size())) sub.addItem(1 + i, d[size_t(i)].name, true, i == at); }
        m.showMenuAsync(under(Face::pad(pad).getBounds()), [safe = juce::Component::SafePointer<Face>(this), pad](int r) { if (!safe || r == 0) return; safe->p.remember(); safe->set(padParam(pad, pSound), float(r - 1)); safe->say(drumSounds()[size_t(r - 1)].heard); safe->hit(36 + pad, .8f); safe->mouseUp1(); safe->repaint(); });
    }
    void mouseUp1() { if (mouseNote >= 0) ringing.push_back({ mouseNote, 6 }); mouseNote = -1; onPad = false; }
    void saveMenu() {
        const auto m = p.mine(); if (m.isEmpty() || m == p.unnamed || MoonProcessor::taken(m) == juce::File()) { ask(false); return; } juce::PopupMenu q; q.setLookAndFeel(&menus); q.addItem(1, "Save over \"" + m + "\""); q.addItem(2, "Save as a new sound..."); q.addItem(3, "Rename \"" + m + "\"..."); q.addSeparator(); q.addItem(4, "Move \"" + m + "\" to the Trash");
        q.showMenuAsync(under(shape(bSave).getBounds()), [safe = juce::Component::SafePointer<Face>(this), m](int r) { if (!safe) return; auto& pr = safe->p; if (r == 1) safe->say(pr.save(m, true).isNotEmpty() ? "Saved" : "Couldn't save that"); if (r == 2) safe->ask(false); if (r == 3) safe->ask(true); if (r == 4) { const bool gone = MoonProcessor::taken(m).moveToTrash(); if (gone) pr.setMine({}); safe->say(gone ? "Moved to the Trash" : "Couldn't move it"); } safe->repaint(); });
    }
    void ask(bool rename) { clash = false; renaming = rename ? p.mine() : String(); naming.setText(rename ? p.mine() : p.mine() == p.unnamed ? String("My Sound") : "My " + title(), false); naming.setVisible(true); if (naming.isShowing()) naming.grabKeyboardFocus(); say("Type a name, then press Return"); repaint(); }
    void finish(bool keep) {
        if (!naming.isVisible()) return; const auto t = naming.getText(); if (!keep) { naming.setVisible(false); note.clear(); repaint(); return; }
        if (renaming.isNotEmpty()) { if (!p.rename(renaming, t)) { clash = true; naming.selectAll(); repaint(); return; } say("Renamed"); } else { const auto as = p.save(t, false); say(as.isEmpty() ? String("Couldn't save that") : "Saved as " + as); } naming.setVisible(false); repaint(); focus();
    }
    void say(const String& t) { note = t; quietFor = 60; repaint(screen().toNearestInt()); }
    void focus() { if (isShowing()) grabKeyboardFocus(); }
    template <typename F> static juce::Rectangle<int> around(int n, F&& f) { auto r = f(0).getBounds(); for (int i = 1; i < n; ++i) r = r.getUnion(f(i).getBounds()); return r.expanded(4).getSmallestIntegerContainer(); }
    static juce::Rectangle<int> buttonStrip() { static const auto r = around(buttonCount, [](int i) { return shape(i); }); return r; } static juce::Rectangle<int> padArea() { static const auto r = around(16, [](int i) { return pad(i); }); return r; } static juce::Rectangle<int> keyArea() { static const auto r = around(int(std::size(whiteKeys)), [](int i) { return white(i); }).getUnion(around(int(std::size(blackKeys)), [](int i) { return black(i); })); return r; }
    static juce::Rectangle<int> neckBounds() { static const auto r = panel.box(neckArea.x0 - 4, neckArea.y0 - 6, neckArea.x1 + 4, neckArea.y1 + 6, .2f, .0f).getBounds().expanded(4).getSmallestIntegerContainer(); return r; } static juce::Rectangle<int> switchRow() { static const auto r = panel.box(52, 170, 1228, 312, .1f, 0).getBounds().expanded(4).getSmallestIntegerContainer(); return r; }
    void timerCallback() override {
        if (p.version != seen || p.drumSide != drumsShown) rebuild();
        unsigned h = 0; for (int n = 0; n < 128; ++n) if (down(n)) h = h * 31 + unsigned(n) + 1; if (h != keysDown) { keysDown = h; repaint(keyArea()); }
        float sum = 0; for (auto& s : synthSpots) if (s.look == Look::choice || s.look == Look::toggle) sum = sum * 5 + p.value(panelId(s.id)); if (!juce::exactlyEqual(sum, switches)) { switches = sum; repaint(switchRow()); }
        if (drumsShown) { bool any = false; for (int i = 0; i < 16; ++i) any |= p.glow[size_t(i)] > .02f; if (any || glowing) repaint(padArea()); glowing = any; if (p.past.empty() != noPast) { noPast = p.past.empty(); repaint(buttonStrip()); } } else if (p.past.empty() != noPast) { noPast = p.past.empty(); repaint(buttonStrip()); }
        for (size_t i = 0; i < ringing.size();) if (--ringing[i].second <= 0) { p.keys.noteOff(1, ringing[i].first, 0); ringing.erase(ringing.begin() + std::ptrdiff_t(i)); } else ++i;
        phase += .9f; bool shaking = false; for (auto& s : shake) { if (s > .02f) shaking = true; s *= .88f; } if (shaking) repaint(neckBounds());
        // the ember: brighter as the cutoff opens and while there is sound
        level += (juce::jlimit(0.0f, 1.0f, std::sqrt(p.loud.load()) * 1.1f) - level) * .35f; if (!drumsShown) { const float open = float(p.param(cutoff)->getValue()); const int k = juce::jlimit(0, int(glowSteps), juce::roundToInt(float(glowSteps) * (.12f + .38f * open + .5f * level))); const juce::Rectangle<int> spill(int(hotArea.x0), int(hotArea.y0), int(hotArea.x1 - hotArea.x0) + 2, int(hotArea.y1 - hotArea.y0) + 2); if (std::abs(k - glowStep) > 1 || (k != glowStep && level < .01f)) { glowStep = k; repaint(spill); } if (level > .01f) { turn += .06f + .5f * level; repaint(juce::Rectangle<float>(orbArea.x0, orbArea.y0, orbArea.x1 - orbArea.x0, orbArea.y1 - orbArea.y0).getSmallestIntegerContainer()); } }
        const bool loud = p.loud > .0005f; if (loud || wasLoud) repaint(screen().toNearestInt()); wasLoud = loud; if (quietFor > 0 && --quietFor == 0) { if (!naming.isVisible()) note.clear(); repaint(screen().toNearestInt()); }
    }
    MoonProcessor& p; juce::Image art[artCount]; static constexpr int glowSteps = 24; int glowStep = 0; float turn = 0, level = 0; bool clash = false; std::vector<std::unique_ptr<Dial>> dials; std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> links; juce::TextEditor naming; juce::LookAndFeel_V4 menus; String note, renaming; std::vector<std::pair<int, int>> ringing; std::array<float, 6> shake {};
    bool drumsShown = false, strumming = false, onPad = false, glowing = false, wasLoud = false, noPast = true; int seen = -1, selected = 0, oct = 0, over = -1, overPad = -1, pressed = -1, mouseNote = -1, strumNote = -1, lastString = -1, lastFret = -1, quietFor = 0; unsigned keysDown = 0; float switches = -1, phase = 0;
};

class MoonEditor final : public juce::AudioProcessorEditor {
public:
    explicit MoonEditor(MoonProcessor& pr) : AudioProcessorEditor(pr), p(pr), face(pr) { addAndMakeVisible(face); setResizable(true, true); getConstrainer()->setFixedAspectRatio(double(panelW) / panelH); setResizeLimits(800, 530, 2560, 1696); setSize(p.width, juce::roundToInt(float(p.width) * float(panelH) / float(panelW))); ready = true; }
    void resized() override { face.setTransform(juce::AffineTransform::scale(float(getWidth()) / float(panelW), float(getHeight()) / float(panelH))); if (ready) p.width = getWidth(); }
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff6d675f)); }
    MoonProcessor& p; Face face; bool ready = false;
};
juce::AudioProcessorEditor* MoonProcessor::createEditor() { return new MoonEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MoonProcessor(); }
