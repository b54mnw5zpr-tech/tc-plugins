#include <juce_audio_utils/juce_audio_utils.h>
#include "BinaryData.h"
#include "Engine.h"
#include "Layout.h"
#include "Presets.h"
#include "Shuffle.h"
using namespace umbra;

static juce::String idOf(int i) { return i < patch0 ? juce::String(info[i].id) : "cable" + juce::String(sourceOf(i)) + juce::String(destOf(i)); }
static juce::String nameOf(int i) { return i < patch0 ? juce::String(info[i].name) : juce::String(sources[sourceOf(i)]) + " > " + dests[destOf(i)]; }
static juce::String show(int i, float v) {
    auto pc = [](float x) { return juce::String(juce::roundToInt(x * 100)) + "%"; };
    switch (i < patch0 ? info[i].unit : bipolar) {
        case semis: return (v > 0 ? "+" : "") + juce::String(juce::roundToInt(v)) + " st";
        case cents: return juce::String(v, 1) + " ct";
        case hertz: return v < 1000 ? juce::String(juce::roundToInt(v)) + " Hz" : juce::String(v / 1000, 1) + " kHz";
        case lfoHz: return juce::String(v, 2) + " Hz";
        case seconds: return v < 1 ? juce::String(juce::roundToInt(v * 1000)) + " ms" : juce::String(v, 2) + " s";
        case decibels: return juce::String(v, 1) + " dB";
        case bipolar: return (v > 0 ? "+" : "") + pc(v);
        case onoff: return v > .5f ? "On" : "Off";
        case beats: return beatNames[juce::jlimit(0, 5, juce::roundToInt(v))];
        case octaves: return juce::String(juce::roundToInt(v)) + " oct";
        case percent: break;
    }
    return pc(v);
}
static float parse(int i, const juce::String& t) {
    const float v = t.getFloatValue();
    switch (i < patch0 ? info[i].unit : bipolar) {
        case percent: case bipolar: return v / 100;
        case hertz: return t.containsIgnoreCase("k") ? v * 1000 : v;
        case seconds: return t.containsIgnoreCase("ms") ? v / 1000 : v;
        case onoff: return t.equalsIgnoreCase("on") ? 1.0f : t.equalsIgnoreCase("off") ? 0.0f : v;
        case beats: for (int k = 0; k < 6; ++k) if (t.trim() == beatNames[k]) return float(k); return v;
        case octaves: case semis: case cents: case lfoHz: case decibels: break;
    }
    return v;
}

