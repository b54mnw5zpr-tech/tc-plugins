#include <juce_audio_utils/juce_audio_utils.h>
#include "BinaryData.h"
#include "Shuffle.h"
#include "Layout.h"
using namespace dax;
using juce::String;

static const int numSounds = int(sounds().size());
static int idNamed(const String& id) { for (int i = 0; i < count; ++i) if (id == info[i].id) return i; return -1; }
static String show(int i, float v) {
    const auto n = juce::roundToInt(v); const auto sign = String(v > 0 ? "+" : "");
    if (i == wet) return v < .005f ? String("Totally dry") : v > 1.995f ? String("Swimming") : String(juce::roundToInt(v * 100)) + "%";
    switch (info[i].unit) {
        case percent: break; case bipolar: return sign + String(juce::roundToInt(v * 100)) + "%"; case semis: return sign + String(n) + " st"; case cents: return (info[i].lo < 0 ? sign : String()) + String(v, 1) + " ct";
        case hertz: return v < 1000 ? String(n) + " Hz" : String(v / 1000, 2) + " kHz"; case seconds: return v < 1 ? String(v * 1000, v < .01f ? 1 : 0) + " ms" : String(v, 2) + " s";
        case lfoHz: return String(v, 2) + " Hz"; case decibels: return String(v, 1) + " dB"; case onoff: return v > .5f ? "On" : "Off"; case list: return info[i].names[juce::jlimit(0, int(info[i].hi), n)]; case whole: return String(n);
    }
    return String(juce::roundToInt(v * 100)) + "%";
}
static float parse(int i, const String& t) {
    const float v = t.getFloatValue(); if (i == wet) return t.startsWithIgnoreCase("t") ? 0 : t.startsWithIgnoreCase("s") ? 2 : v / 100;
    switch (info[i].unit) {
        case percent: case bipolar: return v / 100; case hertz: return t.containsIgnoreCase("k") ? v * 1000 : v; case seconds: return t.containsIgnoreCase("ms") ? v / 1000 : v; case onoff: return t.equalsIgnoreCase("on") ? 1.0f : t.equalsIgnoreCase("off") ? 0.0f : v;
        case list: for (int k = 0; k <= int(info[i].hi); ++k) if (t.trim().equalsIgnoreCase(info[i].names[k])) return float(k); return v; case semis: case cents: case lfoHz: case decibels: case whole: break;
    }
    return v;
}
static String lfoSpeed(float v) { static const char* const names[] { "1 bar", "2 beats", "1 beat", "1/8", "1/8T", "1/16", "1/16T", "1/32" }; const int k = juce::jlimit(0, 7, int(std::log(v / .05f) / std::log(480.0f) * 7.99f)); return names[k]; }
struct Scene { int sound = 0; float trim = 1; String mine; Values v {}; };                 // everything the instrument is set to at one moment

