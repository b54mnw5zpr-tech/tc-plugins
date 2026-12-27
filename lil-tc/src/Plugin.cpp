#include <juce_audio_utils/juce_audio_utils.h>
#include "BinaryData.h"
#include "Engine.h"
#include "Layout.h"
#include "Presets.h"
using namespace liltc;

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

class LilProcessor final : public juce::AudioProcessor {
public:
    LilProcessor() : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), state(*this, nullptr, "LilTC", layout()) {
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
    const juce::String getName() const override { return "Lil TC"; }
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

struct Knob final : juce::Slider {
    std::function<void()> touched;
    int id = 0;
    void mouseEnter(const juce::MouseEvent& e) override { Slider::mouseEnter(e); if (touched) touched(); }
    void valueChanged() override { if (touched && isMouseOverOrDragging()) touched(); }
    void paint(juce::Graphics& g) override {
        const auto c = getLocalBounds().toFloat().getCentre(); const float cap = float(id == cutoff ? 76 : 54) * 0.36f, r = cap + 4.5f, a0 = -2.36f, a1 = 2.36f;
        const float a = a0 + float(valueToProportionOfLength(getValue())) * (a1 - a0), from = getMinimum() < 0 && id != volume ? 0.0f : a0;
        juce::Path track, fill; track.addCentredArc(c.x, c.y, r, r, 0, a0, a1, true); fill.addCentredArc(c.x, c.y, r, r, 0, juce::jmin(from, a), juce::jmax(from, a), true);
        const juce::PathStrokeType st(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.setColour(juce::Colour(id == volume ? 0x50ffe9c4 : 0x384a2418)); g.strokePath(track, st); g.setColour(juce::Colour(id == volume ? 0xffffc861 : 0xff4a2418)); g.strokePath(fill, st);
        g.setColour(juce::Colour(0xff1c0f0d)); g.drawLine({ c.getPointOnCircumference(cap * 0.2f, a), c.getPointOnCircumference(cap * 0.96f, a) }, 4.5f);
        g.setColour(juce::Colour(0xfffff4dc)); g.drawLine({ c.getPointOnCircumference(cap * 0.25f, a), c.getPointOnCircumference(cap * 0.92f, a) }, 2.4f);
    }
};

struct Switch final : juce::ToggleButton {
    std::function<void()> touched;
    void mouseEnter(const juce::MouseEvent& e) override { ToggleButton::mouseEnter(e); if (touched) touched(); }
    void clicked() override { if (touched) touched(); }
    void paintButton(juce::Graphics& g, bool over, bool) override {
        const auto b = getLocalBounds().toFloat().reduced(3); const bool lit = getToggleState();
        if (lit) { g.setColour(juce::Colour(0xff2f86d6)); g.fillRoundedRectangle(b, b.getHeight() / 2); g.setColour(juce::Colours::white.withAlpha(0.3f)); g.fillRoundedRectangle(b.reduced(4, 2).removeFromTop(6), 3); }
        const auto dot = juce::Rectangle<float>(b.getHeight() - 3, b.getHeight() - 3).withCentre({ lit ? b.getRight() - b.getHeight() / 2 : b.getX() + b.getHeight() / 2, b.getCentreY() });
        g.setGradientFill({ juce::Colour(lit ? 0xffffffff : 0xffd9c39a), dot.getX(), dot.getY(), juce::Colour(lit ? 0xffbfe0ff : 0xff7a6340), dot.getX(), dot.getBottom(), false }); g.fillEllipse(over ? dot.expanded(0.8f) : dot);
    }
};

class PatchBay final : public juce::Component {
public:
    PatchBay(LilProcessor& pr, std::function<void(int)> t) : p(pr), touched(std::move(t)) {}
    bool hitTest(int x, int y) override { const juce::Point<float> q { float(x), float(y) }; return sourceAt(q) >= 0 || ballAt(q) >= 0; }
    void paint(juce::Graphics& g) override {
        for (int s = 0; s < 4; ++s) for (int d = 0; d < 5; ++d) { const int i = cable(s, d); if (plugged(i)) { draw(g, from(s), to(d), s); ball(g, i); } }
        if (pulling >= 0) draw(g, from(pulling), mouse, pulling);
    }
    void mouseMove(const juce::MouseEvent& e) override { const int b = ballAt(e.position); if (b >= 0) touched(b); setMouseCursor(b >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::PointingHandCursor); }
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
    static juce::Colour colour(int s) { return juce::Colour(std::array<juce::uint32, 4> { 0xff9b76f5, 0xfff0605a, 0xfff2b431, 0xff2cc0b1 }[size_t(s)]); }
    bool plugged(int i) const { return std::abs(p.value(i)) > 0.004f || i == held; }
    juce::RangedAudioParameter* param(int i) const { return p.state.getParameter(idOf(i)); }
    void set(int i, float v) { param(i)->setValueNotifyingHost(param(i)->convertTo0to1(v)); }
    // cables hang lower the longer they are; each ball sits at its own place along the cable so they do not stack up
    static juce::Path hang(juce::Point<float> a, juce::Point<float> b) { const float sag = 34 + std::abs(b.x - a.x) * 0.11f; juce::Path q; q.startNewSubPath(a); q.cubicTo(a.x + (b.x - a.x) * 0.2f, a.y + sag, b.x - (b.x - a.x) * 0.2f, b.y + sag, b.x, b.y); return q; }
    static juce::Point<float> spot(int i) { const int s = (i - patch0) / 5, d = (i - patch0) % 5; const auto q = hang(from(s), to(d)); return q.getPointAlongPath(q.getLength() * (0.36f + 0.08f * float(s) + 0.015f * float(d))); }
    static void draw(juce::Graphics& g, juce::Point<float> a, juce::Point<float> b, int s) {
        const auto q = hang(a, b); const auto round = juce::PathStrokeType::rounded; const auto curved = juce::PathStrokeType::curved;
        g.setColour(juce::Colours::black.withAlpha(0.45f)); g.strokePath(q, { 8, curved, round }, juce::AffineTransform::translation(1, 4));
        g.setColour(colour(s).darker(0.5f)); g.strokePath(q, { 6.5f, curved, round }); g.setColour(colour(s)); g.strokePath(q, { 4.2f, curved, round });
        g.setColour(juce::Colours::white.withAlpha(0.4f)); g.strokePath(q, { 1.2f, curved, round }, juce::AffineTransform::translation(0, -1.2f));
        for (auto e : { a, b }) { g.setColour(colour(s).darker(0.6f)); g.fillEllipse(juce::Rectangle<float>(17, 17).withCentre(e)); g.setColour(colour(s)); g.fillEllipse(juce::Rectangle<float>(11, 11).withCentre(e)); }
    }
    void ball(juce::Graphics& g, int i) const {
        const auto c = spot(i); const float v = p.value(i); const auto col = colour((i - patch0) / 5);
        g.setColour(juce::Colour(0xff160a1c)); g.fillEllipse(juce::Rectangle<float>(25, 25).withCentre(c)); juce::Path arc; arc.addCentredArc(c.x, c.y, 10, 10, 0, juce::jmin(0.0f, v * 2.7f), juce::jmax(0.0f, v * 2.7f), true);
        g.setColour(col.brighter(0.2f)); g.strokePath(arc, juce::PathStrokeType(3.5f)); g.setColour(juce::Colours::white); g.drawLine({ c, c.getPointOnCircumference(8, v * 2.7f) }, 2);
    }
    int ballAt(juce::Point<float> q) const { for (int i = count - 1; i >= patch0; --i) if (plugged(i) && spot(i).getDistanceFrom(q) < 14) return i; return -1; }
    static int sourceAt(juce::Point<float> q) { for (int s = 0; s < 4; ++s) if (from(s).getDistanceFrom(q) < 22) return s; return -1; }
    LilProcessor& p; std::function<void(int)> touched; int held = -1, pulling = -1; float start = 0; juce::Point<float> mouse;
};

class LilEditor final : public juce::AudioProcessorEditor, juce::Timer {
public:
    explicit LilEditor(LilProcessor& pr) : AudioProcessorEditor(pr), p(pr), bay(pr, [this](int i) { say(i); }) {
        skin = juce::ImageCache::getFromMemory(BinaryData::skin_png, BinaryData::skin_pngSize);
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
    }
    void paint(juce::Graphics& g) override {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(skin, getLocalBounds().toFloat());
        const auto amber = juce::Colour(0xffffb347); const int i = p.getCurrentProgram();
        g.setColour(amber); g.setFont(juce::FontOptions(21.0f, juce::Font::bold)); g.drawText(presets[i].name, 340, 22, 284, 27, juce::Justification::centred);
        g.setFont(juce::FontOptions(12.5f)); g.setColour(amber.withAlpha(0.75f)); g.drawText(note.isNotEmpty() ? note : juce::String(presets[i].group) + "  " + juce::String(i + 1) + " / " + juce::String(numPresets), 340, 48, 284, 17, juce::Justification::centred);
        for (int side : { -1, 1 }) { juce::Path t; const float x = side < 0 ? 321.0f : 643.0f; t.addTriangle(x + float(side) * 7, 45, x - float(side) * 5, 36, x - float(side) * 5, 54); g.setColour(amber); g.fillPath(t); }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (!juce::Rectangle<int>(300, 20, 364, 50).contains(e.getPosition())) return;
        const int now = p.getCurrentProgram();
        if (e.x < 342) return choose((now + numPresets - 1) % numPresets);
        if (e.x > 622) return choose((now + 1) % numPresets);
        juce::PopupMenu menu; juce::StringArray groups; for (auto& q : presets) groups.addIfNotAlreadyThere(q.group);
        for (auto& name : groups) { menu.addSectionHeader(name); for (int i = 0; i < numPresets; ++i) if (name == presets[i].group) menu.addItem(i + 1, presets[i].name, true, i == now); if (name == groups[groups.size() / 2 - 1]) menu.addColumnBreak(); }
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>(300, 20, 364, 50))),
            [safe = juce::Component::SafePointer<LilEditor>(this)](int r) { if (safe && r > 0) safe->choose(r - 1); });
    }
private:
    void choose(int i) { p.setCurrentProgram(i); p.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withProgramChanged(true)); note.clear(); repaint(); }
    void say(int i) { note = nameOf(i) + "   " + show(i, p.value(i)); quietFor = 48; repaint(290, 10, 390, 70); }
    void timerCallback() override {
        float sum = float(p.getCurrentProgram()) * 100; for (int i = patch0; i < count; ++i) sum += p.value(i) * float(i);
        if (!juce::exactlyEqual(sum, last)) { last = sum; repaint(); }
        if (quietFor > 0 && --quietFor == 0) { note.clear(); repaint(290, 10, 390, 70); }
    }
    LilProcessor& p; juce::Image skin; std::array<Knob, patch0> knobs; std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, patch0> links; std::array<std::unique_ptr<Switch>, patch0> switches; std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, patch0> presses; PatchBay bay;
    juce::String note; int quietFor = 0; float last = -1;
};
juce::AudioProcessorEditor* LilProcessor::createEditor() { return new LilEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LilProcessor(); }
