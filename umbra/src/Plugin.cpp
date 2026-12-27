#include <juce_audio_utils/juce_audio_utils.h>
#include "BinaryData.h"
#include "Engine.h"
#include "Layout.h"
#include "Presets.h"
using namespace umbra;

static juce::String idOf(int i) { return i < patch0 ? juce::String(info[i].id) : "cable" + juce::String((i - patch0) / 5) + juce::String((i - patch0) % 5); }
static juce::String nameOf(int i) { return i < patch0 ? juce::String(info[i].name) : juce::String(sources[(i - patch0) / 5]) + " > " + dests[(i - patch0) % 5]; }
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
            l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(idOf(i), 1), nameOf(i), range, first[size_t(i)],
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
        engine.render(l + at, r + at, audio.getNumSamples() - at);
    }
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
        program = i; const auto v = valuesOf(i);
        for (int k = 0; k < count; ++k) { auto* p = state.getParameter(idOf(k)); p->setValueNotifyingHost(p->convertTo0to1(v[size_t(k)])); }
    }
    void getStateInformation(juce::MemoryBlock& d) override { if (auto x = state.copyState().createXml()) { x->setAttribute("preset", getProgramName(program)); copyXmlToBinary(*x, d); } }
    void setStateInformation(const void* d, int n) override {
        auto x = getXmlFromBinary(d, n); if (!x || !x->hasTagName(state.state.getType())) return;
        for (int i = 0; i < numPresets; ++i) if (x->getStringAttribute("preset") == presets[i].name) program = i;   // by name, so presets can be reordered later
        state.replaceState(juce::ValueTree::fromXml(*x));
    }
    float value(int i) const { return *raw[size_t(i)]; }
    juce::AudioProcessorValueTreeState state;
private:
    void push() { Values v; for (size_t i = 0; i < count; ++i) v[i] = *raw[i]; engine.set(v); }
    Engine engine; std::array<std::atomic<float>*, count> raw {}; std::atomic<int> program { 0 };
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
    std::function<void()> touched;
    void mouseEnter(const juce::MouseEvent& e) override { ToggleButton::mouseEnter(e); if (touched) touched(); }
    void clicked() override { if (touched) touched(); }
    void paintButton(juce::Graphics& g, bool over, bool) override {
        const auto b = getLocalBounds().toFloat().withSizeKeepingCentre(48, 26); const bool lit = getToggleState();
        g.setColour(juce::Colour(lit ? 0xffa6f000 : 0xffdfe3f6)); g.fillRoundedRectangle(b, 13); g.setColour(juce::Colours::white); g.drawRoundedRectangle(b, 13, 1.4f);
        chrome(g, b.getCentre().translated(lit ? 11.0f : -11.0f, 0), over ? 10.2f : 9.5f);
    }
};