class DaxProcessor final : public juce::AudioProcessor {
public:
    DaxProcessor() : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), state(*this, nullptr, "Dax", layout()) { for (int i = 0; i < count; ++i) raw[size_t(i)] = state.getRawParameterValue(info[i].id); Tables::get(); }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
        juce::AudioProcessorValueTreeState::ParameterLayout l; const auto first = valuesOf(0);
        for (int i = 0; i < count; ++i) {
            juce::NormalisableRange<float> range(info[i].lo, info[i].hi); if (isSwitch(i) || info[i].unit == semis) range.interval = 1; else if (info[i].mid > info[i].lo && info[i].mid < info[i].hi) range.setSkewForCentre(info[i].mid);
            l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(info[i].id, 1), info[i].name, range, isHis(i) ? info[i].start : first[size_t(i)], juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return show(i, v); }).withValueFromStringFunction([i](const String& t) { return parse(i, t); })));
        }
        return l;
    }
    void prepareToPlay(double rate, int) override { sr = rate; push(); engine.prepare(rate); quietFor = 1e9; wasHeld = hold; engine.pedal(foot || hold); gain = target(); ready = true; }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override { return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals quiet; const int n = audio.getNumSamples(); audio.clear(); if (!ready || audio.getNumChannels() < 2) return; if (n > 0) keys.processNextMidiBuffer(midi, 0, n, true); push();
        double bpm = 120, beat = 0; bool playing = false; if (auto* head = getPlayHead()) if (const auto at = head->getPosition()) { if (const auto b = at->getBpm()) if (*b > 0) bpm = *b; if (const auto q = at->getPpqPosition()) { beat = *q; playing = at->getIsPlaying(); } } engine.clockFrom(bpm, beat, playing); tempo = float(bpm);
        auto *l = audio.getWritePointer(0), *r = audio.getWritePointer(1); int at = 0;
        const bool h = hold; if (h != wasHeld) { wasHeld = h; engine.pedal(foot || h); } const auto stop = [&] { engine.hush(); engine.pedal(foot || hold); quietFor = 0; }; if (panic.exchange(false)) { foot = false; stop(); }
        for (const auto m : midi) {
            const int to = juce::jlimit(at, n, m.samplePosition); play(l + at, r + at, to - at); at = to; const auto e = m.getMessage();
            if (e.isNoteOn()) { if (asleep()) engine.wake(); engine.noteOn(e.getNoteNumber(), e.getFloatVelocity()); quietFor = 0; } else if (e.isNoteOff()) engine.noteOff(e.getNoteNumber());
            else if (e.isAllSoundOff()) stop(); else if (e.isAllNotesOff()) { engine.allOff(); foot = false; engine.pedal(h); }
            else if (e.isSustainPedalOn() || e.isSustainPedalOff()) { foot = e.isSustainPedalOn(); engine.pedal(foot || h); }
            else if (e.isPitchWheel()) engine.pitchBend(float(e.getPitchWheelValue() - 8192) / (e.getPitchWheelValue() > 8192 ? 8191.0f : 8192.0f)); else if (e.isController() && e.getControllerNumber() == 1) engine.modWheel(float(e.getControllerValue()) / 127.0f); else if (e.isChannelPressure()) engine.pressure(float(e.getChannelPressureValue()) / 127.0f);
        }
        play(l + at, r + at, n - at); if (n == 0) return;
        const float g = target(), step = (g - gain) / float(n); float peak = 0;
        for (int i = 0; i < n; ++i) { gain += step; for (auto* x : { l + i, r + i }) { const float y = *x * gain, a = std::abs(y); *x = a < .8f ? y : std::copysign(.8f + .2f * std::tanh((a - .8f) * 5), y); } peak = juce::jmax(peak, std::abs(l[i])); if ((++tick & 1) == 0) { scope[size_t(scopeAt)] = (l[i] + r[i]) * .5f; scopeAt = (scopeAt + 1) % int(scope.size()); } }
        gain = g; loud = peak; arpLight = value(arp) > .5f && engine.busy() ? engine.arpLight : -1;
    }
    void processBlockBypassed(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override { processBlock(audio, midi); audio.clear(); loud = 0; }   // still hears keys being let go, so nothing sticks
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const String getName() const override { return JucePlugin_Name; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 10; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } const String getProgramName(int) override { return JucePlugin_Name; } void changeProgramName(int, const String&) override {}
    void setCurrentProgram(int) override {}   // sounds are picked on the panel. A numbered list in the host would shift every time sounds are added
    void pick(int i) { if (juce::isPositiveAndBelow(i, numSounds)) { Scene s = now(); start(s, i); load(s); } }
    static void start(Scene& s, int i) { s.sound = i; s.mine = {}; s.trim = levelOf(i); const auto v = valuesOf(i); for (int k = 0; k < count; ++k) if (!isHis(k)) s.v[size_t(k)] = v[size_t(k)]; }
    Scene now() const { Scene s { sound, trim, mine(), {} }; for (int i = 0; i < count; ++i) s.v[size_t(i)] = value(i); return s; }
    void load(const Scene& s, bool his = false) {   // his own four knobs only move for undo and for reopening a song
        busy = true; for (int k = 0; k < count; ++k) if (his || !isHis(k)) { auto* p = param(k); const float x = p->convertTo0to1(s.v[size_t(k)]); if (std::abs(p->getValue() - x) > 1e-6f) p->setValueNotifyingHost(x); }
        sound = s.sound; trim = s.trim; setMine(s.mine); busy = false; ++version;
    }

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
    static void write(juce::XmlElement& x, const Scene& s) { x.setAttribute("made", 1); x.setAttribute("sound", sounds()[size_t(s.sound)].name); x.setAttribute("trim", double(s.trim)); for (int i = 0; i < count; ++i) x.setAttribute(info[i].id, double(s.v[size_t(i)])); }
    static bool read(const juce::XmlElement& x, Scene& s) {   // by name, so sounds can be added or reordered later
        bool known = false; for (int i = 0; i < numSounds; ++i) if (const String n = x.getStringAttribute("sound"), is = sounds()[size_t(i)].name; n == is || (is == "Stuck On The Square" && n.endsWith(" To The Square"))) { start(s, i); known = true; } if (!known) start(s, 0);
        const auto num = [&x](const char* id, float lo, float hi, float& out) { if (x.hasAttribute(id)) { const float v = float(x.getDoubleAttribute(id)); if (std::isfinite(v)) out = juce::jlimit(lo, hi, v); } }; num("trim", .02f, 8, s.trim); for (int i = 0; i < count; ++i) num(info[i].id, info[i].lo, info[i].hi, s.v[size_t(i)]);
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
    void shuffle() { Random q; q.s = juce::uint32(juce::Random::getSystemRandom().nextInt()) | 1u; Scene s = now(); const auto r = shuffled(q, s.v, tempo); s.v = r.v; s.trim = r.trim; s.mine = unnamed; load(s); }
    std::vector<Scene> past;   // undo: how everything stood before each change he makes
    static bool alike(const Scene& a, const Scene& b) { return a.sound == b.sound && a.mine == b.mine && a.v == b.v && juce::exactlyEqual(a.trim, b.trim); }
    void remember() { const auto s = now(); if (!past.empty() && alike(past.back(), s)) return; if (past.size() >= 100) past.erase(past.begin()); past.push_back(s); }
    bool undo() { while (!past.empty()) { const auto s = past.back(); past.pop_back(); if (alike(s, now())) continue; load(s, true); return true; } return false; }
    String mine() const { const juce::ScopedLock l(nameLock); return mineName; } void setMine(const String& n) { const juce::ScopedLock l(nameLock); mineName = n; }
    void getStateInformation(juce::MemoryBlock& d) override { juce::XmlElement x("Dax"); write(x, now()); x.setAttribute("mine", mine()); x.setAttribute("window", width); copyXmlToBinary(x, d); }
    void setStateInformation(const void* d, int n) override { const auto x = getXmlFromBinary(d, n); if (!x || !x->hasTagName("Dax")) return; Scene s = now(); const bool known = read(*x, s); s.mine = x->getStringAttribute("mine"); if (!known && s.mine.isEmpty()) s.mine = x->getStringAttribute("sound"); width = juce::jlimit(800, 3000, x->getIntAttribute("window", width)); load(s, true); }
    float value(int i) const { return *raw[size_t(i)]; } juce::RangedAudioParameter* param(int i) const { return state.getParameter(info[i].id); }
    juce::AudioProcessorValueTreeState state; juce::MidiKeyboardState keys; std::atomic<bool> hold { false }, panic { false }; std::atomic<int> sound { 0 }, version { 0 }, scopeAt { 0 }, arpLight { -1 }; std::array<std::atomic<float>, 512> scope {}; std::atomic<float> loud { 0 }, trim { levelOf(0) }, tempo { 120 }; int width = 1200;
private:
    float target() const { return juce::Decibels::decibelsToGain(value(volume), info[volume].lo); }
    void play(float* l, float* r, int n) {   // once everything has rung out, echoes and all, it costs nothing
        if (n <= 0 || asleep()) return; engine.render(l, r, n); float pk = 0; for (int i = 0; i < n; ++i) pk = juce::jmax(pk, std::abs(l[i]), std::abs(r[i])); quietFor = engine.silent() && pk < 1e-5f ? quietFor + n : 0;
    }
    bool asleep() const { return quietFor > sr * 14; }
    void push() { if (busy) return; Values v; for (int i = 0; i < count; ++i) v[size_t(i)] = *raw[size_t(i)]; engine.set(v, trim); }   // the panel to the engine
    juce::CriticalSection nameLock; String mineName; std::array<std::atomic<float>*, size_t(count)> raw {}; std::atomic<bool> busy { false }; Engine engine; bool wasHeld = false, foot = false, ready = false; double sr = 48000, quietFor = 1e9; float gain = 1; unsigned tick = 0;
};

static juce::Font type(float px, bool bold = true) {   // Helvetica comes with every Mac, so it is used from there and never packed into the plugin
   #if JUCE_MAC
    const char* const face = "Helvetica";
   #else
    const char* const face = "Nimbus Sans";
   #endif
    return juce::Font(juce::FontOptions(face, bold ? "Bold" : "Regular", px)).withPointHeight(px * .92f);
}
static const juce::Colour glowRed { 0xffff5560 }, dimRed { 0xffb8424b }, hotRed { 0xffff2d3c }, ice { 0xffe6f2fa };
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
constexpr float knobTop(Look l) { return l == Look::big ? .445f : .365f; } constexpr float knobSize(Look l) { return l == Look::big ? 22.0f : 14.0f; }

// A knob, a fader or the core. The body is in the picture already; this draws the pointer, the lights and the moving cap, and follows the mouse
struct Dial final : juce::Slider {
    Dial(const Spot& s, int i, const juce::Image& caps) : spot(s), id(i), sheet(caps) {
        setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0); setScrollWheelEnabled(true); setPopupMenuEnabled(false); core = i == rage; onValueChange = [this] { if (touched && (isMouseOverOrDragging() || held)) touched(); };
        juce::Rectangle<float> r; bool first = true; const auto grow = [&](Pt p) { const juce::Rectangle<float> q(p.x, p.y, .01f, .01f); r = first ? q : r.getUnion(q); first = false; };
        if (core) for (int a = 0; a < 48; ++a) grow(panel.at(coreX + 100 * std::cos(float(a) * .131f), coreY + 100 * std::sin(float(a) * .131f))); else if (s.look == Look::bar) for (float x : { -12.0f, 12.0f }) for (float y : { -36.0f, 30.0f }) for (float z : { 0.0f, .26f }) grow(panel.at(s.x + x, s.y + y, z));
        else { const float a = knobSize(s.look) + 9, side = juce::jmin(a, s.w / 2 + 1); for (float x : { -side, side }) for (float y : { -a, a }) for (float z : { 0.0f, .3f }) grow(panel.at(s.x + x, middle() + y, z)); }
        setBounds(r.expanded(1).getSmallestIntegerContainer());
        if (s.look == Look::bar) strip = [&] { juce::Path p; p.startNewSubPath(panel.at(s.x - 14, s.y - 36, .26f)); for (auto q : { panel.at(s.x + 14.5f, s.y - 36, .26f), panel.at(s.x + 14.5f, s.y + 30), panel.at(s.x - 14, s.y + 30) }) p.lineTo(q); p.closeSubPath(); return p; }();
    }
    ~Dial() override { if (held && drag) drag(false); }   // the window can close in the middle of a turn
    float middle() const { return core ? coreY : spot.look == Look::big ? spot.y - 2 : spot.y; }
    std::function<void()> touched, remember; std::function<void(bool)> drag; Spot spot; int id; bool core = false, asleep = false;
    bool hitTest(int x, int y) override { if (!core) return true; const auto q = panel.flat({ float(x + getX()), float(y + getY()) }, .1f); return q.getDistanceFrom({ coreX, coreY }) < 86; }
    void mouseEnter(const juce::MouseEvent& e) override { Slider::mouseEnter(e); if (touched) touched(); repaint(); }
    void mouseExit(const juce::MouseEvent& e) override { Slider::mouseExit(e); repaint(); }
    void mouseDown(const juce::MouseEvent& e) override { if (remember) remember(); from = e.position; was = valueToProportionOfLength(getValue()); held = true; if (drag) drag(true); }
    void mouseDrag(const juce::MouseEvent& e) override { if (!held) return; const double px = double((e.position.x - from.x) * .6f + (from.y - e.position.y)); from = e.position; was = juce::jlimit(0.0, 1.0, was + px / (core ? 260 : spot.look == Look::bar ? 110 : 170) * (e.mods.isShiftDown() ? .15 : 1)); setValue(proportionOfLengthToValue(was), juce::sendNotificationSync); }
    void mouseUp(const juce::MouseEvent&) override { if (held && drag) drag(false); held = false; repaint(); }
    void mouseDoubleClick(const juce::MouseEvent&) override { if (isDoubleClickReturnEnabled()) { if (drag && !held) drag(true); setValue(getDoubleClickReturnValue(), juce::sendNotificationSync); if (drag && !held) drag(false); was = valueToProportionOfLength(getValue()); } }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { const auto t = juce::Time::getMillisecondCounter(); if (remember && t - lastWheel > 600) remember(); lastWheel = t; if (getInterval() < 1) { Slider::mouseWheelMove(e, w); return; }
        swipe += (std::abs(w.deltaX) > std::abs(w.deltaY) ? -w.deltaX : w.deltaY) * (w.isReversed ? -1.0f : 1.0f); if (std::abs(swipe) < .12f) return; if (drag && !held) drag(true); setValue(getValue() + (swipe > 0 ? 1 : -1), juce::sendNotificationSync); if (drag && !held) drag(false); swipe = 0; }   // one undo per scroll
    void valueChanged() override { repaint(); }
    void paint(juce::Graphics& g) override {
        g.addTransform(juce::AffineTransform::translation(float(-getX()), float(-getY()))); const float v = float(valueToProportionOfLength(getValue())); const bool hot = (isMouseOver() || held) && !asleep; const float cx = core ? coreX : spot.x, cy = middle();
        const auto around = [&](float r, float t, float z) { const float a = juce::degreesToRadians((core ? 130.0f + 280 * t : 135.0f + 270 * t)); return panel.at(cx + r * std::cos(a), cy + r * std::sin(a), z); };
        if (spot.look == Look::bar && !core) {
            const int f = juce::jlimit(0, faderSteps - 1, juce::roundToInt(v * float(faderSteps - 1))); const float w = faderArea.x1 - faderArea.x0, h = faderArea.y1 - faderArea.y0; const float capY = spot.y + 16 - 40 * v;
            { juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(strip); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImageTransformed(sheet, juce::AffineTransform::scale(.5f).translated(faderArea.x0 - w * float(f % faderCols), faderArea.y0 - h * float(f / faderCols))); }
            if (!asleep) { g.setColour(hotRed.withAlpha(hot ? 1.0f : .8f)); g.drawLine({ panel.at(cx, capY + 8, .01f), panel.at(cx, spot.y + 23, .01f) }, 2.2f); g.drawLine({ panel.at(cx - 6, capY, .25f), panel.at(cx + 6, capY, .25f) }, hot ? 2.2f : 1.6f); }
            return;
        }
        // lights around it, up to where it stands. Knobs with a middle light up from the middle
        const float zero = info[id].lo < 0 && id != volume ? float(valueToProportionOfLength(0)) : 0, r = core ? 0 : knobSize(spot.look), lo = juce::jmin(v, zero) - .001f, hi = juce::jmax(v, zero) + .001f; const int dots = core ? 30 : 10;
        if (!asleep) for (int i = 0; i <= dots; ++i) { const float t = float(i) / float(dots); if (t < lo || t > hi || (core && v < .002f)) continue; g.setColour(hotRed.withAlpha(hot ? 1.0f : .9f)); if (core) g.drawLine({ around(90, t, .004f), around(i % 5 ? 95.0f : 99.0f, t, .004f) }, 2); else g.fillEllipse(juce::Rectangle<float>(3.2f, 3.2f).withCentre(around(r + 8, t, .003f))); }
        const float z = core ? .252f : knobTop(spot.look); const Pt a = around(core ? 65.0f : r * .1f, v, z), b = around(core ? 77.0f : r * .72f, v, z), a2 = core ? a : around(r * .8f, v, z - .06f), b2 = core ? b : around(r * 1.0f, v, z - .06f);
        if (core) { g.setColour(hotRed.withAlpha(.35f)); g.drawLine({ a, b }, 9); g.setColour(hotRed); g.drawLine({ a, b }, 5); g.setColour(juce::Colours::white.withAlpha(.8f)); g.drawLine({ a, b }, 1.6f); return; }
        const float fat = spot.look == Look::big ? 3.4f : 2.4f; g.setColour(asleep ? juce::Colour(0xff5b6064) : hot ? hotRed : juce::Colour(0xff0b0c0e)); g.drawLine({ a, b }, fat); g.setColour(asleep ? juce::Colour(0xff5b6064) : hot ? hotRed : ice); g.drawLine({ a2, b2 }, fat);
    }
private:
    juce::Image sheet; juce::Path strip; Pt from; double was = 0; bool held = false; float swipe = 0; juce::uint32 lastWheel = 0;
};

