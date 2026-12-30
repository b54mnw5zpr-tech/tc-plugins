#include "../Machine.h"
#include "LuigiData.h"
#include "Shuffle.h"
#include "Layout.h"
namespace luigi_ {
using namespace lui;
using juce::String;

static const int numSounds = int(sounds().size());
static int idNamed(const String& id) { for (int i = 0; i < count; ++i) if (id == info[i].id) return i; return -1; }
static String hostId(int i) { return "lui_" + String(info[i].id); }   // how the song knows it: never change
static String nameOf(int i) { return String(info[i].name); }
static String show(int i, float v) {
    const auto n = juce::roundToInt(v); const auto sign = String(v > 0 ? "+" : "");
    if (i == wet) return v < .005f ? String("Totally dry") : v > 1.995f ? String("Swimming") : String(juce::roundToInt(v * 100)) + "%";
    switch (info[i].unit) {
        case percent: break; case bipolar: return sign + String(juce::roundToInt(v * 100)) + "%"; case semis: return sign + String(n) + " st"; case cents: return (info[i].lo < 0 ? sign : String()) + String(v, 1) + " ct";
        case hertz: return v < 1000 ? String(n) + " Hz" : String(v / 1000, 2) + " kHz"; case seconds: return v < 1 ? String(v * 1000, v < .01f ? 1 : 0) + " ms" : String(v, 2) + " s";
        case lfoHz: return String(v, 2) + " Hz"; case decibels: return String(v, 1) + " dB"; case onoff: return v > .5f ? "On" : "Off"; case list: return info[i].names[juce::jlimit(0, int(info[i].hi), n)]; case whole: return String(n); case stops: return String(v * 8, 1) + " of 8";
    }
    return String(juce::roundToInt(v * 100)) + "%";
}
static float parse(int i, const String& t) {
    const float v = t.getFloatValue(); if (i == wet) return t.startsWithIgnoreCase("t") ? 0 : t.startsWithIgnoreCase("s") ? 2 : v / 100;
    switch (info[i].unit) {
        case percent: case bipolar: return v / 100; case hertz: return t.containsIgnoreCase("k") ? v * 1000 : v; case seconds: return t.containsIgnoreCase("ms") ? v / 1000 : v; case onoff: return t.equalsIgnoreCase("on") ? 1.0f : t.equalsIgnoreCase("off") ? 0.0f : v;
        case list: for (int k = 0; k <= int(info[i].hi); ++k) if (t.trim().equalsIgnoreCase(info[i].names[k])) return float(k); return v; case stops: return v / 8; case semis: case cents: case lfoHz: case decibels: case whole: break;
    }
    return v;
}
struct Scene { int sound = 0; float trim = 1; String mine; Values v {}; };                 // everything the instrument is set to at one moment

class LuiProcessor : public tcv::Machine {
public:
    explicit LuiProcessor(juce::AudioProcessor& h) : tcv::Machine(h), state(h, nullptr, "Lui", layout()) { for (int i = 0; i < count; ++i) raw[size_t(i)] = state.getRawParameterValue(hostId(i)); }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
        juce::AudioProcessorValueTreeState::ParameterLayout l; const auto first = valuesOf(0);
        for (int i = 0; i < count; ++i) {
            juce::NormalisableRange<float> range(info[i].lo, info[i].hi); if (isSwitch(i) || info[i].unit == semis) range.interval = 1; else if (info[i].mid > info[i].lo && info[i].mid < info[i].hi) range.setSkewForCentre(info[i].mid);
            l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(hostId(i), 1), "Luigi " + nameOf(i), range, isHis(i) ? info[i].start : first[size_t(i)], juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return show(i, v); }).withValueFromStringFunction([i](const String& t) { return parse(i, t); })));
        }
        return l;
    }
    void prepareToPlay(double rate, int) override { sr = rate; push(); engine.prepare(rate); quietFor = 1e9; wasHeld = hold; engine.pedal(foot || hold); gain = target(); ready = true; }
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
        gain = g; loud = peak;
    }
    std::unique_ptr<juce::Component> face() override; float loudness() const override { return loud; } float waveAt(int i) const override { return scope[size_t((scopeAt + i) % int(scope.size()))]; }
    bool resting() const override { return asleep(); }
    String title() const override { const auto m = mine(); return m.isNotEmpty() ? m.trim() : String(sounds()[size_t(sound.load())].name); }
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
        return home.getChildFile("Audio/Presets/TC").getChildFile("Luigi");
       #else
        return home.getChildFile("TC").getChildFile("Luigi");
       #endif
    }
    static void write(juce::XmlElement& x, const Scene& s) { x.setAttribute("made", 1); x.setAttribute("sound", sounds()[size_t(s.sound)].name); x.setAttribute("trim", double(s.trim)); for (int i = 0; i < count; ++i) x.setAttribute(info[i].id, double(s.v[size_t(i)])); }
    static bool read(const juce::XmlElement& x, Scene& s) {   // by name, so sounds can be added or reordered later
        bool known = false; for (int i = 0; i < numSounds; ++i) if (const String n = x.getStringAttribute("sound"), is = sounds()[size_t(i)].name; n == is) { start(s, i); known = true; } if (!known) start(s, 0);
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
    void getStateInformation(juce::MemoryBlock& d) override { juce::XmlElement x("Lui"); write(x, now()); x.setAttribute("mine", mine()); x.setAttribute("window", width); juce::AudioProcessor::copyXmlToBinary(x, d); }
    void setStateInformation(const void* d, int n) override { const auto x = juce::AudioProcessor::getXmlFromBinary(d, n); if (!x || !x->hasTagName("Lui")) return; Scene s = now(); const bool known = read(*x, s); s.mine = x->getStringAttribute("mine"); if (!known && s.mine.isEmpty()) s.mine = x->getStringAttribute("sound"); width = juce::jlimit(800, 3000, x->getIntAttribute("window", width)); load(s, true); }
    float value(int i) const { return *raw[size_t(i)]; } juce::RangedAudioParameter* param(int i) const { return state.getParameter(hostId(i)); }
    juce::AudioProcessorValueTreeState state; juce::MidiKeyboardState keys; std::atomic<bool> hold { false }, panic { false }; std::atomic<int> sound { 0 }, version { 0 }, scopeAt { 0 }; std::array<std::atomic<float>, 512> scope {}; std::atomic<float> loud { 0 }, trim { levelOf(0) }, tempo { 120 }; int width = 1200;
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
static const juce::Colour gold { 0xffffcf8a }, dimGold { 0xffc99a5c }, amber { 0xffffb347 }, cream { 0xfff0e6cc }, ink { 0xff17110a }, bottle { 0xff1c3a29 }, coral { 0xffff7a48 };
using Pt = juce::Point<float>;


// The machine is photographed at an angle. A View turns a spot on one of its four flat faces, and a height above it, into a place on the picture
struct View {
    const float (*m)[4];
    Pt at(float x, float y, float z = 0) const { const auto row = [&](int i) { return m[i][0] * x + m[i][1] * y + m[i][2] * z + m[i][3]; }; const float w = row(2); return { row(0) / w, row(1) / w }; }
    juce::AffineTransform stand(float x, float y, float z = 0) const { const auto c = at(x, y, z), u = at(x + 1, y, z) - at(x - 1, y, z), v = at(x, y + 1, z) - at(x, y - 1, z); return { u.x / 2, v.x / 2, c.x, u.y / 2, v.y / 2, c.y }; }   // for writing on it
    juce::Path box(float x0, float y0, float x1, float y1, float z, float base) const {   // the outline of a block: its top, plus the front you can see
        juce::Path p; p.startNewSubPath(at(x0, y0, z)); for (auto q : { at(x1, y0, z), at(x1, y1, z), at(x1, y1, base), at(x0, y1, base), at(x0, y1, z) }) p.lineTo(q); p.closeSubPath(); return p;
    }
    Pt flat(Pt q, float z) const { float x = 640, y = 400; for (int i = 0; i < 12; ++i) { const auto t = stand(x, y, z), b = t.inverted(); const auto d = q.transformedBy(b); x += d.x; y += d.y; } return { x, y }; }   // and back again
};
static const View faces[4] { { faceView[0] }, { faceView[1] }, { faceView[2] }, { faceView[3] } }; static const View& keyDeck = faces[deck];
static void write(juce::Graphics& g, const View& v, const String& t, float x, float y, float z, float w, float px, juce::Colour c, juce::Justification how = juce::Justification::centred, bool bold = true, float space = 0) {
    juce::Graphics::ScopedSaveState keep(g); g.addTransform(v.stand(x, y, z)); g.setColour(c); g.setFont(type(px, bold).withExtraKerningFactor(space)); const float left = how.testFlags(juce::Justification::left) ? 0 : how.testFlags(juce::Justification::right) ? -w : -w / 2;
    juce::GlyphArrangement a; a.addFittedText(g.getCurrentFont(), t, left, -px, w, px * 2, how, 1, .6f); a.draw(g);
}
static juce::Rectangle<float> rect(const Box& b) { return { b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0 }; }
static float knobTop(const Spot& s) { return s.r < 20 ? .33f : .39f; }

// A knob, a fader or a drawbar. The body is in the picture already; this draws the pointer, the lights and the moving cap, and follows the mouse
struct Dial final : juce::Slider {
    Dial(const Spot& s, int i, const juce::Image& caps, const juce::Image& bars) : spot(s), id(i), sheet(s.look == Look::bar ? bars : caps), v(faces[s.face]) {
        setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0); setScrollWheelEnabled(true); setPopupMenuEnabled(false); onValueChange = [this] { if (touched && (isMouseOverOrDragging() || held)) touched(); };
        juce::Rectangle<float> r; bool first = true; const auto grow = [&](Pt p) { const juce::Rectangle<float> q(p.x, p.y, .01f, .01f); r = first ? q : r.getUnion(q); first = false; }; const auto a = reach();
        for (float x : { a.getX(), a.getRight() }) for (float y : { a.getY(), a.getBottom() }) for (float z : { 0.0f, slides() ? .32f : .36f }) grow(v.at(x, y, z)); setBounds(r.expanded(1).getSmallestIntegerContainer());
        if (slides()) { const float z = s.look == Look::bar ? .32f : .22f; const auto k = a; strip.startNewSubPath(v.at(k.getX(), k.getY(), z)); for (auto q : { v.at(k.getRight(), k.getY(), z), v.at(k.getRight(), k.getBottom(), z), v.at(k.getRight(), k.getBottom()), v.at(k.getX(), k.getBottom()), v.at(k.getX(), k.getY()) }) strip.lineTo(q); strip.closeSubPath(); }
    }
    ~Dial() override { if (held && drag) drag(false); }   // the window can close in the middle of a turn
    bool slides() const { return spot.look == Look::slider || spot.look == Look::bar; }
    juce::Rectangle<float> reach() const { const float r = spot.r; if (spot.look == Look::bar) return { spot.x - 20, 344, 40, 120 }; if (spot.look == Look::slider) return { spot.x - 15, spot.y - r - 9, 30, 2 * r + 17 }; const float a = r + 11; return { spot.x - a, spot.y - a, 2 * a, 2 * a }; }
    std::function<void()> touched, remember; std::function<void(bool)> drag; Spot spot; int id; bool asleep = false;
    Pt centre() const { return slides() ? Pt(spot.x, spot.look == Look::bar ? barIn + 12 + barTravel * float(valueToProportionOfLengthNow()) : spot.y) : Pt(spot.x, spot.y); }
    double valueToProportionOfLengthNow() const { return const_cast<Dial*>(this)->valueToProportionOfLength(getValue()); }
    bool hitTest(int x, int y) override { const auto q = v.flat({ float(x + getX()), float(y + getY()) }, slides() ? .12f : .2f); return slides() ? reach().contains(q) : q.getDistanceFrom({ spot.x, spot.y }) < spot.r + 9; }
    void mouseEnter(const juce::MouseEvent& e) override { Slider::mouseEnter(e); if (touched) touched(); repaint(); }
    void mouseExit(const juce::MouseEvent& e) override { Slider::mouseExit(e); repaint(); }
    void mouseDown(const juce::MouseEvent& e) override { if (remember) remember(); from = e.position; was = valueToProportionOfLength(getValue()); held = true; if (drag) drag(true); }
    void mouseDrag(const juce::MouseEvent& e) override {   // a drawbar is pulled towards you, so for those down is more
        if (!held) return; const double up = double(from.y - e.position.y), px = spot.look == Look::bar ? -up : spot.look == Look::slider ? up : up + double(e.position.x - from.x) * .6; from = e.position;
        was = juce::jlimit(0.0, 1.0, was + px / (spot.look == Look::bar ? 62 : spot.look == Look::slider ? 76 : 170) * (e.mods.isShiftDown() ? .15 : 1)); setValue(proportionOfLengthToValue(was), juce::sendNotificationSync);
    }
    void mouseUp(const juce::MouseEvent&) override { if (held && drag) drag(false); held = false; repaint(); }
    void mouseDoubleClick(const juce::MouseEvent&) override { if (isDoubleClickReturnEnabled()) { if (drag && !held) drag(true); setValue(getDoubleClickReturnValue(), juce::sendNotificationSync); if (drag && !held) drag(false); was = valueToProportionOfLength(getValue()); } }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { const auto t = juce::Time::getMillisecondCounter(); if (remember && t - lastWheel > 600) remember(); lastWheel = t; if (getInterval() < 1) { Slider::mouseWheelMove(e, w); return; }
        swipe += (std::abs(w.deltaX) > std::abs(w.deltaY) ? -w.deltaX : w.deltaY) * (w.isReversed ? -1.0f : 1.0f); if (std::abs(swipe) < .12f) return; if (drag && !held) drag(true); setValue(getValue() + (swipe > 0 ? 1 : -1), juce::sendNotificationSync); if (drag && !held) drag(false); swipe = 0; }   // one undo per scroll
    void valueChanged() override { repaint(); }
    void paint(juce::Graphics& g) override {
        g.addTransform(juce::AffineTransform::translation(float(-getX()), float(-getY()))); const float t = float(valueToProportionOfLength(getValue())); const bool hot = (isMouseOver() || held) && !asleep; const auto lamp = hot ? coral : amber;
        if (slides()) {
            const bool b = spot.look == Look::bar; const Box& area = b ? barArea : faderArea; const int steps = b ? barSteps : faderSteps, cols = b ? barCols : faderCols, f = juce::jlimit(0, steps - 1, juce::roundToInt(t * float(steps - 1))); const float w = area.x1 - area.x0, h = area.y1 - area.y0;
            { juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(strip); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImageTransformed(sheet, juce::AffineTransform::scale(.5f).translated(area.x0 - w * float(f % cols), area.y0 - h * float(f / cols))); }
            if (b) { if (hot) { const float y = barIn + barTravel * float(f) / float(steps - 1) + 10; g.setColour(juce::Colours::white.withAlpha(.35f)); g.fillPath(v.box(spot.x - 15, y - 9, spot.x + 15, y + 9, .302f, .302f)); } return; }
            const float y = spot.y + spot.r - 2 * spot.r * float(f) / float(steps - 1); if (!asleep && spot.y + spot.r - y > 9) { g.setColour(lamp.withAlpha(hot ? 1.0f : .85f)); g.drawLine({ v.at(spot.x, y + 8, .01f), v.at(spot.x, spot.y + spot.r - 1, .01f) }, 2.2f); }
            if (hot) { g.setColour(juce::Colours::white.withAlpha(.9f)); g.drawLine({ v.at(spot.x - 8, y, .208f), v.at(spot.x + 8, y, .208f) }, 1.8f); } return;
        }
        const float r = spot.r, z = knobTop(spot); const auto around = [&](float q, float at, float h) { const float a = juce::degreesToRadians(135.0f + 270 * at); return v.at(spot.x + q * std::cos(a), spot.y + q * std::sin(a), h); };
        const float zero = info[id].lo < 0 && id != volume ? float(valueToProportionOfLength(0)) : 0, lo = juce::jmin(t, zero) - .001f, hi = juce::jmax(t, zero) + .001f; const bool large = spot.look == Look::big; const int dots = large ? 20 : 8;   // lights up to where it stands. A knob with a middle lights up from the middle
        if (!asleep) for (int i = 0; i <= dots; ++i) { const float at = float(i) / float(dots); if (at < lo || at > hi) continue; const float d = large ? 3.4f : 2.9f; g.setColour(lamp.withAlpha(.3f)); g.fillEllipse(juce::Rectangle<float>(d * 2, d * 2).withCentre(around(r + 8, at, .003f))); g.setColour(lamp.brighter(.25f)); g.fillEllipse(juce::Rectangle<float>(d, d).withCentre(around(r + 8, at, .003f))); }
        const auto dead = juce::Colour(0xff7d7a6c); const bool pale = spot.colour == 'c'; const float fat = large ? 3.4f : r > 20 ? 2.8f : 2.3f;
        g.setColour(asleep ? dead : hot ? juce::Colour(0xffc7551f) : ink); g.drawLine({ around(r * .16f, t, z), around(r * .70f, t, z) }, fat); g.setColour(asleep ? dead : hot ? coral : pale ? bottle : cream); g.drawLine({ around(r * .78f, t, z - .03f), around(r * .97f, t, z - .05f) }, fat);
    }
private:
    juce::Image sheet; const View& v; juce::Path strip; Pt from; double was = 0; bool held = false; float swipe = 0; juce::uint32 lastWheel = 0;
};