class PatchBay final : public juce::Component {
public:
    PatchBay(UmbraProcessor& pr, std::function<void(int)> t) : p(pr), touched(std::move(t)) {}
    bool hitTest(int x, int y) override { const juce::Point<float> q { float(x), float(y) }; return sourceAt(q) >= 0 || ballAt(q) >= 0; }
    void paint(juce::Graphics& g) override {
        for (int s = 0; s < 4; ++s) for (int d = 0; d < 5; ++d) { const int i = cable(s, d); if (plugged(i)) draw(g, from(s), to(d), s); }
        for (int i = patch0; i < count; ++i) if (plugged(i)) ball(g, i);
        if (pulling >= 0) draw(g, from(pulling), mouse, pulling);
    }
    void mouseMove(const juce::MouseEvent& e) override { const int b = ballAt(e.position); touched(b); setMouseCursor(b >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::PointingHandCursor); }
    void mouseDown(const juce::MouseEvent& e) override {
        mouse = e.position; held = ballAt(mouse);
        if (held >= 0) { start = p.value(held); param(held)->beginChangeGesture(); } else pulling = sourceAt(mouse);
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        mouse = e.position;
        if (held >= 0) { set(held, juce::jlimit(-1.0f, 1.0f, start - float(e.getDistanceFromDragStartY()) / 130.0f)); touched(held); }
        repaint();
    }
    void mouseUp(const juce::MouseEvent& e) override {
        if (held >= 0) param(held)->endChangeGesture();
        else if (pulling >= 0) for (int d = 0; d < 5; ++d) if (to(d).getDistanceFrom(e.position) < 36) { const int i = cable(pulling, d); if (!plugged(i)) { param(i)->beginChangeGesture(); set(i, 0.35f); param(i)->endChangeGesture(); } touched(i); }
        held = pulling = -1; repaint();
    }
    void mouseDoubleClick(const juce::MouseEvent& e) override { const int b = ballAt(e.position); if (b >= 0) { param(b)->beginChangeGesture(); set(b, 0); param(b)->endChangeGesture(); touched(b); repaint(); } }
private:
    static juce::Point<float> from(int s) { return { float(sourceX + s * sourceStep), float(jackY) }; }
    static juce::Point<float> to(int d) { return { float(destX + d * destStep), float(jackY) }; }
    static juce::Colour colour(int s) { return juce::Colour(std::array<juce::uint32, 4> { 0xff8fdc00, 0xffff4a1c, 0xffa04dff, 0xff00aed0 }[size_t(s)]); }
    bool plugged(int i) const { return std::abs(p.value(i)) > 0.004f || i == held; }
    juce::RangedAudioParameter* param(int i) const { return p.state.getParameter(idOf(i)); }
    void set(int i, float v) { param(i)->setValueNotifyingHost(param(i)->convertTo0to1(v)); }
    // cables hang lower the longer they are; each ball sits at its own place along the cable so they do not stack up
    static juce::Path hang(juce::Point<float> a, juce::Point<float> b) { const float sag = 34 + std::abs(b.x - a.x) * 0.11f; juce::Path q; q.startNewSubPath(a); q.cubicTo(a.x + (b.x - a.x) * 0.2f, a.y + sag, b.x - (b.x - a.x) * 0.2f, b.y + sag, b.x, b.y); return q; }
    static juce::Point<float> spot(int i) { const int s = (i - patch0) / 5, d = (i - patch0) % 5; const auto q = hang(from(s), to(d)); return q.getPointAlongPath(q.getLength() * (0.36f + 0.08f * float(s) + 0.015f * float(d))); }
    static void draw(juce::Graphics& g, juce::Point<float> a, juce::Point<float> b, int s) {
        const auto q = hang(a, b); const float length = q.getLength(); g.setColour(colour(s)); g.strokePath(q, { 3, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
        int n = 0;   // the cable is a vine: a leaf every so often, on alternating sides
        for (float at = 16; at < length - 14; at += 17 + float(n * 7 % 5), ++n) {
            const auto p0 = q.getPointAlongPath(at), p1 = q.getPointAlongPath(at + 1); const float l = 9 + float(n * 7 % 6), turn = std::atan2(p1.y - p0.y, p1.x - p0.x) + (n % 2 ? -0.85f : 0.85f);
            juce::Path leaf; leaf.startNewSubPath(0, 0); leaf.quadraticTo(l * 0.5f, -l * 0.38f, l, 0); leaf.quadraticTo(l * 0.5f, l * 0.34f, 0, 0); g.fillPath(leaf, juce::AffineTransform::rotation(turn).translated(p0.x, p0.y));
        }
        for (auto e : { a, b }) g.fillEllipse(juce::Rectangle<float>(10, 10).withCentre(e));
    }
    void ball(juce::Graphics& g, int i) const {
        const auto c = spot(i); const float v = p.value(i); chrome(g, c, 12); juce::Path arc; arc.addCentredArc(c.x, c.y, 15, 15, 0, juce::jmin(0.0f, v * 2.35f), juce::jmax(0.0f, v * 2.35f), true);
        g.setColour(colour((i - patch0) / 5).darker(0.15f)); g.strokePath(arc, { 3, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }); needle(g, c, 12, v * 2.35f);
    }
    int ballAt(juce::Point<float> q) const { for (int i = count - 1; i >= patch0; --i) if (plugged(i) && spot(i).getDistanceFrom(q) < 14) return i; return -1; }
    static int sourceAt(juce::Point<float> q) { for (int s = 0; s < 4; ++s) if (from(s).getDistanceFrom(q) < 22) return s; return -1; }
    UmbraProcessor& p; std::function<void(int)> touched; int held = -1, pulling = -1; float start = 0; juce::Point<float> mouse;
};

class UmbraEditor final : public juce::AudioProcessorEditor, juce::Timer {
public:
    explicit UmbraEditor(UmbraProcessor& pr) : AudioProcessorEditor(pr), p(pr), bay(pr, [this](int i) { say(i); }) {
        skin = juce::ImageCache::getFromMemory(BinaryData::skin_jpg, BinaryData::skin_jpgSize);
        for (size_t i = 0; i < patch0; ++i) {
            auto& k = knobs[i]; k.id = spots[i].id; k.setSliderStyle(juce::Slider::RotaryVerticalDrag); k.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0); k.setMouseDragSensitivity(180);
            if (spots[i].size == 0) {
                auto& b = switches[i]; b = std::make_unique<Switch>(); const int which = k.id; b->touched = [this, which] { say(which); }; b->setTitle(info[which].name); addAndMakeVisible(*b);
                presses[i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, idOf(which), *b); b->setBounds(juce::Rectangle<int>(50, 28).withCentre({ spots[i].x, spots[i].y })); continue;
            }
            const int id = k.id; k.touched = [this, id] { say(id); }; addAndMakeVisible(k); k.setTitle(info[id].name);
            links[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state, idOf(id), k);
            k.setBounds(juce::Rectangle<int>(spots[i].size + 10, spots[i].size + 10).withCentre({ spots[i].x, spots[i].y }));
        }
        addAndMakeVisible(bay); bay.setBounds(0, 0, 920, 722); bay.toBack(); setSize(920, 722); startTimerHz(24);
        menuLook.setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xfffbfbff)); menuLook.setColour(juce::PopupMenu::textColourId, ink); menuLook.setColour(juce::PopupMenu::headerTextColourId, juce::Colour(0xff5068d8));
        menuLook.setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xffb4f53c)); menuLook.setColour(juce::PopupMenu::highlightedTextColourId, ink); menuLook.setDefaultSansSerifTypeface(type(14).getTypefacePtr());
    }
    void paint(juce::Graphics& g) override {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(skin, getLocalBounds().toFloat());
        const int i = p.getCurrentProgram(); const juce::String name(presets[i].name), number(i + 1);
        float size = 40; const float wide = juce::GlyphArrangement::getStringWidth(type(size, true, -0.045f), name); if (wide > 268) size *= 268 / wide;
        const auto big = type(size, true, -0.045f), small = type(size * 0.36f); const float w = juce::GlyphArrangement::getStringWidth(big, name), all = w + 3 + juce::GlyphArrangement::getStringWidth(small, number), x = 460 - all / 2;
        g.setColour(ink); juce::GlyphArrangement text; text.addLineOfText(big, name, x, 294); text.addLineOfText(small, number, x + w + 3, 294 - size * 0.42f);
        const juce::String under = note.isNotEmpty() ? note : juce::String(presets[i].group); const auto line = type(13, false); text.addLineOfText(line, under, 460 - juce::GlyphArrangement::getStringWidth(line, under) / 2, 317); text.draw(g);
        for (float side : { -1.0f, 1.0f }) { juce::Path t; t.startNewSubPath(460 + side * 160, 276); t.lineTo(460 + side * 166, 282); t.lineTo(460 + side * 160, 288); g.strokePath(t, { 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }); }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (!juce::Rectangle<int>(280, 256, 360, 48).contains(e.getPosition())) return;
        const int now = p.getCurrentProgram();
        if (e.x < 318) return choose((now + numPresets - 1) % numPresets);
        if (e.x > 602) return choose((now + 1) % numPresets);
        juce::PopupMenu menu; menu.setLookAndFeel(&menuLook); juce::StringArray groups; for (auto& q : presets) groups.addIfNotAlreadyThere(q.group);
        for (auto& name : groups) { menu.addSectionHeader(name); for (int i = 0; i < numPresets; ++i) if (name == presets[i].group) menu.addItem(i + 1, presets[i].name, true, i == now); if (name == groups[groups.size() / 2 - 1]) menu.addColumnBreak(); }
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>(318, 256, 284, 48))),
            [safe = juce::Component::SafePointer<UmbraEditor>(this)](int r) { if (safe && r > 0) safe->choose(r - 1); });
    }
private:
    void choose(int i) { p.setCurrentProgram(i); p.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withProgramChanged(true)); note.clear(); repaint(); }
    void say(int i) { note = i < 0 ? juce::String("Drag this to a jack on the right") : nameOf(i) + "  " + show(i, p.value(i)) + (i >= patch0 ? "   Double-click to unplug" : ""); quietFor = 48; repaint(290, 256, 340, 70); }
    void timerCallback() override {
        float sum = float(p.getCurrentProgram()) * 100; for (int i = patch0; i < count; ++i) sum += p.value(i) * float(i);
        if (!juce::exactlyEqual(sum, last)) { last = sum; repaint(); }
        if (quietFor > 0 && --quietFor == 0) { note.clear(); repaint(290, 256, 340, 70); }
    }
    UmbraProcessor& p; juce::LookAndFeel_V4 menuLook; juce::Image skin; std::array<Knob, patch0> knobs; std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, patch0> links; std::array<std::unique_ptr<Switch>, patch0> switches; std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, patch0> presses; PatchBay bay;
    juce::String note; int quietFor = 0; float last = -1;
};
juce::AudioProcessorEditor* UmbraProcessor::createEditor() { return new UmbraEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new UmbraProcessor(); }