class UmbraProcessor final : public juce::AudioProcessor {
public:
    UmbraProcessor() : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), state(*this, nullptr, "Umbra", layout()) {
        for (int i = 0; i < count; ++i) raw[size_t(i)] = state.getRawParameterValue(idOf(i));
    }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
        juce::AudioProcessorValueTreeState::ParameterLayout l; const auto first = valuesOf(0);
        for (int i = 0; i < count; ++i) {
            juce::NormalisableRange<float> range(i < patch0 ? info[i].lo : -1.0f, i < patch0 ? info[i].hi : 1.0f);
            if (i == tuneB || (i < patch0 && info[i].unit >= onoff)) range.interval = 1; else if (i < patch0) range.setSkewForCentre(info[i].mid);
            l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(idOf(i), i < patch0 + 20 ? 1 : 2), nameOf(i), range, first[size_t(i)],
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return show(i, v); }).withValueFromStringFunction([i](const juce::String& t) { return parse(i, t); })));
        }
        return l;
    }
    void prepareToPlay(double rate, int) override { push(); engine.prepare(rate); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override { return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals quiet; push();
        if (auto* h = getPlayHead()) if (const auto pos = h->getPosition()) engine.clockFrom(pos->getBpm().orFallback(120.0), pos->getPpqPosition().orFallback(0.0), pos->getIsPlaying() && pos->getPpqPosition().hasValue()); audio.clear(); if (audio.getNumChannels() < 2) return;
        int at = 0; auto *l = audio.getWritePointer(0), *r = audio.getWritePointer(1);
        for (const auto m : midi) {
            const int to = juce::jlimit(at, audio.getNumSamples(), m.samplePosition); engine.render(l + at, r + at, to - at); at = to;
            const auto e = m.getMessage();
            if (e.isNoteOn()) engine.noteOn(e.getNoteNumber(), e.getFloatVelocity());
            else if (e.isNoteOff()) engine.noteOff(e.getNoteNumber());
            else if (e.isAllNotesOff() || e.isAllSoundOff()) engine.allOff();
            else if (e.isSustainPedalOn()) engine.pedal(true);
            else if (e.isSustainPedalOff()) engine.pedal(false);
            else if (e.isPitchWheel()) engine.pitchBend(float(e.getPitchWheelValue() - 8192) / 4096.0f);
            else if (e.isController() && e.getControllerNumber() == 1) engine.modWheel(float(e.getControllerValue()) / 127.0f);
            else if (e.isChannelPressure()) engine.aftertouch(float(e.getChannelPressureValue()) / 127.0f);
        }
        engine.render(l + at, r + at, audio.getNumSamples() - at); if (engine.holding()) heldAt = juce::jmax(juce::uint32(1), juce::Time::getMillisecondCounter());
    }
    bool holding() const { const auto t = heldAt.load(); return t != 0 && juce::Time::getMillisecondCounter() - t < 250; }   // are any keys down right now?
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Umbra"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10; }
    int getNumPrograms() override { return numPresets; }
    int getCurrentProgram() override { return program; }
    const juce::String getProgramName(int i) override { return juce::isPositiveAndBelow(i, numPresets) ? presets[i].name : ""; }
    void changeProgramName(int, const juce::String&) override {}
    void setCurrentProgram(int i) override {
        if (!juce::isPositiveAndBelow(i, numPresets)) return;
        program = i; setMine({}); load(valuesOf(i));
    }
    // His own sounds: one small file each, in the standard Mac preset folder, so plugin updates never touch them
    struct Saved { juce::String name; Values values; juce::File file; };
    static juce::File folder() {
        const auto home = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
       #if JUCE_MAC
        return home.getChildFile("Audio/Presets/TC/Umbra");
       #else
        return home.getChildFile("TC/Umbra");
       #endif
    }
    static std::vector<Saved> saved() {
        std::vector<Saved> all;
        for (const auto& f : folder().findChildFiles(juce::File::findFiles, false, "*.umbra")) if (const auto x = juce::parseXML(f); x && x->hasTagName("UmbraSound")) {
            Saved s { x->getStringAttribute("name", f.getFileNameWithoutExtension()), initial(), f };
            for (int i = 0; i < count; ++i) { const float lo = i < patch0 ? info[i].lo : -1.0f, hi = i < patch0 ? info[i].hi : 1.0f, v = float(x->getDoubleAttribute(idOf(i), double(s.values[size_t(i)]))); if (std::isfinite(v)) s.values[size_t(i)] = juce::jlimit(lo, hi, v); }
            all.push_back(s);
        }
        std::sort(all.begin(), all.end(), [](const Saved& a, const Saved& b) { return a.name.compareNatural(b.name) < 0; });
        return all;
    }
    static juce::String tidy(const juce::String& n) { return n.trim().substring(0, 28).trim(); }
    static juce::File taken(const juce::String& n) { for (auto& s : saved()) if (s.name.equalsIgnoreCase(n)) return s.file; return {}; }
    // A name that is already taken gets a number, unless he chose to replace that sound
    juce::String save(const juce::String& wanted, bool replace) {
        juce::String name = tidy(wanted); if (name.isEmpty()) return {};
        auto file = replace ? taken(name) : juce::File();
        if (file == juce::File()) {
            const auto first = name; for (int n = 2; taken(name) != juce::File(); ++n) name = first + " " + juce::String(n);
            const auto legal = juce::File::createLegalFileName(name).trimCharactersAtStart("."); file = folder().getNonexistentChildFile(legal.isEmpty() ? juce::String("Sound") : legal, ".umbra", false);
        }
        juce::XmlElement x("UmbraSound"); x.setAttribute("name", name); for (int i = 0; i < count; ++i) x.setAttribute(idOf(i), double(value(i)));
        if (!folder().createDirectory() || !x.writeTo(file)) return {};
        setMine(name); return name;
    }
    // Changes only the name inside the file; the sound stays exactly as it was saved
    bool rename(const juce::String& old, const juce::String& wanted) {
        const auto name = tidy(wanted); const auto file = taken(old), other = taken(name); if (name.isEmpty() || file == juce::File() || (other != juce::File() && other != file)) return false;
        const auto x = juce::parseXML(file); if (!x) return false; x->setAttribute("name", name); if (!x->writeTo(file)) return false;
        for (auto& m : past) if (m.mine == old) m.mine = name;
        if (mine() == old) setMine(name); return true;
    }
    void open(const Saved& s) { setMine(s.name); load(s.values); }
    // A shuffled sound has no name until he saves it. Real names never start with a space, so this can't clash with one.
    static constexpr const char* unnamed = " Untitled";
    void shuffle() { Values now; for (int i = 0; i < count; ++i) now[size_t(i)] = value(i); dice.s ^= juce::uint32(juce::Random::getSystemRandom().nextInt()); if (dice.s == 0) dice.s = 1; const auto v = shuffled(dice, now); setMine(unnamed); load(v); }
    // Undo: what every control was before each change he makes
    struct Moment { Values values; int program; juce::String mine; };
    std::vector<Moment> past;
    void remember() { Moment m { {}, program, mine() }; for (int i = 0; i < count; ++i) m.values[size_t(i)] = value(i); if (!past.empty() && past.back().values == m.values && past.back().program == m.program && past.back().mine == m.mine) return; if (past.size() >= 100) past.erase(past.begin()); past.push_back(m); }
    bool undo() {
        while (!past.empty()) {
            const auto m = past.back(); past.pop_back(); bool same = m.program == program && m.mine == mine(); for (int i = 0; i < count && same; ++i) same = juce::exactlyEqual(m.values[size_t(i)], value(i));
            if (same) continue;   // nothing came of that one, so go back one more
            program = m.program; setMine(m.mine); load(m.values); return true;
        }
        return false;
    }
    juce::String mine() const { const juce::ScopedLock l(nameLock); return mineName; }
    void setMine(const juce::String& n) { const juce::ScopedLock l(nameLock); mineName = n; }
    void getStateInformation(juce::MemoryBlock& d) override { if (auto x = state.copyState().createXml()) { x->setAttribute("preset", getProgramName(program)); x->setAttribute("mine", mine()); copyXmlToBinary(*x, d); } }
    void setStateInformation(const void* d, int n) override {
        auto x = getXmlFromBinary(d, n); if (!x || !x->hasTagName(state.state.getType())) return;
        bool known = false; for (int i = 0; i < numPresets; ++i) if (x->getStringAttribute("preset") == presets[i].name) { program = i; known = true; }   // by name, so presets can be reordered later
        const auto his = x->getStringAttribute("mine"), was = x->getStringAttribute("preset"); setMine(his.isEmpty() && !known ? was : his);   // a song using a sound that has since been replaced keeps its sound and its name
        state.replaceState(juce::ValueTree::fromXml(*x));
    }
    float value(int i) const { return *raw[size_t(i)]; }
    juce::AudioProcessorValueTreeState state;
private:
    void load(const Values& v) { for (int k = 0; k < count; ++k) { auto* p = state.getParameter(idOf(k)); p->setValueNotifyingHost(p->convertTo0to1(v[size_t(k)])); } }
    juce::CriticalSection nameLock; juce::String mineName; Random dice;
    void push() { Values v; for (size_t i = 0; i < count; ++i) v[i] = *raw[i]; engine.set(v); }
    Engine engine; std::array<std::atomic<float>*, count> raw {}; std::atomic<int> program { 0 }; std::atomic<juce::uint32> heldAt { 0 };
};

