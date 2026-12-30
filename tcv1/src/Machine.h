// What the room needs to know about each machine standing in it. All three speak this, and otherwise know nothing of each other
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <memory>
namespace tcv {
struct Machine {
    explicit Machine(juce::AudioProcessor& h) : host(h) {}
    virtual ~Machine() = default;
    virtual void prepareToPlay(double rate, int block) = 0;
    virtual void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) = 0;
    virtual bool resting() const = 0;                                // everything has rung out, echoes and all
    virtual void getStateInformation(juce::MemoryBlock&) = 0;
    virtual void setStateInformation(const void*, int) = 0;
    virtual juce::String title() const = 0;                          // the sound it is set to, for its little screen in the room
    virtual float loudness() const = 0;
    virtual float waveAt(int i) const = 0;                             // 0 to 255, oldest first
    virtual std::unique_ptr<juce::Component> face() = 0;             // the machine up close, 1280 by 848
    juce::AudioPlayHead* getPlayHead() const { return host.getPlayHead(); }
    void updateHostDisplay(const juce::AudioProcessorListener::ChangeDetails& d) { host.updateHostDisplay(d); }
    juce::AudioProcessor& host;
};
std::unique_ptr<Machine> makeNavi(juce::AudioProcessor&);
std::unique_ptr<Machine> makeDaxter(juce::AudioProcessor&);
std::unique_ptr<Machine> makeLuigi(juce::AudioProcessor&);
constexpr int faceW = 1280, faceH = 848;
}
