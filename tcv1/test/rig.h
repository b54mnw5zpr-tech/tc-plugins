// A bare stand-in for the room, so one machine can be tested on its own the way the standalone ones were
#pragma once
struct Bench final : juce::AudioProcessor {
    Bench() : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)) {}
    void prepareToPlay(double, int) override {} void releaseResources() override {} void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override {} juce::AudioProcessorEditor* createEditor() override { return nullptr; } bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "Bench"; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0; } int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram(int) override {} const juce::String getProgramName(int) override { return {}; } void changeProgramName(int, const juce::String&) override {} void getStateInformation(juce::MemoryBlock&) override {} void setStateInformation(const void*, int) override {}
};
struct HasBench { Bench bench; };
template <typename U> struct Rig : private HasBench, public U {
    Rig() : U(HasBench::bench) {} void setPlayConfigDetails(int a, int b, double r, int n) { bench.setPlayConfigDetails(a, b, r, n); } void setPlayHead(juce::AudioPlayHead* h) { bench.setPlayHead(h); } juce::AudioProcessor& asHost() { return bench; } void releaseResources() {}
    void processBlockBypassed(juce::AudioBuffer<float>& a, juce::MidiBuffer& m) { U::processBlock(a, m); a.clear(); }
};
template <typename F, typename P> struct Window : juce::Component { explicit Window(P& p) : face(p) { addAndMakeVisible(face); setSize(1200, 795); } void resized() override { face.setTransform(juce::AffineTransform::scale(float(getWidth()) / 1280.0f, float(getHeight()) / 848.0f)); } F face; };