const juce::Colour ink { 0xff15162e };
// cold to hot, like a heat camera: the higher a control is turned, the hotter its colour
juce::Colour heat(float v) {
    static const juce::Colour c[5] { juce::Colour(0xff7a8eec), juce::Colour(0xff5cbe96), juce::Colour(0xffa0eb14), juce::Colour(0xfffae100), juce::Colour(0xffff3200) }; constexpr float at[5] { 0, .35f, .55f, .75f, 1 };
    int i = 1; while (i < 4 && at[i] < v) ++i;
    return c[i - 1].interpolatedWith(c[i], juce::jlimit(0.0f, 1.0f, (v - at[i - 1]) / (at[i] - at[i - 1])));
}
juce::Font type(float px, bool bold = true, float tight = 0) {
    static const auto heavy = juce::Typeface::createSystemTypefaceFor(BinaryData::SemiBold_otf, BinaryData::SemiBold_otfSize), light = juce::Typeface::createSystemTypefaceFor(BinaryData::Medium_otf, BinaryData::Medium_otfSize);
    return juce::Font(juce::FontOptions(bold ? heavy : light)).withPointHeight(px).withExtraKerningFactor(tight);
}
void chrome(juce::Graphics& g, juce::Point<float> c, float r) { const auto orb = juce::ImageCache::getFromMemory(BinaryData::orb_png, BinaryData::orb_pngSize); g.drawImage(orb, juce::Rectangle<float>(56 * r / 12, 56 * r / 12).withCentre(c)); }
void needle(juce::Graphics& g, juce::Point<float> c, float r, float a) { juce::Path n; n.startNewSubPath(c.getPointOnCircumference(r * 0.3f, a)); n.lineTo(c.getPointOnCircumference(r * 0.86f, a)); g.setColour(ink); g.strokePath(n, { 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }); }

