#include <juce_audio_utils/juce_audio_utils.h>
#include "BinaryData.h"
#include "Engine.h"

struct Knob { const char *id, *name; float lo, hi, start, mid; int kind; int x, y, size; };  // kind 0 %, 1 time, 2 dB
// Ids are stored in saved projects: add new ones, never rename or remove.
static const Knob knobs[] = {
    { "drift",   "Seasick", 0, 1, 0.45f, 0.5f, 0, 92, 150, 116 },
    { "warmth",  "Warmth",  0, 1, 0.45f, 0.5f, 0, 244, 150, 116 },
    { "shape",   "Bite",    0, 1, 0.35f, 0.5f, 0, 396, 150, 116 },
    { "space",   "Space",   0, 1, 0.35f, 0.5f, 0, 548, 150, 116 },
    { "attack",  "Attack",  0.002f, 3, 0.01f, 0.3f, 1, 92, 272, 78 },
    { "release", "Release", 0.02f, 6, 0.5f, 0.8f, 1, 244, 272, 78 },
    { "sub",     "Sub",     0, 1, 0.3f, 0.5f, 0, 396, 272, 78 },
    { "volume",  "Volume", -40, 6, -6, -12, 2, 548, 272, 78 } };

static juce::String show(float v, int kind) {
    if (kind == 0) return juce::String(juce::roundToInt(v * 100)) + " %";
    if (kind == 1) return v < 1 ? juce::String(juce::roundToInt(v * 1000)) + " ms" : juce::String(v, 2) + " s";
    return juce::String(v, 1) + " dB";
}

class SeasickProcessor final : public juce::AudioProcessor {
public:
    SeasickProcessor() : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), state(*this, nullptr, "Seasick", layout()) {
        for (size_t i = 0; i < 8; ++i) raw[i] = state.getRawParameterValue(knobs[i].id);
    }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        for (auto& k : knobs) {
            juce::NormalisableRange<float> range(k.lo, k.hi); range.setSkewForCentre(k.mid);
            const int kind = k.kind;
            l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(k.id, 1), k.name, range, k.start,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([kind](float v, int) { return show(v, kind); })
                    .withValueFromStringFunction([kind](const juce::String& t) { const float v = t.getFloatValue(); return kind == 0 ? v / 100 : kind == 1 && t.contains("ms") ? v / 1000 : v; })));
        }
        return l;
    }
    void prepareToPlay(double rate, int) override { push(); engine.prepare(rate); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override { return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals noDenormals;
        push(); audio.clear();
        if (audio.getNumChannels() < 2) return;
        int at = 0; auto *l = audio.getWritePointer(0), *r = audio.getWritePointer(1);
        for (const auto m : midi) {
            const int to = juce::jlimit(at, audio.getNumSamples(), m.samplePosition);
            engine.render(l + at, r + at, to - at); at = to;
            const auto e = m.getMessage();
            if (e.isNoteOn()) engine.noteOn(e.getNoteNumber(), e.getFloatVelocity());
            else if (e.isNoteOff()) engine.noteOff(e.getNoteNumber());
            else if (e.isAllNotesOff() || e.isAllSoundOff()) engine.allOff();
            else if (e.isSustainPedalOn()) engine.sustain(true);
            else if (e.isSustainPedalOff()) engine.sustain(false);
            else if (e.isPitchWheel()) engine.pitchBend(float(e.getPitchWheelValue() - 8192) / 8192.0f * 2.0f);
        }
        engine.render(l + at, r + at, audio.getNumSamples() - at);
    }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Seasick"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& d) override { if (auto x = state.copyState().createXml()) copyXmlToBinary(*x, d); }
    void setStateInformation(const void* d, int n) override { if (auto x = getXmlFromBinary(d, n)) if (x->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*x)); }
    juce::AudioProcessorValueTreeState state;
private:
    void push() {
        seasick::Settings s; s.drift = *raw[0]; s.warmth = *raw[1]; s.shape = *raw[2]; s.space = *raw[3];
        s.attack = *raw[4]; s.release = *raw[5]; s.sub = *raw[6]; s.volumeDb = *raw[7]; engine.set(s);
    }
    seasick::Engine engine; std::atomic<float>* raw[8] {};
};

struct GlassKnob final : juce::LookAndFeel_V4 {
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override {
        const auto box = juce::Rectangle<int>(x, y, w, h).toFloat(); const float big = float(w) / 116.0f;
        const auto c = box.getCentre(); const float r = w > 100 ? 24.0f : 16.0f, t = w > 100 ? 6.0f : 4.5f, a = a0 + pos * (a1 - a0);
        juce::Path track, fill;
        track.addCentredArc(c.x, c.y, r, r, 0, a0, a1, true); fill.addCentredArc(c.x, c.y, r, r, 0, a0, a, true);
        const juce::PathStrokeType stroke(t, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        g.setColour(juce::Colour(0x70001630)); g.strokePath(track, stroke);
        g.setColour(juce::Colours::white); g.strokePath(fill, stroke);
        g.drawLine({ c, c.getPointOnCircumference(r - 1, a) }, t * 0.55f);
        g.setFont(juce::FontOptions(big > 0.9f ? 16.0f : 13.0f, juce::Font::bold));
        const int th = big > 0.9f ? 18 : 15;
        g.drawText(s.getName(), juce::Rectangle<int>(x, int(c.y - r - t) - th, w, th), juce::Justification::centred);
        g.drawText(s.getTextFromValue(s.getValue()), juce::Rectangle<int>(x, int(c.y + r * 0.8f + t * 0.5f), w, th), juce::Justification::centred);
    }
};

class SeasickEditor final : public juce::AudioProcessorEditor {
public:
    explicit SeasickEditor(SeasickProcessor& p) : AudioProcessorEditor(p) {
        skin = juce::ImageCache::getFromMemory(BinaryData::skin_png, BinaryData::skin_pngSize);
        for (size_t i = 0; i < 8; ++i) {
            auto& s = sliders[i]; const auto& k = knobs[i];
            s.setName(k.name); s.setSliderStyle(juce::Slider::RotaryVerticalDrag); s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            s.setLookAndFeel(&look); addAndMakeVisible(s);
            links[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state, k.id, s);
            s.setDoubleClickReturnValue(true, k.start);
        }
        setSize(640, 340);
    }
    ~SeasickEditor() override { for (auto& s : sliders) s.setLookAndFeel(nullptr); }
    void paint(juce::Graphics& g) override { g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(skin, getLocalBounds().toFloat()); }
    void resized() override { for (size_t i = 0; i < 8; ++i) sliders[i].setBounds(juce::Rectangle<int>(knobs[i].size, knobs[i].size).withCentre({ knobs[i].x, knobs[i].y })); }
private:
    juce::Image skin; GlassKnob look; juce::Slider sliders[8];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> links[8];
};
juce::AudioProcessorEditor* SeasickProcessor::createEditor() { return new SeasickEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SeasickProcessor(); }