class Face final : public juce::Component, private juce::Timer {
public:
    explicit Face(LuiProcessor& pr) : p(pr) {
        loadPictures(); setSize(panelW, panelH); setWantsKeyboardFocus(true); setOpaque(true);
        for (auto& s : spots) if (s.look != Look::toggle) {
            const int id = idNamed(s.id); auto d = std::make_unique<Dial>(s, id, art[aFader], art[aBar]); addAndMakeVisible(*d); links.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state, hostId(id), *d));
            d->touched = [this, id] { tell(id); }; d->remember = [this] { p.remember(); }; d->drag = [this, id](bool on) { auto* q = p.param(id); if (on) q->beginChangeGesture(); else q->endChangeGesture(); }; dials.push_back(std::move(d)); }
        naming.setFont(type(20)); naming.setInputRestrictions(28); naming.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff150f06)); naming.setColour(juce::TextEditor::textColourId, gold); naming.setColour(juce::TextEditor::highlightColourId, juce::Colour(0xff7a4a16)); naming.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white); naming.setColour(juce::CaretComponent::caretColourId, gold); naming.setColour(juce::TextEditor::outlineColourId, dimGold); naming.setColour(juce::TextEditor::focusedOutlineColourId, gold); naming.setSelectAllWhenFocused(true);
        naming.onReturnKey = [this] { finish(true); }; naming.onEscapeKey = [this] { finish(false); }; naming.onFocusLost = [this] { finish(false); }; addChildComponent(naming); naming.setBounds(0, 0, 250, 30); naming.setTransform(juce::AffineTransform::translation(-125, -15).followedBy(faces[pod].stand(glassX, glassY + 8, .162f)));
        menus.setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff12291d)); menus.setColour(juce::PopupMenu::textColourId, cream); menus.setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xffd9641f)); menus.setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white); menus.setColour(juce::PopupMenu::headerTextColourId, gold);
        refresh(); startTimerHz(30);
    }
    ~Face() override { if (mouseNote >= 0) p.keys.noteOff(1, mouseNote, 0); }
    enum Art { aBase, aLit, aHot, aFader, aBar, aLava, aReel, artCount };
    void loadPictures() {   // unpacked once and shared by every open window
        static const char* const files[] { "base_jpg", "lit_jpg", "hot_jpg", "fader_jpg", "bar_jpg", "lava_jpg", "reel_jpg" };
        for (int i = 0; i < artCount; ++i) {
            const auto key = juce::int64(0x6c75696700) + i; art[i] = juce::ImageCache::getFromHashCode(key); if (art[i].isValid()) continue; int n = 0; const auto* d = LuigiData::getNamedResource(files[i], n); if (!d) { jassertfalse; continue; } auto im = juce::SoftwareImageType().convert(juce::ImageFileFormat::loadFrom(d, size_t(n)));
            if (i == aHot) { im = im.convertedToFormat(juce::Image::ARGB); print(im, { -hotArea.x0, -hotArea.y0 }, false); int k = 0; const auto* q = LuigiData::getNamedResource("hotmask_png", k); const auto mask = juce::SoftwareImageType().convert(juce::ImageFileFormat::loadFrom(q, size_t(k)).rescaled(im.getWidth(), im.getHeight())).convertedToFormat(juce::Image::RGB); juce::Image::BitmapData a(im, juce::Image::BitmapData::readWrite); const juce::Image::BitmapData b(mask, juce::Image::BitmapData::readOnly); for (int y = 0; y < im.getHeight(); ++y) for (int x = 0; x < im.getWidth(); ++x) a.setPixelColour(x, y, a.getPixelColour(x, y).withAlpha(b.getPixelColour(x, y).getRed())); }
            else if (i <= aLit) print(im, {}, i == aLit);
            art[i] = juce::NativeImageType().convert(im); juce::ImageCache::addImageToCache(art[i], key);
        }
    }
    static void print(juce::Image& im, Pt shift, bool down) {   // all lettering, set in the Mac's own Helvetica. In the second picture the section tabs are pressed in
        juce::Graphics g(im); g.addTransform(juce::AffineTransform::translation(shift).scaled(2));
        for (auto& t : titles) write(g, faces[t.face], t.text, t.x, t.y, .004f, 150, 11, cream, juce::Justification::centredLeft);
        for (auto& s : spots) { if (s.look == Look::bar) continue; const float y = s.look == Look::toggle ? s.y + 30 : s.look == Look::slider ? s.y + s.r + 17 : s.look == Look::big ? s.y + 62 : s.y + s.r + 20; write(g, faces[s.face], s.label, s.x, y, .004f, 62, s.look == Look::slider ? 10.5f : s.face == pod ? 9.6f : 9.8f, cream); }
        for (auto& t : tabs) write(g, faces[shelf], t.text, (t.x0 + t.x1) / 2, (t.y0 + t.y1) / 2, down ? .106f : .176f, t.x1 - t.x0 - 12, 14, ink, juce::Justification::centred, true, .05f);
        for (auto& b : pushes) write(g, keyDeck, b.label, (b.x0 + b.x1) / 2, 505.8f, .104f, b.x1 - b.x0 - 6, 13, ink); write(g, faces[pod], "LUIGI", nameX + 62, nameY, .004f, 150, 13, cream, juce::Justification::centred, true, .4f);
    }
    // ---- where things are
    static juce::Path shape(const Spot& s) { return faces[s.face].box(s.x - 15, s.y - 36, s.x + 15, s.y + 20, .05f, 0); }   // a flip switch and the little lamp over it
    static juce::Path shape(int b) { return keyDeck.box(pushes[b].x0, 495, pushes[b].x1, 515, .10f, 0); }
    static juce::Path tab(int i) { const auto& t = tabs[i]; return faces[shelf].box(t.x0 - 3, t.y0 - 28, t.x1 + 3, t.y1 + 4, .17f, 0); }
    static juce::Path white(int i) { const auto& b = whiteKeys[i]; return keyDeck.box(b.x0 + .9f, b.y0, b.x1 - .9f, b.y1, .14f, 0); } static juce::Path black(int i) { const auto& b = blackKeys[i]; return keyDeck.box(b.x0, b.y0, b.x1, b.y1, .33f, .145f); }
    static juce::Path screenShape() { juce::Path q; for (int i = 0; i < 64; ++i) { const float t = float(i) * .0981748f, c = std::cos(t), s = std::sin(t); const auto at = faces[pod].at(glassX + (glassW - 4) * std::copysign(std::pow(std::abs(c), .5f), c), glassY + (glassH - 2) * std::copysign(std::pow(std::abs(s), .5f), s), .155f); if (i) q.lineTo(at); else q.startNewSubPath(at); } q.closeSubPath(); return q; }
    static juce::Path tubeShape() { juce::Path q; for (int i = 0; i < int(std::size(tube)); ++i) { if (i) q.lineTo(tube[i].x, tube[i].y); else q.startNewSubPath(tube[i].x, tube[i].y); } q.closeSubPath(); return q; }
    static juce::Path lampShape(int i) { return faces[pod].box(meterX + float(i) * 17 - 1.5f, meterY - 1.5f, meterX + float(i) * 17 + 13.5f, meterY + 9.5f, .03f, 0); }
    int noteOfWhite(int i) const { static const int st[] { 0, 2, 4, 5, 7, 9, 11 }; return 36 + 12 * oct + i / 7 * 12 + st[i % 7]; }
    static int whiteBefore(int b) { static const int w[] { 0, 1, 3, 4, 5 }; return b / 5 * 7 + w[b % 5]; }
    int noteOfBlack(int b) const { return noteOfWhite(whiteBefore(b)) + 1; }
    int keyAt(Pt q) const { for (int b = 0; b < int(std::size(blackKeys)); ++b) if (black(b).contains(q)) return noteOfBlack(b); for (int i = 0; i < int(std::size(whiteKeys)); ++i) if (white(i).contains(q)) return noteOfWhite(i); return -1; }
    static int buttonAt(Pt q) { for (int b = 0; b < buttonCount; ++b) if (shape(b).contains(q)) return b; return -1; }
    static int switchAt(Pt q) { for (int i = 0; i < int(std::size(spots)); ++i) if (spots[i].look == Look::toggle && shape(spots[i]).contains(q)) return i; return -1; }
    static int tabAt(Pt q) { for (int i = 0; i < int(std::size(tabs)); ++i) if (tab(i).contains(q)) return i; return -1; }
    int section() const { const String g = sounds()[size_t(p.sound.load())].group; for (int i = 0; i < int(std::size(tabs)); ++i) if (g.equalsIgnoreCase(tabs[i].text)) return i; return -1; }
    // ---- drawing
    static juce::Path outside(const juce::Path& hole) { juce::Path all; all.setUsingNonZeroWinding(false); all.addRectangle(0.0f, 0.0f, float(panelW), float(panelH)); all.addPath(hole); return all; }
    void lit(juce::Graphics& g, const juce::Path& where, const juce::Path* without = nullptr) const { juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(where); if (without) g.reduceClipRegion(outside(*without)); g.setOpacity(1); g.drawImage(art[aLit], getLocalBounds().toFloat()); }
    void paint(juce::Graphics& g) override {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(art[aBase], getLocalBounds().toFloat()); const auto clip = g.getClipBounds().toFloat();
        if (glowStep > 0 && rect(hotArea).intersects(clip)) { juce::Graphics::ScopedSaveState keep(g); g.setOpacity(float(glowStep) / glowSteps); g.drawImage(art[aHot], rect(hotArea)); }   // the tube's light on everything around it
        for (int i = 0; i < int(std::size(whiteKeys)); ++i) if (down(noteOfWhite(i))) {   // a white key that is down, with the black ones that stay up left alone
            const auto k = white(i); if (!k.getBounds().intersects(clip)) continue; juce::Path up; for (int b = 0; b < int(std::size(blackKeys)); ++b) if (!down(noteOfBlack(b)) && black(b).getBounds().intersects(k.getBounds())) up.addPath(black(b)); lit(g, k, &up);
            juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(k); g.reduceClipRegion(outside(up)); const auto& q = whiteKeys[i]; const auto a = keyDeck.at((q.x0 + q.x1) / 2, q.y0 + 60, .05f), b = keyDeck.at((q.x0 + q.x1) / 2, q.y1, .05f); g.setGradientFill({ amber.withAlpha(.0f), a.x, a.y, amber.withAlpha(.72f), b.x, b.y, false }); g.fillPath(keyDeck.box(q.x0 + 1.5f, q.y0, q.x1 - 1.5f, q.y1, .055f, .005f)); }
        for (int i = 0; i < int(std::size(blackKeys)); ++i) if (down(noteOfBlack(i))) { const auto k = black(i); if (!k.getBounds().intersects(clip)) continue; lit(g, k); juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(k); const auto& q = blackKeys[i]; const auto a = keyDeck.at((q.x0 + q.x1) / 2, q.y0 + 30, .23f), b = keyDeck.at((q.x0 + q.x1) / 2, q.y1, .2f); g.setGradientFill({ amber.withAlpha(.0f), a.x, a.y, amber.withAlpha(.8f), b.x, b.y, false }); g.fillPath(k); }
        for (int b = 0; b < buttonCount; ++b) { const auto k = shape(b); if (!k.getBounds().intersects(clip)) continue; if ((b == bHold && p.hold) || b == pressed) lit(g, k); else if (b == over) { g.setColour(juce::Colours::white.withAlpha(.35f)); g.fillPath(k); } if (b == bUndo && p.past.empty()) { g.setColour(juce::Colour(0xff12291d).withAlpha(.5f)); g.fillPath(k); } }
        for (int i = 0; i < int(std::size(spots)); ++i) if (spots[i].look == Look::toggle) { const auto k = shape(spots[i]); if (!k.getBounds().intersects(clip)) continue; if (p.value(idNamed(spots[i].id)) > .5f) lit(g, k); if (i == overSwitch) { g.setColour(cream.withAlpha(.14f)); g.fillPath(k); } }
        const int here = section(); for (int i = 0; i < int(std::size(tabs)); ++i) { const auto k = tab(i); if (!k.getBounds().intersects(clip)) continue; if (i == here) lit(g, k); else if (i == overTab) { const auto& t = tabs[i]; g.setColour(juce::Colours::white.withAlpha(.25f)); g.fillPath(faces[shelf].box(t.x0, t.y0, t.x1, t.y1, .17f, .02f)); } }
        for (int i = 0; i < meter; ++i) lit(g, lampShape(i));
        film(g, clip, aLava, lavaArea, turn, lavaSteps, lavaCols, tubeShape(), true); film(g, clip, aReel, reelArea, reels, reelSteps, reelCols, {}, false); paintScreen(g, clip);
    }
    void film(juce::Graphics& g, juce::Rectangle<float> clip, Art a, const Box& where, float at, int steps, int cols, const juce::Path& inside, bool blend) const {   // a loop of pictures, one melting into the next
        const auto box = rect(where); if (!box.intersects(clip) || !art[a].isValid()) return; at -= std::floor(at / float(steps)) * float(steps); const int f = int(at) % steps; const float mix = at - std::floor(at); juce::Graphics::ScopedSaveState keep(g); if (!inside.isEmpty()) g.reduceClipRegion(inside); else g.reduceClipRegion(box.getSmallestIntegerContainer());
        for (int k = 0; k < (blend && mix > .02f ? 2 : 1); ++k) { const int n = (f + k) % steps; g.setOpacity(k ? mix : 1.0f); g.drawImageTransformed(art[a], juce::AffineTransform::scale(.5f).translated(box.getX() - box.getWidth() * float(n % cols), box.getY() - box.getHeight() * float(n / cols))); }
        if (blend) { const float e = float(glowStep) / glowSteps; if (e > .1f) { g.setColour(juce::Colour(0xffffa050).withAlpha(e * .22f)); g.fillRect(box); } }
    }
    void paintScreen(juce::Graphics& g, juce::Rectangle<float> clip) {
        const auto s = screenShape(); if (!s.getBounds().intersects(clip)) return; juce::Graphics::ScopedSaveState keep(g); g.reduceClipRegion(s); constexpr float z = .162f; const auto& n = sounds()[size_t(p.sound.load())]; const auto m = p.mine(); const bool fresh = m == p.unnamed;
        const auto line = [&](const String& t, float y, float px, juce::Colour c, bool bold = true) { juce::Graphics::ScopedSaveState k2(g); g.addTransform(faces[pod].stand(glassX, y, z)); g.setColour(c); const auto f = type(px, bold); juce::GlyphArrangement a; a.addFittedText(f, t, -120, -px, 240, px * 2, juce::Justification::centredLeft, 1, .55f); a.draw(g); };
        if (naming.isVisible()) { line(clash ? "THAT NAME IS TAKEN, TRY ANOTHER" : renaming.isNotEmpty() ? "NEW NAME, THEN PRESS RETURN" : "NAME IT, THEN PRESS RETURN", glassY - 22, 10.5f, dimGold); return; }
        juce::Path q; const int size = int(p.scope.size()), from = p.scopeAt; int zero = 0; for (int i = 1; i < size / 2; ++i) if (p.scope[size_t((from + i - 1) % size)] < 0 && p.scope[size_t((from + i) % size)] >= 0) { zero = i; break; }   // the wave runs along the bottom of the glass, under the name
        for (int i = 0; i < size / 2; ++i) { const auto at = faces[pod].at(glassX - 122 + 244 * float(i) / float(size / 2 - 1), glassY + 27 - 10 * juce::jlimit(-1.0f, 1.0f, p.scope[size_t((from + zero + i) % size)].load() * 1.8f), z); if (i) q.lineTo(at); else q.startNewSubPath(at); } g.setColour(amber.withAlpha(.25f)); g.strokePath(q, juce::PathStrokeType(4)); g.setColour(gold); g.strokePath(q, juce::PathStrokeType(1.5f));
        line((fresh ? "RANDOM, FROM " + String(n.name) : m.isNotEmpty() ? String("MY SOUNDS") : String(n.group) + "   " + String(p.sound.load() + 1) + " / " + String(numSounds)).toUpperCase(), glassY - 26, 10.5f, dimGold);
        line(title(), glassY - 9, 20, gold); line(note.isNotEmpty() ? note : m.isNotEmpty() ? (fresh ? String("Press SAVE to keep it") : "Based on " + String(n.name)) : String(n.heard), glassY + 9, 11.5f, note.isNotEmpty() ? juce::Colour(0xffffefd2) : dimGold, note.isNotEmpty());
    }
    bool down(int n) const { return n >= 0 && n < 128 && p.keys.isNoteOnForChannels(0xffff, n); }
    String title() const { return p.title(); }
    // ---- telling him what a control does right now, and why it might be silent
    String needs(int i) const {
        const auto v = [this](int k) { return p.value(k); }; const bool noKeys = v(klevel) < .01f, noOrgan = v(swell) < .01f, noWaves = v(level) < .01f, dry = v(wet) < .003f;
        if ((i == model || (i >= bark && i <= hum)) && noKeys) return "turn up KEYS"; if ((i == click || i == perc || (i >= d1 && i <= d9)) && noOrgan) return "turn up SWELL"; if (i == swell && !noOrgan) { float t = v(perc); for (int k = d1; k <= d9; ++k) t += v(k); if (t < .01f) return "pull out a drawbar"; }
        if ((i == w1 || i == w2 || i == mix || i == tune) && noWaves) return "turn up LEVEL"; if (i == fast && v(spin) < .5f) return "flip SPIN on"; if (i == width && v(players) < 1.5f && !noWaves) return "turn up PLAYERS"; if (i >= fa && i <= fr && std::abs(v(fenv)) < .01f) return "turn up filter ENV";
        if (i == srate && v(spitch) + v(sfilt) + v(span) < .01f) return "turn up a SWAY knob"; if (i == time_ && (v(echo) < .003f || dry)) return "turn up ECHO"; if ((i == echo || i == spring || i == room) && dry) return "DRY / WET is all dry"; if (i == chord && v(solo) > .5f && v(chord) > .5f) return "SOLO plays one note"; return {};
    }
    void tell(int i) { const auto why = needs(i); say(nameOf(i) + "  " + show(i, p.value(i)) + (why.isEmpty() ? String() : "  (" + why + ")")); }
    void refresh() {   // what double-click returns each control to
        const auto b = valuesOf(p.sound); for (auto& d : dials) d->setDoubleClickReturnValue(true, double(isHis(d->id) ? info[d->id].start : b[size_t(d->id)])); seen = p.version; repaint();
    }
    // ---- hands
    void mouseMove(const juce::MouseEvent& e) override { const auto q = e.position; const int o = buttonAt(q), k = o < 0 ? switchAt(q) : -1, t = o < 0 && k < 0 ? tabAt(q) : -1; if (o != over || k != overSwitch || t != overTab) { over = o; overSwitch = k; overTab = t; repaint(); } if (k >= 0) tell(idNamed(spots[k].id)); setMouseCursor(o >= 0 || k >= 0 || t >= 0 || screenShape().contains(q) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseExit(const juce::MouseEvent&) override { if (over >= 0 || overSwitch >= 0 || overTab >= 0) { over = overSwitch = overTab = -1; repaint(); } }
    void mouseDown(const juce::MouseEvent& e) override {
        const auto q = e.position; finish(false); focus(); if (screenShape().contains(q)) { soundMenu(); return; } if (const int b = buttonAt(q); b >= 0) { pressed = b; repaint(); press(b); return; }
        if (const int k = switchAt(q); k >= 0) { const int id = idNamed(spots[k].id); p.remember(); set(id, p.value(id) > .5f ? 0.0f : 1.0f); tell(id); repaint(); return; } if (const int n = keyAt(q); n >= 0) { playKey(n, q); return; } if (const int t = tabAt(q); t >= 0) openTab(t);
    }
    void openTab(int t) {   // back to the last sound he used there, or the section's first
        const auto keepIt = [this] { const int h = section(); if (h >= 0 && p.mine().isEmpty()) lastIn[h] = p.sound; }; keepIt(); int to = lastIn[t]; const bool same = t == section() && p.mine().isEmpty(); if (same || to < 0) for (int i = numSounds; --i >= 0;) if (String(sounds()[size_t(i)].group).equalsIgnoreCase(tabs[t].text)) to = i; if (same) { step(1); return; } Scene s = p.now(); LuiProcessor::start(s, to); choose(s);
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (mouseNote >= 0) if (const int n = keyAt(e.position); n >= 0 && n != mouseNote) playKey(n, e.position); }
    void mouseUp(const juce::MouseEvent&) override { if (mouseNote >= 0) p.keys.noteOff(1, mouseNote, 0); mouseNote = -1; if (pressed >= 0) { pressed = -1; repaint(); } }
    void playKey(int n, Pt q) { if (mouseNote >= 0) p.keys.noteOff(1, mouseNote, 0); mouseNote = n; const float y = keyDeck.flat(q, .14f).y; p.keys.noteOn(1, n, juce::jlimit(.35f, 1.0f, .45f + .55f * (y - whiteKeys[0].y0) / (whiteKeys[0].y1 - whiteKeys[0].y0))); }   // nearer the front edge is harder
    bool keyPressed(const juce::KeyPress& k) override { if (k == juce::KeyPress::leftKey || k == juce::KeyPress::upKey) { step(-1); return true; } if (k == juce::KeyPress::rightKey || k == juce::KeyPress::downKey) { step(1); return true; } return false; }
    void press(int b) {
        if (b == bPrev) step(-1); if (b == bNext) step(1); if (b == bSave) saveMenu(); if (b == bShuffle) { p.remember(); p.shuffle(); note.clear(); } if (b == bUndo) say(p.undo() ? "Took that back" : "Nothing to undo"); if (b == bOctdown || b == bOctup) { if (mouseNote >= 0) p.keys.noteOff(1, mouseNote, 0); mouseNote = -1; oct = juce::jlimit(-2, 4, oct + (b == bOctup ? 1 : -1)); say("Keyboard starts at " + juce::MidiMessage::getMidiNoteName(noteOfWhite(0), true, true, 3)); }
        if (b == bHold) { p.hold = !p.hold; say(p.hold ? "Notes hold until you turn this off" : "Hold is off"); } if (b == bPanic) { p.hold = false; for (int c = 1; c <= 16; ++c) p.keys.allNotesOff(c); p.panic = true; say("Everything stopped"); } repaint();
    }
    void set(int id, float v) { auto* q = p.param(id); q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1(v)); q->endChangeGesture(); }
    // ---- sounds
    std::vector<Scene> all() const { std::vector<Scene> v; Scene s = p.now(); for (int i = 0; i < numSounds; ++i) { LuiProcessor::start(s, i); v.push_back(s); } for (auto& m : LuiProcessor::saved()) v.push_back(m.scene); return v; }
    void step(int by) { const auto a = all(); int at = p.sound; const auto m = p.mine(); for (int i = 0; i < int(a.size()); ++i) if (m.isNotEmpty() && a[size_t(i)].mine == m) at = i; const int n = int(a.size()); choose(a[size_t((at + by + n) % n)]); }
    void choose(const Scene& s) { finish(false); p.remember(); p.load(s); p.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true)); note.clear(); repaint(); focus(); }
    juce::PopupMenu::Options under(juce::Rectangle<float> r) { return juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(r.toNearestInt())); }
    void soundMenu() {
        juce::PopupMenu m; m.setLookAndFeel(&menus); const auto his = LuiProcessor::saved(); juce::PopupMenu own; for (size_t i = 0; i < his.size(); ++i) own.addItem(1000 + int(i), his[i].name, true, his[i].name == p.mine()); if (!his.empty()) { m.addSubMenu("My sounds", own); m.addSeparator(); }
        String g; juce::PopupMenu sub; int in = 0; for (int i = 0; i <= numSounds; ++i) { const String next = i < numSounds ? sounds()[size_t(i)].group : ""; if (next != g) { if (g.isNotEmpty()) m.addSubMenu(g + "  (" + String(in) + ")", sub); sub = juce::PopupMenu(); g = next; in = 0; } if (i < numSounds) { if (in > 0 && in % 17 == 0) sub.addColumnBreak(); ++in; sub.addItem(1 + i, sounds()[size_t(i)].name, true, i == p.sound && p.mine().isEmpty()); } }
        m.showMenuAsync(under(screenShape().getBounds()), [safe = juce::Component::SafePointer<Face>(this), his](int r) { if (!safe || r == 0) return; Scene s = safe->p.now(); if (r >= 1000) s = his[size_t(r - 1000)].scene; else LuiProcessor::start(s, r - 1); safe->choose(s); });
    }
    void saveMenu() {
        const auto m = p.mine(); if (m.isEmpty() || m == p.unnamed || LuiProcessor::taken(m) == juce::File()) { ask(false); return; } juce::PopupMenu q; q.setLookAndFeel(&menus); q.addItem(1, "Save over \"" + m + "\""); q.addItem(2, "Save as a new sound..."); q.addItem(3, "Rename \"" + m + "\"..."); q.addSeparator(); q.addItem(4, "Move \"" + m + "\" to the Trash");
        q.showMenuAsync(under(shape(int(bSave)).getBounds()), [safe = juce::Component::SafePointer<Face>(this), m](int r) { if (!safe) return; auto& pr = safe->p; if (r == 1) safe->say(pr.save(m, true).isNotEmpty() ? "Saved" : "Couldn't save that"); if (r == 2) safe->ask(false); if (r == 3) safe->ask(true); if (r == 4) { const bool gone = LuiProcessor::taken(m).moveToTrash(); if (gone) pr.setMine({}); safe->say(gone ? "Moved to the Trash" : "Couldn't move it"); } safe->repaint(); });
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
        unsigned bits = 17; for (auto& s : spots) if (s.look == Look::toggle) bits = bits * 31 + unsigned(p.value(idNamed(s.id)) > .5f); if (bits != switches) { switches = bits; repaint(); } if (p.past.empty() != noPast) { noPast = p.past.empty(); repaint(shape(int(bUndo)).getBounds().expanded(2).getSmallestIntegerContainer()); }
        const float l = p.loud, want = juce::jlimit(0.0f, 1.0f, std::pow(juce::jmin(1.0f, l * 1.4f), .6f)); level += (want - level) * (want > level ? .5f : .09f); const int g = juce::roundToInt(level * glowSteps * .8f); if (g != glowStep) { glowStep = g; repaint(rect(hotArea).getSmallestIntegerContainer()); }
        const int lamps = l < .0004f ? 0 : juce::jlimit(0, 7, juce::roundToInt((juce::Decibels::gainToDecibels(l) + 42) / 6)); if (lamps != meter) { meter = lamps; repaint(lampShape(0).getBounds().getUnion(lampShape(6).getBounds()).expanded(2).getSmallestIntegerContainer()); }
        turn += .07f + level * .55f; if (turn >= float(lavaSteps)) turn -= float(lavaSteps); if (level > .02f || (++slow % 3) == 0) repaint(rect(lavaArea).getSmallestIntegerContainer());   // the wax never quite stops
        spinning += ((l > .0005f ? 1.0f : 0.0f) - spinning) * .08f; if (spinning > .02f) { reels += .62f * spinning; if (reels >= float(reelSteps)) reels -= float(reelSteps); repaint(rect(reelArea).getSmallestIntegerContainer()); }   // the tape rolls while there is sound
        const bool on = l > .0005f; if (on || wasOn) repaint(screenShape().getBounds().getSmallestIntegerContainer()); wasOn = on; if (quietFor > 0 && --quietFor == 0) { note.clear(); repaint(screenShape().getBounds().getSmallestIntegerContainer()); }
    }
    static constexpr int glowSteps = 20; LuiProcessor& p; juce::Image art[artCount]; std::vector<std::unique_ptr<Dial>> dials; std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> links; juce::TextEditor naming; juce::LookAndFeel_V4 menus; String note, renaming;
    bool clash = false, wasOn = false, noPast = true; int lastIn[5] { -1, -1, -1, -1, -1 }, seen = -1, oct = 0, over = -1, overSwitch = -1, overTab = -1, pressed = -1, mouseNote = -1, quietFor = 0, glowStep = 0, meter = 0, slow = 0; unsigned keysDown = 0, switches = 0; float level = 0, turn = 0, reels = 0, spinning = 0;
};

std::unique_ptr<juce::Component> LuiProcessor::face() { return std::make_unique<Face>(*this); }
}
std::unique_ptr<tcv::Machine> tcv::makeLuigi(juce::AudioProcessor& h) { return std::make_unique<luigi_::LuiProcessor>(h); }