class Face final : public juce::Component, private juce::Timer {
public:
    explicit Face(DaxProcessor& pr) : p(pr) {
        loadPictures(); setSize(panelW, panelH); setWantsKeyboardFocus(true); setOpaque(true);
        const auto add = [this](const Spot& s, int id) {
            auto d = std::make_unique<Dial>(s, id, art[aFader]); addAndMakeVisible(*d); links.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state, info[id].id, *d));
            d->touched = [this, id] { tell(id); }; d->remember = [this] { p.remember(); }; d->drag = [this, id](bool on) { auto* q = p.param(id); if (on) q->beginChangeGesture(); else q->endChangeGesture(); }; dials.push_back(std::move(d)); };
        add({ Look::big, "rage", "RAGE", coreX, coreY, 200 }, rage); for (auto& s : spots) if (s.look != Look::window && s.look != Look::toggle) add(s, idNamed(s.id));
        naming.setFont(type(20)); naming.setInputRestrictions(28); naming.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff16090b)); naming.setColour(juce::TextEditor::textColourId, glowRed); naming.setColour(juce::TextEditor::highlightColourId, juce::Colour(0xff7a1c26)); naming.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white); naming.setColour(juce::CaretComponent::caretColourId, glowRed); naming.setColour(juce::TextEditor::outlineColourId, dimRed); naming.setColour(juce::TextEditor::focusedOutlineColourId, glowRed); naming.setSelectAllWhenFocused(true);
        naming.onReturnKey = [this] { finish(true); }; naming.onEscapeKey = [this] { finish(false); }; naming.onFocusLost = [this] { finish(false); }; addChildComponent(naming); naming.setBounds(0, 0, 300, 32); naming.setTransform(juce::AffineTransform::translation(-150, -16).followedBy(panel.stand(625, 95, .162f)));
        menus.setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff0d1114)); menus.setColour(juce::PopupMenu::textColourId, ice); menus.setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff9c1826)); menus.setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white); menus.setColour(juce::PopupMenu::headerTextColourId, glowRed);
        refresh(); startTimerHz(30);
    }
    ~Face() override { if (mouseNote >= 0) p.keys.noteOff(1, mouseNote, 0); }
    enum Art { aBase, aLit, aHot, aFader, aSpin, artCount };
    void loadPictures() {   // unpacked once and shared by every open Daxter window
        static const char* const files[] { "base_jpg", "lit_jpg", "hot_jpg", "fader_jpg", "spin_jpg" };
        for (int i = 0; i < artCount; ++i) {
            const auto key = juce::int64(0x64617800) + i; art[i] = juce::ImageCache::getFromHashCode(key); if (art[i].isValid()) continue; int n = 0; const auto* d = BinaryData::getNamedResource(files[i], n); if (!d) { jassertfalse; continue; } auto im = juce::SoftwareImageType().convert(juce::ImageFileFormat::loadFrom(d, size_t(n)));
            if (i == aHot) { im = im.convertedToFormat(juce::Image::ARGB); print(im, { -hotArea.x0, -hotArea.y0 }); int k = 0; const auto* q = BinaryData::getNamedResource("hotmask_png", k); const auto mask = juce::SoftwareImageType().convert(juce::ImageFileFormat::loadFrom(q, size_t(k)).rescaled(im.getWidth(), im.getHeight())).convertedToFormat(juce::Image::RGB); juce::Image::BitmapData a(im, juce::Image::BitmapData::readWrite); const juce::Image::BitmapData b(mask, juce::Image::BitmapData::readOnly); for (int y = 0; y < im.getHeight(); ++y) for (int x = 0; x < im.getWidth(); ++x) a.setPixelColour(x, y, a.getPixelColour(x, y).withAlpha(b.getPixelColour(x, y).getRed())); }
            else if (i <= aLit) print(im, {});
            art[i] = juce::NativeImageType().convert(im); juce::ImageCache::addImageToCache(art[i], key);
        }
    }
    static void print(juce::Image& im, Pt shift) {   // all lettering, set in the Mac's own Helvetica
        juce::Graphics g(im); g.addTransform(juce::AffineTransform::translation(shift).scaled(2));
        for (auto& t : titles) write(g, panel, t.text, t.x, t.y, .004f, 140, 10.2f, ice, juce::Justification::centredLeft); for (auto& s : spots) write(g, panel, s.label, s.x, s.y + 36, .004f, s.w - 2, 9.4f, ice);
        write(g, panel, "RAGE", coreX, coreY + 97, .004f, 80, 11.5f, ice, juce::Justification::centred, true, .12f); for (auto& b : pushes) write(g, deck, b.label, (b.x0 + b.x1) / 2, 505.8f, .104f, b.x1 - b.x0 - 6, 13, juce::Colour(0xff14181b));
        write(g, deck, String(JucePlugin_Name).toUpperCase(), 640, 505, .004f, 240, 15, ice, juce::Justification::centred, true, .32f);
    }
    // ---- where things are
    static const Spot& spotOf(int i) { return spots[i]; } static juce::Path shape(const Spot& s) { const float w = s.look == Look::window ? juce::jmin(s.w - 8, 56.0f) / 2 : 10.0f, h = s.look == Look::window ? 11.0f : 10.0f; return panel.box(s.x - w, s.y - h, s.x + w, s.y + h, s.look == Look::window ? .03f : .09f, 0); }
    static juce::Path shape(int b) { return deck.box(pushes[b].x0, 495, pushes[b].x1, 515, .10f, 0); }
    static juce::Path white(int i) { const auto& b = whiteKeys[i]; return deck.box(b.x0 + .9f, b.y0, b.x1 - .9f, b.y1, .14f, 0); } static juce::Path black(int i) { const auto& b = blackKeys[i]; return deck.box(b.x0, b.y0, b.x1, b.y1, .33f, .145f); }
    static juce::Path screenShape() { juce::Path q; for (int i = 0; i < 64; ++i) { const float t = float(i) * .0981748f, c = std::cos(t), s = std::sin(t); const auto at = panel.at(640 + 188 * std::copysign(std::pow(std::abs(c), .4f), c), 88 + 40 * std::copysign(std::pow(std::abs(s), .4f), s), .155f); if (i) q.lineTo(at); else q.startNewSubPath(at); } q.closeSubPath(); return q; }
    int noteOfWhite(int i) const { static const int st[] { 0, 2, 4, 5, 7, 9, 11 }; return 36 + 12 * oct + i / 7 * 12 + st[i % 7]; }
    static int whiteBefore(int b) { static const int w[] { 0, 1, 3, 4, 5 }; return b / 5 * 7 + w[b % 5]; }
    int noteOfBlack(int b) const { return noteOfWhite(whiteBefore(b)) + 1; }
    int keyAt(Pt q) const { for (int b = 0; b < int(std::size(blackKeys)); ++b) if (black(b).contains(q)) return noteOfBlack(b); for (int i = 0; i < int(std::size(whiteKeys)); ++i) if (white(i).contains(q)) return noteOfWhite(i); return -1; }
    static int buttonAt(Pt q) { for (int b = 0; b < buttonCount; ++b) if (shape(b).contains(q)) return b; return -1; }
    static int switchAt(Pt q) { for (int i = 0; i < int(std::size(spots)); ++i) if ((spots[i].look == Look::window || spots[i].look == Look::toggle) && shape(spots[i]).contains(q)) return i; return -1; }
    // ---- drawing
    static juce::Path outside(const juce::Path& hole) { juce::Path all; all.setUsingNonZeroWinding(false); all.addRectangle(0.0f, 0.0f, float(panelW), float(panelH)); all.addPath(hole); return all; }
    void lit(juce::Graphics& g, const juce::Path& where, const juce::Path* without = nullptr) const { juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(where); if (without) g.reduceClipRegion(outside(*without)); g.setOpacity(1); g.drawImage(art[aLit], getLocalBounds().toFloat()); }
    void paint(juce::Graphics& g) override {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(art[aBase], getLocalBounds().toFloat()); const auto clip = g.getClipBounds().toFloat();
        const juce::Rectangle<float> spill { hotArea.x0, hotArea.y0, hotArea.x1 - hotArea.x0, hotArea.y1 - hotArea.y0 }; if (glowStep > 0 && spill.intersects(clip)) { juce::Graphics::ScopedSaveState keep(g); g.setOpacity(float(glowStep) / glowSteps); g.drawImage(art[aHot], spill); }   // the core's light on the panel and the keys
        for (int i = 0; i < int(std::size(whiteKeys)); ++i) if (down(noteOfWhite(i))) {   // a white key that is down, with the blue ones that stay up left alone
            const auto k = white(i); if (!k.getBounds().intersects(clip)) continue; juce::Path up; for (int b = 0; b < int(std::size(blackKeys)); ++b) if (!down(noteOfBlack(b)) && black(b).getBounds().intersects(k.getBounds())) up.addPath(black(b)); lit(g, k, &up);
            juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(k); g.reduceClipRegion(outside(up)); const auto& q = whiteKeys[i]; const auto a = deck.at((q.x0 + q.x1) / 2, q.y0 + 60, .05f), b = deck.at((q.x0 + q.x1) / 2, q.y1, .05f); g.setGradientFill({ hotRed.withAlpha(.0f), a.x, a.y, hotRed.withAlpha(.62f), b.x, b.y, false }); g.fillPath(deck.box(q.x0 + 1.5f, q.y0, q.x1 - 1.5f, q.y1, .055f, .005f)); }
        for (int i = 0; i < int(std::size(blackKeys)); ++i) if (down(noteOfBlack(i))) { const auto k = black(i); if (!k.getBounds().intersects(clip)) continue; lit(g, k); juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(k); const auto& q = blackKeys[i]; const auto a = deck.at((q.x0 + q.x1) / 2, q.y0 + 30, .23f), b = deck.at((q.x0 + q.x1) / 2, q.y1, .2f); g.setGradientFill({ hotRed.withAlpha(.0f), a.x, a.y, hotRed.withAlpha(.7f), b.x, b.y, false }); g.fillPath(k); }
        for (int b = 0; b < buttonCount; ++b) { const auto k = shape(b); if (!k.getBounds().intersects(clip)) continue; if ((b == bHold && p.hold) || b == pressed) lit(g, k); else if (b == over) { g.setColour(juce::Colours::white.withAlpha(.35f)); g.fillPath(k); } if (b == bUndo && p.past.empty()) { g.setColour(juce::Colour(0xff0c3350).withAlpha(.5f)); g.fillPath(k); } }
        for (int i = 0; i < int(std::size(spots)); ++i) { const auto& s = spots[i]; if (s.look != Look::window && s.look != Look::toggle) continue; const auto k = shape(s); if (!k.getBounds().intersects(clip)) continue; const int id = idNamed(s.id); if (s.look == Look::toggle) { if (p.value(id) > .5f) lit(g, k); else if (i == overSwitch) { g.setColour(hotRed.withAlpha(.3f)); g.fillPath(k); } } else { if (i == overSwitch) { g.setColour(hotRed.withAlpha(.22f)); g.fillPath(k); } write(g, panel, show(id, p.value(id)).toUpperCase(), s.x, s.y, .033f, juce::jmin(s.w - 8, 56.0f) - 4, 10, glowRed); } }
        paintCore(g, clip); paintScreen(g, clip);
    }
    static juce::Path glassShape() { juce::Path q; for (int i = 0; i < 72; ++i) { const float t = float(i) * .0872665f; const auto at = panel.at(coreX + 54.5f * std::cos(t), coreY + 54.5f * std::sin(t), .262f); if (i) q.lineTo(at); else q.startNewSubPath(at); } q.closeSubPath(); return q; }
    void paintCore(juce::Graphics& g, juce::Rectangle<float> clip) const {   // the liquid under the glass turns while there is sound
        const juce::Rectangle<float> box { orbArea.x0, orbArea.y0, orbArea.x1 - orbArea.x0, orbArea.y1 - orbArea.y0 }; if (!box.intersects(clip) || !art[aSpin].isValid()) return; const float at = turn - std::floor(turn / spinSteps) * spinSteps; const int a = int(at) % spinSteps, b = (a + 1) % spinSteps; juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(glassShape());
        for (int k = 0; k < 2; ++k) { const int f = k ? b : a; g.setOpacity(k ? at - std::floor(at) : 1.0f); g.drawImageTransformed(art[aSpin], juce::AffineTransform::scale(.5f).translated(box.getX() - box.getWidth() * float(f % spinCols), box.getY() - box.getHeight() * float(f / spinCols))); }
        const float e = float(glowStep) / glowSteps; if (e < .55f) { g.setColour(juce::Colours::black.withAlpha((.55f - e) * .55f)); g.fillRect(box); } else { g.setColour(juce::Colour(0xffff4a3a).withAlpha((e - .55f) * .5f)); g.fillRect(box); }
    }
    void paintScreen(juce::Graphics& g, juce::Rectangle<float> clip) {
        const auto s = screenShape(); if (!s.getBounds().intersects(clip)) return; juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(s); constexpr float z = .162f; const auto left = juce::Justification::centredLeft; const auto& n = sounds()[size_t(p.sound.load())]; const auto m = p.mine(); const bool fresh = m == p.unnamed;
        const auto line = [&](const String& t, float y, float px, juce::Colour c, bool bold = true) { juce::Graphics::ScopedSaveState k2(g); g.addTransform(panel.stand(580, y, z)); g.setColour(c); const auto f = type(px, bold); juce::GlyphArrangement a; a.addFittedText(f, t, -106, -px, 232, px * 2, left, 1, .55f); a.draw(g); };
        if (naming.isVisible()) { line(clash ? "THAT NAME IS TAKEN, TRY ANOTHER" : renaming.isNotEmpty() ? "NEW NAME, THEN PRESS RETURN" : "NAME IT, THEN PRESS RETURN", 64, 10.5f, dimRed.brighter(.25f)); return; }
        line((fresh ? "RANDOM, FROM " + String(n.name) : m.isNotEmpty() ? String("MY SOUNDS") : String(n.group) + "   " + String(p.sound.load() + 1) + " / " + String(numSounds)).toUpperCase(), 62, 10.5f, dimRed.brighter(.25f));
        line(title(), 82, 24, glowRed); line(note.isNotEmpty() ? note : m.isNotEmpty() ? (fresh ? String("Press SAVE to keep it") : "Based on " + String(n.name)) : String(n.heard), 104, 12, note.isNotEmpty() ? juce::Colour(0xffffc9cc) : dimRed.brighter(.25f), note.isNotEmpty());
        juce::Path q; const int size = int(p.scope.size()), from = p.scopeAt; int zero = 0; for (int i = 1; i < size / 2; ++i) if (p.scope[size_t((from + i - 1) % size)] < 0 && p.scope[size_t((from + i) % size)] >= 0) { zero = i; break; }
        for (int i = 0; i < size / 2; ++i) { const auto at = panel.at(716 + 88 * float(i) / float(size / 2 - 1), 84 - 24 * juce::jlimit(-1.0f, 1.0f, p.scope[size_t((from + zero + i) % size)].load() * 1.5f), z); if (i) q.lineTo(at); else q.startNewSubPath(at); } g.setColour(glowRed.withAlpha(.25f)); g.strokePath(q, juce::PathStrokeType(4)); g.setColour(glowRed); g.strokePath(q, juce::PathStrokeType(1.5f));
        if (p.value(arp) > .5f) for (int i = 0; i < 16; ++i) { const auto st = patternStep(juce::roundToInt(p.value(apat)), i); const bool now = i == p.arpLight; g.setColour(now ? juce::Colours::white : glowRed.withAlpha(st.on ? (st.accent ? .9f : .55f) : .16f)); const float r = now ? 4.4f : 3.2f; g.fillEllipse(juce::Rectangle<float>(r, r).withCentre(panel.at(718 + 5.6f * float(i), 118, z))); }
    }
    bool down(int n) const { return n >= 0 && n < 128 && p.keys.isNoteOnForChannels(0xffff, n); }
    String title() const { const auto m = p.mine(); return m.isNotEmpty() ? m.trim() : String(sounds()[size_t(p.sound.load())].name); }
    // ---- telling him what a control does right now, and why it might be silent
    String needs(int i) const {
        const auto v = [this](int k) { return p.value(k); }; const bool two = v(v2) > .01f || v(fm) > .01f || v(ring) > .01f || v(dax::sync) > .5f, lfo = v(lpitch) > .01f || v(lcut) > .01f || v(lshape) > .01f || v(lamp) > .01f;
        if (i >= amode && i <= apat && v(arp) < .5f) return "turn on ARPEGGIATOR"; if ((i == w2 || i == t2 || i == f2 || i == s2) && !two) return "turn up OSC 2 LEVEL"; if ((i == s1 || i == w1 || i == t1) && v(v1) < .01f && v(dax::sync) < .5f) return "turn up OSC 1 LEVEL"; if ((i == detune || i == spread) && v(players) < 1.5f) return "turn up UNISON"; if (i == ptime && std::abs(v(penv)) < .5f) return "turn up PITCH ENV";
        if (i >= fa && i <= fr && std::abs(v(fenv)) < .01f) return "turn up FILTER ENV"; if (i >= lwave && i <= lsync && !lfo) return "turn up an LFO knob"; if (i == dtype && v(dist) < .003f && v(rage) < .003f) return "turn up DESTROY"; if ((i == etime || i == efeed) && (v(echo) < .003f || v(wet) < .003f)) return "turn up ECHO"; if ((i == size_ || i == bloom) && ((v(reverb) < .003f && v(wet) <= 1) || v(wet) < .003f)) return "turn up REVERB"; if ((i == echo || i == reverb) && v(wet) < .003f) return "DRY / WET is all dry"; if (i == lrate) return "for arps use SPEED"; return {};
    }
    void tell(int i) { const auto why = needs(i); say(String(info[i].name) + "  " + (i == lrate && p.value(lsync) > .5f ? lfoSpeed(p.value(i)) : show(i, p.value(i))) + (why.isEmpty() ? String() : "  (" + why + ")")); }
    void refresh() {   // what double-click returns each control to, and which ones are resting
        const auto b = valuesOf(p.sound); for (auto& d : dials) d->setDoubleClickReturnValue(true, double(isHis(d->id) ? info[d->id].start : b[size_t(d->id)])); seen = p.version; repaint();
    }
    // ---- hands
    void mouseMove(const juce::MouseEvent& e) override { const auto q = e.position; const int o = buttonAt(q), k = o < 0 ? switchAt(q) : -1; if (o != over || k != overSwitch) { over = o; overSwitch = k; repaint(); } if (k >= 0) tell(idNamed(spots[k].id)); setMouseCursor(o >= 0 || k >= 0 || screenShape().contains(q) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseExit(const juce::MouseEvent&) override { if (over >= 0 || overSwitch >= 0) { over = overSwitch = -1; repaint(); } }
    void mouseDown(const juce::MouseEvent& e) override {
        const auto q = e.position; finish(false); focus(); if (screenShape().contains(q)) { soundMenu(); return; } if (const int b = buttonAt(q); b >= 0) { pressed = b; repaint(); press(b); return; }
        if (const int k = switchAt(q); k >= 0) { const int id = idNamed(spots[k].id); if (spots[k].look == Look::toggle) { p.remember(); set(id, p.value(id) > .5f ? 0.0f : 1.0f); tell(id); repaint(); } else choices(k); return; } if (const int n = keyAt(q); n >= 0) playKey(n, q);
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (mouseNote >= 0) if (const int n = keyAt(e.position); n >= 0 && n != mouseNote) playKey(n, e.position); }
    void mouseUp(const juce::MouseEvent&) override { if (mouseNote >= 0) p.keys.noteOff(1, mouseNote, 0); mouseNote = -1; if (pressed >= 0) { pressed = -1; repaint(); } }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {   // scrolling over a little window steps through its choices
        const int k = switchAt(e.position); if (k < 0 || spots[k].look != Look::window) return; wheel += w.isReversed ? -w.deltaY : w.deltaY; if (std::abs(wheel) < .12f) return; const int by = wheel > 0 ? -1 : 1, id = idNamed(spots[k].id); wheel = 0; const auto t = juce::Time::getMillisecondCounter(); if (t - lastWheel > 600) p.remember(); lastWheel = t; set(id, juce::jlimit(info[id].lo, info[id].hi, p.value(id) + float(by))); tell(id); repaint();
    }
    void playKey(int n, Pt q) { if (mouseNote >= 0) p.keys.noteOff(1, mouseNote, 0); mouseNote = n; const float y = deck.flat(q, .14f).y; p.keys.noteOn(1, n, juce::jlimit(.35f, 1.0f, .45f + .55f * (y - whiteKeys[0].y0) / (whiteKeys[0].y1 - whiteKeys[0].y0))); }   // nearer the front edge is harder
    bool keyPressed(const juce::KeyPress& k) override { if (k == juce::KeyPress::leftKey || k == juce::KeyPress::upKey) { step(-1); return true; } if (k == juce::KeyPress::rightKey || k == juce::KeyPress::downKey) { step(1); return true; } return false; }
    void press(int b) {
        if (b == bPrev) step(-1); if (b == bNext) step(1); if (b == bSave) saveMenu(); if (b == bShuffle) { p.remember(); p.shuffle(); note.clear(); } if (b == bUndo) say(p.undo() ? "Took that back" : "Nothing to undo"); if (b == bOctdown || b == bOctup) { if (mouseNote >= 0) p.keys.noteOff(1, mouseNote, 0); mouseNote = -1; oct = juce::jlimit(-2, 4, oct + (b == bOctup ? 1 : -1)); say("Keyboard starts at " + juce::MidiMessage::getMidiNoteName(noteOfWhite(0), true, true, 3)); }
        if (b == bHold) { p.hold = !p.hold; say(p.hold ? "Notes hold until you turn this off" : "Hold is off"); } if (b == bPanic) { p.hold = false; for (int c = 1; c <= 16; ++c) p.keys.allNotesOff(c); p.panic = true; say("Everything stopped"); } repaint();
    }
    void set(int id, float v) { auto* q = p.param(id); q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1(v)); q->endChangeGesture(); }
    // ---- sounds
    std::vector<Scene> all() const { std::vector<Scene> v; Scene s = p.now(); for (int i = 0; i < numSounds; ++i) { DaxProcessor::start(s, i); v.push_back(s); } for (auto& m : DaxProcessor::saved()) v.push_back(m.scene); return v; }
    void step(int by) { const auto a = all(); int at = p.sound; const auto m = p.mine(); for (int i = 0; i < int(a.size()); ++i) if (m.isNotEmpty() && a[size_t(i)].mine == m) at = i; const int n = int(a.size()); choose(a[size_t((at + by + n) % n)]); }
    void choose(const Scene& s) { finish(false); p.remember(); p.load(s); p.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true)); note.clear(); repaint(); focus(); }
    juce::PopupMenu::Options under(juce::Rectangle<float> r) { return juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(r.toNearestInt())); }
    void choices(int k) {
        const int id = idNamed(spots[k].id); juce::PopupMenu m; m.setLookAndFeel(&menus); for (int i = 0; i <= int(info[id].hi); ++i) m.addItem(1 + i, info[id].names[i], true, i == juce::roundToInt(p.value(id)));
        m.showMenuAsync(under(shape(spots[k]).getBounds()), [safe = juce::Component::SafePointer<Face>(this), id](int r) { if (!safe || r == 0) return; safe->p.remember(); safe->set(id, float(r - 1)); safe->tell(id); safe->repaint(); });
    }
    void soundMenu() {
        juce::PopupMenu m; m.setLookAndFeel(&menus); const auto his = DaxProcessor::saved(); juce::PopupMenu own; for (size_t i = 0; i < his.size(); ++i) own.addItem(1000 + int(i), his[i].name, true, his[i].name == p.mine()); if (!his.empty()) { m.addSubMenu("My sounds", own); m.addSeparator(); }
        String g; juce::PopupMenu sub; int in = 0; for (int i = 0; i <= numSounds; ++i) { const String next = i < numSounds ? sounds()[size_t(i)].group : ""; if (next != g) { if (g.isNotEmpty()) m.addSubMenu(g + "  (" + String(in) + ")", sub); sub = juce::PopupMenu(); g = next; in = 0; } if (i < numSounds) { if (in > 0 && in % 17 == 0) sub.addColumnBreak(); ++in; sub.addItem(1 + i, sounds()[size_t(i)].name, true, i == p.sound && p.mine().isEmpty()); } }
        m.showMenuAsync(under(screenShape().getBounds()), [safe = juce::Component::SafePointer<Face>(this), his](int r) { if (!safe || r == 0) return; Scene s = safe->p.now(); if (r >= 1000) s = his[size_t(r - 1000)].scene; else DaxProcessor::start(s, r - 1); safe->choose(s); });
    }
    void saveMenu() {
        const auto m = p.mine(); if (m.isEmpty() || m == p.unnamed || DaxProcessor::taken(m) == juce::File()) { ask(false); return; } juce::PopupMenu q; q.setLookAndFeel(&menus); q.addItem(1, "Save over \"" + m + "\""); q.addItem(2, "Save as a new sound..."); q.addItem(3, "Rename \"" + m + "\"..."); q.addSeparator(); q.addItem(4, "Move \"" + m + "\" to the Trash");
        q.showMenuAsync(under(shape(int(bSave)).getBounds()), [safe = juce::Component::SafePointer<Face>(this), m](int r) { if (!safe) return; auto& pr = safe->p; if (r == 1) safe->say(pr.save(m, true).isNotEmpty() ? "Saved" : "Couldn't save that"); if (r == 2) safe->ask(false); if (r == 3) safe->ask(true); if (r == 4) { const bool gone = DaxProcessor::taken(m).moveToTrash(); if (gone) pr.setMine({}); safe->say(gone ? "Moved to the Trash" : "Couldn't move it"); } safe->repaint(); });
    }
    void ask(bool rename) { clash = false; renaming = rename ? p.mine() : String(); naming.setText(rename ? p.mine() : p.mine() == p.unnamed ? String("My Sound") : "My " + title(), false); naming.setVisible(true); naming.toFront(false); if (naming.isShowing()) naming.grabKeyboardFocus(); repaint(); }
    void finish(bool keep) {
        if (!naming.isVisible()) return; const auto t = naming.getText(); if (!keep) { naming.setVisible(false); note.clear(); repaint(); return; }
        if (renaming.isNotEmpty()) { if (!p.rename(renaming, t)) { clash = true; naming.selectAll(); repaint(); return; } naming.setVisible(false); say("Renamed"); } else { const auto as = p.save(t, false); naming.setVisible(false); say(as.isEmpty() ? String("Couldn't save that") : "Saved as " + as); } repaint(); focus();
    }
    void say(const String& t) { note = t; quietFor = 75; repaint(screenShape().getBounds().getSmallestIntegerContainer()); }
    void focus() { if (isShowing() && !naming.isVisible()) grabKeyboardFocus(); }
    static juce::Rectangle<int> keyArea() { return white(0).getBounds().getUnion(white(28).getBounds()).expanded(4).getSmallestIntegerContainer(); }
    void timerCallback() override {
        if (p.version != seen) refresh(); unsigned h = 0; for (int n = 0; n < 128; ++n) if (down(n)) h = h * 31 + unsigned(n) + 1; if (h != keysDown) { keysDown = h; repaint(keyArea()); }
        unsigned bits = 17; for (auto& s : spots) if (s.look == Look::window || s.look == Look::toggle) bits = bits * 31 + unsigned(juce::roundToInt(p.value(idNamed(s.id)))); if (bits != switches) { switches = bits; repaint(); } if (p.past.empty() != noPast) { noPast = p.past.empty(); repaint(shape(int(bUndo)).getBounds().expanded(2).getSmallestIntegerContainer()); }
        const float l = p.loud, want = juce::jlimit(0.0f, 1.0f, p.value(rage) * .45f + std::pow(juce::jmin(1.0f, l * 1.3f), .6f) * (.5f + .3f * p.value(rage))); level += (want - level) * (want > level ? .6f : .12f); const int g = juce::roundToInt(level * glowSteps); const bool spinning = level > .02f; if (g != glowStep) { glowStep = g; repaint(juce::Rectangle<float>(hotArea.x0, hotArea.y0, hotArea.x1 - hotArea.x0, hotArea.y1 - hotArea.y0).getSmallestIntegerContainer()); }
        if (spinning) { turn += .15f + level * .8f; if (turn >= float(spinSteps)) turn -= float(spinSteps); repaint(juce::Rectangle<float>(orbArea.x0, orbArea.y0, orbArea.x1 - orbArea.x0, orbArea.y1 - orbArea.y0).getSmallestIntegerContainer()); }
        const bool on = l > .0005f || p.arpLight >= 0; if (on || wasOn) repaint(screenShape().getBounds().getSmallestIntegerContainer()); wasOn = on; if (quietFor > 0 && --quietFor == 0) { note.clear(); repaint(screenShape().getBounds().getSmallestIntegerContainer()); }
    }
    static constexpr int glowSteps = 20; DaxProcessor& p; juce::Image art[artCount]; std::vector<std::unique_ptr<Dial>> dials; std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> links; juce::TextEditor naming; juce::LookAndFeel_V4 menus; String note, renaming;
    bool clash = false, wasOn = false, noPast = true; int seen = -1, oct = 0, over = -1, overSwitch = -1, pressed = -1, mouseNote = -1, quietFor = 0, glowStep = 0; unsigned keysDown = 0, switches = 0; float level = 0, turn = 0, wheel = 0; juce::uint32 lastWheel = 0;
};

class DaxEditor final : public juce::AudioProcessorEditor {
public:
    explicit DaxEditor(DaxProcessor& pr) : AudioProcessorEditor(pr), p(pr), face(pr) { addAndMakeVisible(face); setResizable(true, true); getConstrainer()->setFixedAspectRatio(double(panelW) / panelH); setResizeLimits(800, 530, 2560, 1696); setSize(p.width, juce::roundToInt(float(p.width) * panelH / panelW)); ready = true; }
    void resized() override { face.setTransform(juce::AffineTransform::scale(float(getWidth()) / panelW, float(getHeight()) / panelH)); if (ready) p.width = getWidth(); }
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff1a1714)); }
    DaxProcessor& p; Face face; bool ready = false;
};
juce::AudioProcessorEditor* DaxProcessor::createEditor() { return new DaxEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DaxProcessor(); }