struct Knob final : juce::Slider {
    std::function<void()> touched;
    int id = 0;
    void mouseEnter(const juce::MouseEvent& e) override { Slider::mouseEnter(e); if (touched) touched(); }
    void valueChanged() override { if (touched && isMouseOverOrDragging()) touched(); }
    void paint(juce::Graphics& g) override {
        const auto c = getLocalBounds().toFloat().getCentre(); const float r = id == cutoff ? 46.0f : id == volume ? 15.0f : 19.5f, ring = r + 5, a0 = -2.35f, a1 = 2.35f;
        const float v = float(valueToProportionOfLength(getValue())), a = a0 + v * (a1 - a0), from = getMinimum() < 0 && id != volume ? 0.0f : a0;
        juce::Path track, fill; track.addCentredArc(c.x, c.y, ring, ring, 0, a0, a1, true); fill.addCentredArc(c.x, c.y, ring, ring, 0, juce::jmin(from, a), juce::jmax(from, a) + 0.02f, true);
        g.setColour(ink.withAlpha(id == cutoff ? 0.25f : 0.16f)); g.strokePath(track, { 2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
        g.setColour(id == cutoff ? ink : heat(v)); g.strokePath(fill, { isMouseOverOrDragging() ? 4.0f : 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }); needle(g, c, r, a);
    }
};

struct Switch final : juce::ToggleButton {
    std::function<void()> touched, remember;
    void mouseDown(const juce::MouseEvent& e) override { if (remember) remember(); ToggleButton::mouseDown(e); }
    void mouseEnter(const juce::MouseEvent& e) override { ToggleButton::mouseEnter(e); if (touched) touched(); }
    void clicked() override { if (touched) touched(); }
    void paintButton(juce::Graphics& g, bool over, bool) override {
        const auto b = getLocalBounds().toFloat().withSizeKeepingCentre(48, 26); const bool lit = getToggleState();
        g.setColour(juce::Colour(lit ? 0xffa6f000 : 0xffdfe3f6)); g.fillRoundedRectangle(b, 13); g.setColour(juce::Colours::white); g.drawRoundedRectangle(b, 13, 1.4f);
        chrome(g, b.getCentre().translated(lit ? 11.0f : -11.0f, 0), over ? 10.2f : 9.5f);
    }
};

class PatchBay final : public juce::Component, private juce::Timer {
public:
    enum { hintSource = -1, hintPlugged = -2, hintGone = -3 };
    PatchBay(UmbraProcessor& pr, std::function<void(int)> t, std::function<void()> r) : p(pr), touched(std::move(t)), remember(std::move(r)) {}
    bool hitTest(int x, int y) override { const juce::Point<float> q { float(x), float(y) }; return q.y > jackY - 24 && (sourceAt(q) >= 0 || ballAt(q) >= 0 || endAt(q) >= 0 || vineAt(q) >= 0); }
    void paint(juce::Graphics& g) override {
        const bool lifted = loose >= 0 && moved;
        for (int i = patch0; i < count; ++i) if (plugged(i) && !(lifted && i == loose)) draw(g, vine(i), sourceOf(i));
        if (pulling >= 0) draw(g, vine(count), pulling);
        if (lifted) draw(g, vine(loose), sourceOf(loose));
        for (int i = patch0; i < count; ++i) if (plugged(i) && !(lifted && i == loose)) ball(g, i);
    }
    void mouseMove(const juce::MouseEvent& e) override {
        const int b = ballAt(e.position); const bool source = sourceAt(e.position) >= 0; touched(b >= 0 ? b : source ? hintSource : hintPlugged);
        if (const int v = vineAt(e.position); v >= 0) {   // brushing past a vine gives it a little push
            const auto now = juce::Time::getMillisecondCounter(); if (now - brushedAt < 120) { auto push = (e.position - brushed) * 3.0f; const float most = 70, d = push.getDistanceFromOrigin(); if (d > most) push *= most / d; auto& w = swing[size_t(v - patch0)]; if (w.speed.getDistanceFromOrigin() < 90) w.speed += push; }
            brushed = e.position; brushedAt = now;
        }
        setMouseCursor(b >= 0 ? juce::MouseCursor::UpDownResizeCursor : source ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::DraggingHandCursor);
    }
    void mouseDown(const juce::MouseEvent& e) override {
        mouse = e.position; moved = false; held = pulling = loose = -1;
        if ((held = ballAt(mouse)) >= 0) { remember(); start = p.value(held); param(held)->beginChangeGesture(); }
        else if ((pulling = sourceAt(mouse)) >= 0) {}
        else if ((loose = endAt(mouse)) >= 0) looseDest = true;                                                    // grab the plug itself
        else if ((loose = vineAt(mouse)) >= 0) looseDest = mouse.getDistanceFrom(to(destOf(loose))) <= mouse.getDistanceFrom(from(sourceOf(loose)));   // or the vine: the nearer end comes off
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        mouse = e.position; moved = moved || e.getDistanceFromDragStart() > 5;
        if (held >= 0) { set(held, juce::jlimit(-1.0f, 1.0f, start - float(e.getDistanceFromDragStartY()) / 130.0f)); touched(held); }
        repaint();
    }
    void mouseUp(const juce::MouseEvent& e) override {
        const auto q = e.position; const int d = destAt(q), s = sourceAt(q);
        if (held >= 0) param(held)->endChangeGesture();
        else if (pulling >= 0 && d >= 0) { const int i = cable(pulling, d); if (!plugged(i)) { remember(); swing[size_t(i - patch0)] = swing.back(); change(i, 0.35f); } touched(i); }
        else if (loose >= 0 && moved) {
            const int next = looseDest ? (d < 0 ? -1 : cable(sourceOf(loose), d)) : s < 0 ? -1 : cable(s, destOf(loose));   // another jack moves it, anywhere else unplugs it
            if (next != loose) { remember(); const float v = p.value(loose); change(loose, 0); if (next >= 0) { swing[size_t(next - patch0)] = swing[size_t(loose - patch0)]; change(next, v); touched(next); } }
        }
        held = pulling = loose = -1; repaint();
    }
    // Double-click the knob on a vine, the jack at either end, or the vine itself to unplug it. On a shared jack the top one goes first.
    void mouseDoubleClick(const juce::MouseEvent& e) override {
        const auto q = e.position; int i = ballAt(q); if (i < 0) i = endAt(q);
        if (const int s = sourceAt(q); i < 0 && s >= 0) for (int k = count - 1; k >= patch0 && i < 0; --k) if (sourceOf(k) == s && plugged(k)) i = k;
        if (i < 0) i = vineAt(q);
        if (i < 0) return;
        if (held >= 0) { param(held)->endChangeGesture(); held = -1; }
        pulling = loose = -1; remember(); change(i, 0); touched(hintGone); repaint();
    }
    // The vines have weight: they drop into place, lag behind when moved, and bounce a little before they settle. Nothing runs while they are still.
    void tick() { if (!isTimerRunning()) step(); }
private:
    struct Swing { juce::Point<float> at, speed, rest; float value = 0; bool on = false; };   // how far the middle of a vine is from where it hangs at rest
    void timerCallback() override { step(); }
    void step() { const double now = juce::Time::getMillisecondCounterHiRes(); const bool was = isTimerRunning(), busy = sway(float(juce::jlimit(0.0, 0.05, (now - lastStep) / 1000))); lastStep = now; if (busy && !was) startTimerHz(60); if (!busy && was) stopTimer(); if (busy || was) repaint(0, jackY - 30, getWidth(), getHeight() - jackY + 30); }
    bool sway(float dt) {
        bool busy = false;
        for (int i = patch0; i <= count; ++i) {   // the last one is the new vine being pulled out of a jack
            auto& w = swing[size_t(i - patch0)]; if (i == count ? pulling < 0 : !plugged(i)) { w = {}; continue; }
            const auto e = ends(i); const auto rest = (e.first + e.second) / 2.0f; const float v = i == count ? 0.0f : p.value(i);
            if (!w.on) { w = {}; w.on = true; w.rest = rest; w.value = v; if (awake && i < count) w.at.y = -16; }
            w.at -= (rest - w.rest) * 0.5f; w.rest = rest; w.speed.y += juce::jlimit(-60.0f, 60.0f, (v - w.value) * 90); w.value = v;
            const float down = juce::jlimit(4.0f, 26.0f, (float(getHeight()) - 20 - jackY) / 0.75f - drop(e.first, e.second));   // never swings out of the window
            for (int k = 0; k < 8; ++k) { const float h = dt / 8; w.speed.x += (-90 * w.at.x - 3.4f * w.speed.x) * h; w.speed.y += (-170 * w.at.y - 4.2f * w.speed.y) * h; w.at += w.speed * h; }
            w.at.x = juce::jlimit(-40.0f, 40.0f, w.at.x); if (w.at.y > down) { w.at.y = down; w.speed.y = juce::jmin(0.0f, w.speed.y); } w.at.y = juce::jmax(-36.0f, w.at.y);
            if (w.at.getDistanceFromOrigin() < 0.15f && w.speed.getDistanceFromOrigin() < 1.5f) { w.at = {}; w.speed = {}; } else busy = true;
        }
        awake = true; return busy;
    }
    std::pair<juce::Point<float>, juce::Point<float>> ends(int i) const { if (i == count) return { from(pulling), mouse }; const auto a = from(sourceOf(i)), b = to(destOf(i)); if (i == loose && moved) return looseDest ? std::pair { a, mouse } : std::pair { mouse, b }; return { a, b }; }
    juce::Path vine(int i) const { const auto e = ends(i); return hang(e.first, e.second, swing[size_t(i - patch0)].at); }
    juce::Point<float> knobOn(int i) const { return along(vine(i), i); }
    static juce::Point<float> from(int s) { return { float(sourceX + sourceSlot[s] * sourceStep), float(jackY) }; }
    static juce::Point<float> to(int d) { return { float(destX + destSlot[d] * destStep), float(jackY) }; }
    static juce::Colour colour(int s) { return juce::Colour(std::array<juce::uint32, 8> { 0xff8fdc00, 0xffff4a1c, 0xffa04dff, 0xff00aed0, 0xff12b886, 0xfff0b400, 0xffff5fb0, 0xff3d5bf0 }[size_t(s)]); }
    bool plugged(int i) const { return std::abs(p.value(i)) > 0.004f || i == held; }
    juce::RangedAudioParameter* param(int i) const { return p.state.getParameter(idOf(i)); }
    void set(int i, float v) { param(i)->setValueNotifyingHost(param(i)->convertTo0to1(v)); }
    void change(int i, float v) { param(i)->beginChangeGesture(); set(i, v); param(i)->endChangeGesture(); }
    // cables hang lower the longer they are; each ball sits at its own place along the cable so they do not stack up
    static float drop(juce::Point<float> a, juce::Point<float> b) { return 34 + std::abs(b.x - a.x) * 0.11f; }
    static juce::Path hang(juce::Point<float> a, juce::Point<float> b, juce::Point<float> off = {}) { const float sag = drop(a, b) + off.y; juce::Path q; q.startNewSubPath(a); q.cubicTo(a.x + (b.x - a.x) * 0.2f + off.x, a.y + sag, b.x - (b.x - a.x) * 0.2f + off.x, b.y + sag, b.x, b.y); return q; }
    static juce::Point<float> spot(int i) { return along(hang(from(sourceOf(i)), to(destOf(i))), i); }
    static juce::Point<float> along(const juce::Path& q, int i) { const int s = sourceOf(i), d = destOf(i); return q.getPointAlongPath(q.getLength() * (0.28f + 0.055f * float(sourceSlot[s] * 3 % 8) + 0.012f * float(destSlot[d]))); }
    static void draw(juce::Graphics& g, const juce::Path& q, int s) {
        const float length = q.getLength(); g.setColour(colour(s)); g.strokePath(q, { 3, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
        int n = 0;   // the cable is a vine: a leaf every so often, on alternating sides
        for (float at = 16; at < length - 14; at += 17 + float(n * 7 % 5), ++n) {
            const auto p0 = q.getPointAlongPath(at), p1 = q.getPointAlongPath(at + 1); const float l = 9 + float(n * 7 % 6), turn = std::atan2(p1.y - p0.y, p1.x - p0.x) + (n % 2 ? -0.85f : 0.85f);
            juce::Path leaf; leaf.startNewSubPath(0, 0); leaf.quadraticTo(l * 0.5f, -l * 0.38f, l, 0); leaf.quadraticTo(l * 0.5f, l * 0.34f, 0, 0); g.fillPath(leaf, juce::AffineTransform::rotation(turn).translated(p0.x, p0.y));
        }
        for (auto e : { q.getPointAlongPath(0), q.getCurrentPosition() }) g.fillEllipse(juce::Rectangle<float>(10, 10).withCentre(e));
    }
    void ball(juce::Graphics& g, int i) const {
        const auto c = knobOn(i); const float v = p.value(i); chrome(g, c, 12); juce::Path arc; arc.addCentredArc(c.x, c.y, 15, 15, 0, juce::jmin(0.0f, v * 2.35f), juce::jmax(0.0f, v * 2.35f), true);
        g.setColour(colour(sourceOf(i)).darker(0.15f)); g.strokePath(arc, { 3, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }); needle(g, c, 12, v * 2.35f);
    }
    int ballAt(juce::Point<float> q) const { for (int i = count - 1; i >= patch0; --i) if (plugged(i) && knobOn(i).getDistanceFrom(q) < 14) return i; return -1; }
    int endAt(juce::Point<float> q) const { const int d = destAt(q, 18); if (d >= 0) for (int i = count - 1; i >= patch0; --i) if (destOf(i) == d && plugged(i)) return i; return -1; }
    int vineAt(juce::Point<float> q) const { int best = -1; float near = 8; for (int i = patch0; i < count; ++i) if (plugged(i)) { juce::Point<float> on; vine(i).getNearestPoint(q, on); if (on.getDistanceFrom(q) < near) { near = on.getDistanceFrom(q); best = i; } } return best; }
    static int sourceAt(juce::Point<float> q) { for (int s = 0; s < 8; ++s) if (from(s).getDistanceFrom(q) < 22) return s; return -1; }
    static int destAt(juce::Point<float> q, float reach = 25) { for (int d = 0; d < 8; ++d) if (to(d).getDistanceFrom(q) < reach) return d; return -1; }
    UmbraProcessor& p; std::function<void(int)> touched; std::function<void()> remember; int held = -1, pulling = -1, loose = -1; bool looseDest = true, moved = false; float start = 0; juce::Point<float> mouse, brushed; juce::uint32 brushedAt = 0;
    std::array<Swing, count - patch0 + 1> swing {}; bool awake = false; double lastStep = 0;
    friend struct SaveTest;
};

struct Pill final : juce::Button {
    bool filled = false;
    explicit Pill(const juce::String& t) : Button(t) { setWantsKeyboardFocus(false); }
    void paintButton(juce::Graphics& g, bool over, bool down) override {
        const auto b = getLocalBounds().toFloat().reduced(1); g.setColour(juce::Colour(over || down ? 0xffb4f53c : filled ? 0xffe6e9f8 : 0xffffffff).withAlpha(over ? 1.0f : 0.8f)); g.fillRoundedRectangle(b, b.getHeight() / 2);
        g.setColour(ink.withAlpha(isEnabled() ? 1.0f : 0.35f)); g.setFont(type(12)); g.drawText(getButtonText(), b, juce::Justification::centred);
    }
};

// Asks before a saved sound is replaced
struct Question final : juce::Component {
    Pill replace { "Replace it" }, second { "Save as a second one" }, cancel { "Cancel" }; juce::String name;
    Question() { setBounds(270, 252, 380, 78); addAndMakeVisible(replace); addAndMakeVisible(second); addAndMakeVisible(cancel); replace.setBounds(20, 42, 92, 26); second.setBounds(120, 42, 160, 26); cancel.setBounds(288, 42, 72, 26); for (auto* b : { &replace, &second, &cancel }) b->filled = true; }
    void paint(juce::Graphics& g) override {
        const auto b = getLocalBounds().toFloat().reduced(1); g.setColour(juce::Colour(0xfffbfbff)); g.fillRoundedRectangle(b, 14); g.setColour(ink.withAlpha(0.25f)); g.drawRoundedRectangle(b, 14, 1);
        g.setColour(ink); g.setFont(type(14)); g.drawFittedText("You already have \"" + name + "\". Replace it?", 14, 10, 352, 24, juce::Justification::centred, 1);
    }
};

class UmbraEditor final : public juce::AudioProcessorEditor, juce::Timer {
public:
    friend struct SaveTest;
    explicit UmbraEditor(UmbraProcessor& pr) : AudioProcessorEditor(pr), p(pr), bay(pr, [this](int i) { say(i); }, [this] { p.remember(); }) {
        skin = juce::ImageCache::getFromMemory(BinaryData::skin_jpg, BinaryData::skin_jpgSize); lightUp();
        for (size_t i = 0; i < patch0; ++i) {
            auto& k = knobs[i]; k.id = spots[i].id; k.setSliderStyle(juce::Slider::RotaryVerticalDrag); k.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0); k.setMouseDragSensitivity(180);
            if (spots[i].size == 0) {
                auto& b = switches[i]; b = std::make_unique<Switch>(); const int which = k.id; b->touched = [this, which] { say(which); }; b->remember = [this] { p.remember(); }; b->setWantsKeyboardFocus(false); b->setTitle(info[which].name); addAndMakeVisible(*b);
                presses[i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, idOf(which), *b); b->setBounds(juce::Rectangle<int>(50, 28).withCentre({ spots[i].x, spots[i].y })); continue;
            }
            const int id = k.id; k.touched = [this, id] { say(id); }; k.onDragStart = [this] { p.remember(); }; addAndMakeVisible(k); k.setTitle(info[id].name);
            links[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state, idOf(id), k);
            k.setBounds(juce::Rectangle<int>(spots[i].size + 10, spots[i].size + 10).withCentre({ spots[i].x, spots[i].y }));
        }
        addAndMakeVisible(saveButton); saveButton.setBounds(640, 269, 56, 26); saveButton.onClick = [this] { if (question.isVisible()) return; if (naming.isVisible()) finish(true); else ask(); };
        addChildComponent(naming); naming.setBounds(318, 262, 284, 40); naming.setFont(type(26, true, -0.03f)); naming.setJustification(juce::Justification::centred); naming.setInputRestrictions(28); naming.setSelectAllWhenFocused(true);
        naming.setColour(juce::TextEditor::backgroundColourId, juce::Colours::white); naming.setColour(juce::TextEditor::textColourId, ink); naming.setColour(juce::TextEditor::outlineColourId, ink.withAlpha(0.3f)); naming.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(0xffa6f000));
        naming.setColour(juce::TextEditor::highlightColourId, juce::Colour(0xffb4f53c)); naming.setColour(juce::TextEditor::highlightedTextColourId, ink); naming.setColour(juce::CaretComponent::caretColourId, ink); naming.onReturnKey = [this] { finish(true); }; naming.onEscapeKey = [this] { finish(false); };
        addChildComponent(question); question.replace.onClick = [this] { keepIt(question.name, true); }; question.second.onClick = [this] { keepIt(question.name, false); }; question.cancel.onClick = [this] { finish(false); };
        library = UmbraProcessor::saved(); addAndMakeVisible(bay); bay.setBounds(0, 0, 920, 722); bay.toBack(); addAndMakeVisible(undoButton); undoButton.setBounds(224, 269, 56, 26); undoButton.setEnabled(!p.past.empty()); undoButton.onClick = [this] { finish(false); tell(p.undo() ? "Undone" : "Nothing left to undo", 48); repaint(); };
        addAndMakeVisible(shuffleButton); shuffleButton.setBounds(146, 269, 70, 26); shuffleButton.onClick = [this] { finish(false); p.remember(); p.shuffle(); p.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true)); note.clear(); repaint(); focus(); };
        setWantsKeyboardFocus(true); setSize(920, 722); startTimerHz(24);
        menuLook.setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xfffbfbff)); menuLook.setColour(juce::PopupMenu::textColourId, ink); menuLook.setColour(juce::PopupMenu::headerTextColourId, juce::Colour(0xff5068d8));
        menuLook.setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xffb4f53c)); menuLook.setColour(juce::PopupMenu::highlightedTextColourId, ink); menuLook.setDefaultSansSerifTypeface(type(14).getTypefacePtr());
    }
    void paint(juce::Graphics& g) override {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(skin, getLocalBounds().toFloat());
        // The picture of the sun never moves. A lit-up copy of it fades in and out on top: a slow breath at rest, and brighter the longer notes are held, beating gently.
        g.setOpacity(light()); g.drawImage(lit, sunArea.toFloat()); g.setOpacity(1);
        { juce::GlyphArrangement word; const auto f = type(11.5f); word.addLineOfText(f, "Cutoff", 460 - juce::GlyphArrangement::getStringWidth(f, "Cutoff") / 2, 222); g.setColour(ink); word.draw(g); }   // the label stays crisp
        const int i = current(); const bool his = p.mine().isNotEmpty(); const bool rolled = p.mine() == UmbraProcessor::unnamed; const juce::String name = his ? p.mine().trim() : juce::String(presets[p.getCurrentProgram()].name), number = rolled || (his && i < numPresets) ? juce::String() : juce::String(i + 1);
        float size = 40; const float wide = juce::GlyphArrangement::getStringWidth(type(size, true, -0.045f), name); if (wide > 268) size *= 268 / wide;
        const auto big = type(size, true, -0.045f), small = type(size * 0.36f); const float w = juce::GlyphArrangement::getStringWidth(big, name), all = w + 3 + juce::GlyphArrangement::getStringWidth(small, number), x = 460 - all / 2;
        g.setColour(ink); juce::GlyphArrangement text; text.addLineOfText(big, name, x, 294); text.addLineOfText(small, number, x + w + 3, 294 - size * 0.42f);
        const juce::String under = note.isNotEmpty() ? note : rolled ? juce::String("Press Save to keep it") : his ? juce::String(i >= numPresets ? "My sounds" : "Press Save to keep it") : juce::String(presets[p.getCurrentProgram()].group); const auto line = type(13, false); text.addLineOfText(line, under, 460 - juce::GlyphArrangement::getStringWidth(line, under) / 2, 317); text.draw(g);
        for (float side : { -1.0f, 1.0f }) { juce::Path t; t.startNewSubPath(460 + side * 160, 276); t.lineTo(460 + side * 166, 282); t.lineTo(460 + side * 160, 288); g.strokePath(t, { 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }); }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (!juce::Rectangle<int>(280, 256, 360, 48).contains(e.getPosition())) return;
        if (e.x < 318) return step(-1);
        if (e.x > 602) return step(1);
        library = UmbraProcessor::saved(); const int now = current();
        juce::PopupMenu menu; menu.setLookAndFeel(&menuLook); 
        if (!library.empty()) { menu.addSectionHeader("My sounds"); for (int i = 0; i < int(library.size()); ++i) menu.addItem(numPresets + i + 1, library[size_t(i)].name, true, numPresets + i == now); if (p.mine().isNotEmpty() && now >= numPresets) { menu.addSeparator(); menu.addItem(9998, "Rename \"" + p.mine() + "\""); menu.addItem(9999, "Move \"" + p.mine() + "\" to the Trash"); } menu.addColumnBreak(); }
        juce::StringArray groups; for (auto& q : presets) groups.addIfNotAlreadyThere(q.group);
        for (auto& name : groups) { menu.addSectionHeader(name); for (int i = 0; i < numPresets; ++i) if (name == presets[i].group) menu.addItem(i + 1, presets[i].name, true, i == now); if (name == groups[groups.size() / 2 - 1]) menu.addColumnBreak(); }
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>(318, 256, 284, 48))),
            [safe = juce::Component::SafePointer<UmbraEditor>(this)](int r) { if (safe && r == 9998) safe->askRename(); else if (safe && r == 9999) safe->bin(); else if (safe && r > 0) safe->choose(r - 1); });
    }
    // left and right (or up and down) flip through the sounds; every other key goes on to the music app
    bool keyPressed(const juce::KeyPress& k) override {
        if (k.getModifiers().isAnyModifierKeyDown()) return false;
        if (k.isKeyCode(juce::KeyPress::leftKey) || k.isKeyCode(juce::KeyPress::upKey)) { step(-1); return true; }
        if (k.isKeyCode(juce::KeyPress::rightKey) || k.isKeyCode(juce::KeyPress::downKey)) { step(1); return true; }
        return false;
    }
private:
    // factory sounds come first, then his own
    int current() const { const auto m = p.mine(); if (m.isNotEmpty()) for (size_t i = 0; i < library.size(); ++i) if (library[i].name == m) return numPresets + int(i); return p.getCurrentProgram(); }
    void ask() { renaming.clear(); startTyping(p.mine() == UmbraProcessor::unnamed ? juce::String() : p.mine().isNotEmpty() ? p.mine() : "My " + juce::String(presets[p.getCurrentProgram()].name), "Name it, then press Enter"); }
    void askRename() { renaming = p.mine(); if (renaming.isNotEmpty()) startTyping(renaming, "Type the new name, then press Enter"); }
    void startTyping(const juce::String& start, const juce::String& hint) { question.setVisible(false); naming.setText(start, false); naming.setVisible(true); naming.toFront(true); naming.selectAll(); saveButton.setButtonText("Done"); tell(hint, 100000); }
    void close(const juce::String& result) { naming.setVisible(false); question.setVisible(false); renaming.clear(); saveButton.setButtonText("Save"); library = UmbraProcessor::saved(); repaint(); tell(result, 96); focus(); }
    void finish(bool keep) {
        if (question.isVisible()) { if (!keep) close("Not saved"); return; }
        if (!naming.isVisible()) return;
        const auto name = UmbraProcessor::tidy(naming.getText());
        if (!keep) return close(renaming.isNotEmpty() ? "Name not changed" : "Not saved");
        if (name.isEmpty()) return tell("It needs a name", 100000);
        if (renaming.isNotEmpty()) {
            if (!name.equalsIgnoreCase(renaming) && UmbraProcessor::taken(name) != juce::File()) return tell("You already have one called that. Try another name", 100000);
            return close(p.rename(renaming, name) ? "Renamed" : "Couldn't rename it");
        }
        if (UmbraProcessor::taken(name) != juce::File()) { naming.setVisible(false); question.name = name; question.setVisible(true); question.toFront(false); saveButton.setButtonText("Save"); return; }
        keepIt(name, false);
    }
    void keepIt(const juce::String& name, bool replace) { const auto as = p.save(name, replace); close(as.isEmpty() ? juce::String("Couldn't save that") : replace ? juce::String("Replaced") : "Saved as " + as); }
    void bin() { const auto i = current() - numPresets; if (i < 0) return; const bool gone = library[size_t(i)].file.moveToTrash(); if (gone) p.setMine({}); library = UmbraProcessor::saved(); repaint(); tell(gone ? "Moved to the Trash" : "Couldn't move it", 96); }
    void tell(const juce::String& t, int ticks) { note = t; quietFor = ticks; repaint(290, 256, 340, 70); }
    void step(int by) { library = UmbraProcessor::saved(); const int all = numPresets + int(library.size()); choose((current() + all + by) % all); }
    // How lit the sun is, 0 to 1
    float light() const { const float t = float(std::fmod(sunTime, 60.0)), breath = 0.5f - 0.5f * std::cos(t * twoPi / 5), beat = 0.5f + 0.5f * std::sin(t * twoPi / 1.5f); return 0.28f * breath * (1 - power) + power * (0.8f + 0.2f * beat); }
    // Makes the lit-up copy: wherever the picture is sunny (yellow, green, red, not blue) it gets brighter and warmer, with a soft bloom around it
    void lightUp() {
        const int w = sunArea.getWidth() * 2, h = sunArea.getHeight() * 2, x0 = sunArea.getX() * 2, y0 = sunArea.getY() * 2; lit = juce::Image(juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
        const auto from = juce::SoftwareImageType().convert(skin); const juce::Image::BitmapData in(from, juce::Image::BitmapData::readOnly); juce::Image::BitmapData out(lit, juce::Image::BitmapData::writeOnly);
        std::vector<float> sunny(size_t(w * h)), bloom, side(size_t(juce::jmax(w, h)));
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const auto c = in.getPixelColour(x + x0, y + y0); sunny[size_t(y * w + x)] = juce::jlimit(0.0f, 1.0f, juce::jmax(c.getFloatRed(), c.getFloatGreen()) - c.getFloatBlue()); }
        bloom = sunny; constexpr int reach = 22;
        for (int pass = 0; pass < 4; ++pass) { const bool across = pass % 2 == 0; const int n = across ? w : h, lines = across ? h : w, step = across ? 1 : w, next = across ? w : 1;   // two box blurs each way is close to a soft round one
            for (int k = 0; k < lines; ++k) { float* p0 = bloom.data() + k * next; float sum = 0; for (int i = -reach; i <= reach; ++i) sum += p0[juce::jlimit(0, n - 1, i) * step]; for (int i = 0; i < n; ++i) { side[size_t(i)] = sum / (2 * reach + 1); sum += p0[juce::jmin(n - 1, i + reach + 1) * step] - p0[juce::jmax(0, i - reach) * step]; } for (int i = 0; i < n; ++i) p0[i * step] = side[size_t(i)]; } }
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            const float r = std::hypot(float(x + x0) / 2 - 460, float(y + y0) / 2 - 150) / 198, edge = juce::jlimit(0.0f, 1.0f, (1 - r) * 3), k = juce::jmin(1.0f, 0.34f * sunny[size_t(y * w + x)] + 0.42f * bloom[size_t(y * w + x)]); const auto c = in.getPixelColour(x + x0, y + y0);
            auto up = [k](float v, float warm) { return 1 - (1 - v) * (1 - k * warm); }; out.setPixelColour(x, y, juce::Colour::fromFloatRGBA(up(c.getFloatRed(), 1), up(c.getFloatGreen(), 0.85f), up(c.getFloatBlue(), 0.4f), edge));
        }
    }
    static inline const juce::Rectangle<int> sunArea { 262, 0, 396, 350 };
    // Holding notes slowly charges the sun up to a limit (nearly there after about 6 seconds); letting go cools it down in about 2.
    void alive() { const double now = juce::Time::getMillisecondCounterHiRes(); charge(juce::jlimit(0.0, 0.2, (now - lastFrame) / 1000), p.holding()); lastFrame = now; }
    void charge(double dt, bool on) { power += ((on ? 1.0f : 0.0f) - power) * (1 - std::exp(-float(dt) / (on ? 2.6f : 0.7f))); sunTime += dt; }
    void focus() { if (isShowing()) grabKeyboardFocus(); }
    void choose(int i) { finish(false); p.remember(); if (i < numPresets) p.setCurrentProgram(i); else if (i - numPresets < int(library.size())) p.open(library[size_t(i - numPresets)]); p.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withProgramChanged(true)); note.clear(); repaint(); focus(); }
    void say(int i) { if (naming.isVisible() || question.isVisible()) return; note = i == PatchBay::hintPlugged ? juce::String("Pull off or double-click to unplug") : i == PatchBay::hintGone ? juce::String("Unplugged") : i < 0 ? juce::String("Drag this to a jack on the right") : nameOf(i) + "  " + show(i, p.value(i)) + (i >= patch0 ? "   Double-click to unplug" : ""); quietFor = 48; repaint(290, 256, 340, 70); }
    void timerCallback() override {
        if (isShowing()) { if (!focused) { focused = true; focus(); } alive(); repaint(sunArea); bay.tick(); }
        if (undoButton.isEnabled() == p.past.empty()) undoButton.setEnabled(!p.past.empty());
        float sum = float(p.getCurrentProgram()) * 100 + float(p.mine().hashCode() % 1000); for (int i = patch0; i < count; ++i) sum += p.value(i) * float(i);
        if (!juce::exactlyEqual(sum, last)) { last = sum; repaint(); }
        if (quietFor > 0 && --quietFor == 0) { note.clear(); repaint(290, 256, 340, 70); }
    }
    UmbraProcessor& p; std::vector<UmbraProcessor::Saved> library; Pill saveButton { "Save" }, undoButton { "Undo" }, shuffleButton { "Shuffle" }; double lastFrame = juce::Time::getMillisecondCounterHiRes(), sunTime = 0; float power = 0; juce::Image lit; Question question; juce::String renaming; bool focused = false; juce::TextEditor naming; juce::LookAndFeel_V4 menuLook; juce::Image skin; std::array<Knob, patch0> knobs; std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, patch0> links; std::array<std::unique_ptr<Switch>, patch0> switches; std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, patch0> presses; PatchBay bay;
    juce::String note; int quietFor = 0; float last = -1;
};
juce::AudioProcessorEditor* UmbraProcessor::createEditor() { return new UmbraEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new UmbraProcessor(); }
