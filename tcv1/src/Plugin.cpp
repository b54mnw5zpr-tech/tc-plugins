// TCV1: one plugin, one room, three machines on the desk. This file is the room: which machine is being played, the mixer behind them, and the walk up to each one
#include "Machine.h"
#include "RoomArt.h"
#include "Room.h"
#include <array>
using juce::String;
enum Who { navi, luigi, daxter, whoCount };
static const char* const names[whoCount] { "NAVI", "LUIGI", "DAXTER" }; static const char* const tags[whoCount] { "navi", "luigi", "daxter" }; static const char* const flights[whoCount] { "navi", "luigi", "dax" };
using Pt = juce::Point<float>;

class RoomProcessor final : public juce::AudioProcessor {
public:
    RoomProcessor() : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)) { synth[navi] = tcv::makeNavi(*this); synth[luigi] = tcv::makeLuigi(*this); synth[daxter] = tcv::makeDaxter(*this); }
    void prepareToPlay(double rate, int block) override { for (auto& s : synth) s->prepareToPlay(rate, block); side.setSize(2, juce::jmax(16, block)); ready = true; last = chosen; }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override { return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals quiet; const int n = audio.getNumSamples(); if (!ready || audio.getNumChannels() < 2) { audio.clear(); return; } const int now = chosen;
        if (now != last && n > 0) {   // the one he walked away from lets go of its keys and rings out by itself
            letGo.clear(); for (int c = 1; c <= 16; ++c) { letGo.addEvent(juce::MidiMessage::allNotesOff(c), 0); letGo.addEvent(juce::MidiMessage::pitchWheel(c, 8192), 0); } letGo.addEvent(juce::MidiMessage::controllerEvent(1, 1, 0), 0); letGo.addEvent(juce::MidiMessage::channelPressureChange(1, 0), 0);
        } else letGo.clear();
        synth[size_t(now)]->processBlock(audio, midi);
        for (int k = 0; k < whoCount; ++k) if (k != now) {
            auto& s = *synth[size_t(k)]; const bool leaving = k == last && !letGo.isEmpty(); if (s.resting() && !leaving) continue; juce::MidiBuffer none;
            for (int at = 0; at < n;) { const int m = juce::jmin(n - at, side.getNumSamples()); juce::AudioBuffer<float> part(side.getArrayOfWritePointers(), 2, m); s.processBlock(part, leaving && at == 0 ? letGo : none); for (int c = 0; c < 2; ++c) audio.addFrom(c, at, part, c, 0, m); at += m; }
        }
        if (n > 0) last = now;
    }
    void processBlockBypassed(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override { processBlock(audio, midi); audio.clear(); }   // still hears keys being let go, so nothing sticks
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const String getName() const override { return JucePlugin_Name; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 10; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram(int) override {} const String getProgramName(int) override { return JucePlugin_Name; } void changeProgramName(int, const String&) override {}
    void getStateInformation(juce::MemoryBlock& d) override {
        juce::XmlElement x("TCV1"); x.setAttribute("made", 1); x.setAttribute("playing", tags[chosen]); x.setAttribute("inside", inside.load()); x.setAttribute("window", width);
        for (int k = 0; k < whoCount; ++k) { juce::MemoryBlock m; synth[size_t(k)]->getStateInformation(m); if (auto one = getXmlFromBinary(m.getData(), int(m.getSize()))) x.createNewChildElement(tags[k])->addChildElement(one.release()); } copyXmlToBinary(x, d);
    }
    void setStateInformation(const void* d, int n) override {
        const auto x = getXmlFromBinary(d, n); if (!x || !x->hasTagName("TCV1")) return;
        for (int k = 0; k < whoCount; ++k) { if (auto* one = x->getChildByName(tags[k])) if (auto* in = one->getFirstChildElement()) { juce::MemoryBlock m; copyXmlToBinary(*in, m); synth[size_t(k)]->setStateInformation(m.getData(), int(m.getSize())); } if (x->getStringAttribute("playing") == tags[k]) chosen = k; }
        inside = x->getBoolAttribute("inside", false); width = juce::jlimit(800, 3000, x->getIntAttribute("window", width)); ++version;
    }
    void choose(int k) { if (k != chosen) { chosen = k; updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true)); } }
    std::array<std::unique_ptr<tcv::Machine>, whoCount> synth; std::atomic<int> chosen { luigi }, version { 0 }; std::atomic<bool> inside { false }; int width = 1280;
private:
    juce::AudioBuffer<float> side; juce::MidiBuffer letGo; int last = luigi; bool ready = false;
};

static juce::Font type(float px, bool bold = true) {
   #if JUCE_MAC
    const char* const face = "Helvetica";
   #else
    const char* const face = "Nimbus Sans";
   #endif
    return juce::Font(juce::FontOptions(face, bold ? "Bold" : "Regular", px)).withPointHeight(px * .92f);
}
static juce::Image picture(const String& name) { int n = 0; const auto* d = RoomArt::getNamedResource(name.toRawUTF8(), n); return d ? juce::ImageFileFormat::loadFrom(d, size_t(n)) : juce::Image(); }

// The whole room from the door. The machine under the mouse lights up; a click walks up to it
class RoomView final : public juce::Component, private juce::Timer {
public:
    explicit RoomView(RoomProcessor& pr) : p(pr) {
        setSize(tcv::faceW, tcv::faceH); setOpaque(true); setWantsKeyboardFocus(true);
        wide = cached(0, [] { return juce::NativeImageType().convert(picture("wide_jpg")); }); masks = cached(1, [] { return juce::SoftwareImageType().convert(picture("masks_png")).convertedToFormat(juce::Image::RGB); });
        for (int k = 0; k < whoCount; ++k) { juce::Rectangle<int> r; const juce::Image::BitmapData m(masks, juce::Image::BitmapData::readOnly); for (int y = 0; y < m.height; y += 2) for (int x = 0; x < m.width; x += 2) if (amount(m, x, y, k) > 128) r = r.isEmpty() ? juce::Rectangle<int>(x, y, 2, 2) : r.getUnion({ x, y, 2, 2 }); area[size_t(k)] = (r.toFloat() * (float(tcv::faceW) / float(m.width))).getSmallestIntegerContainer().expanded(6); }
        for (int k = 0; k < whoCount; ++k) spot[size_t(k)] = cached(2 + k, [this, k] { return light(k); });
        startTimerHz(30);
    }
    std::function<void(int)> enter;
    int machineAt(Pt q) const { if (!masks.isValid()) return -1; const float s = float(masks.getWidth()) / float(tcv::faceW); const int x = int(q.x * s), y = int(q.y * s); const juce::Image::BitmapData m(masks, juce::Image::BitmapData::readOnly); for (int k = 0; k < whoCount; ++k) for (auto d : { juce::Point<int>(0, 0), { -3, 0 }, { 3, 0 }, { 0, -3 }, { 0, 3 } }) if (juce::isPositiveAndBelow(x + d.x, m.width) && juce::isPositiveAndBelow(y + d.y, m.height) && amount(m, x + d.x, y + d.y, k) > 128) return k; return -1; }
    static Pt at(int k, float x, float y) { const auto& m = room::screens[k].view; const auto row = [&](int i) { return m[i][0] * x + m[i][1] * y + m[i][2] * .162f + m[i][3]; }; return { row(0) / row(2), row(1) / row(2) }; }
    void paint(juce::Graphics& g) override {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); if (wide.isValid()) g.drawImage(wide, getLocalBounds().toFloat()); else g.fillAll(juce::Colour(0xffcbb89a));
        for (int k = 0; k < whoCount; ++k) if (glow[size_t(k)] > .01f) { g.setOpacity(glow[size_t(k)]); g.drawImage(spot[size_t(k)], getLocalBounds().toFloat()); } g.setOpacity(1);
        for (int k = 0; k < whoCount; ++k) little(g, k);
        for (int k = 0; k < whoCount; ++k) if (glow[size_t(k)] > .02f) tag(g, k, glow[size_t(k)]);
    }
    void mouseMove(const juce::MouseEvent& e) override { const int k = machineAt(e.position); if (k != over) { over = k; setMouseCursor(k >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); } }
    void mouseExit(const juce::MouseEvent&) override { over = -1; }
    void mouseDown(const juce::MouseEvent& e) override { if (const int k = machineAt(e.position); k >= 0 && enter) enter(k); }
    bool keyPressed(const juce::KeyPress& k) override {   // left and right walk along the desk, return goes in
        if (k == juce::KeyPress::leftKey || k == juce::KeyPress::rightKey) { p.choose(juce::jlimit(0, whoCount - 1, p.chosen + (k == juce::KeyPress::rightKey ? 1 : -1))); return true; } if (k == juce::KeyPress::returnKey && enter) { enter(p.chosen); return true; } return false;
    }
    std::array<juce::Rectangle<int>, whoCount> area; int over = -1;
private:
    template <typename F> static juce::Image cached(int i, F&& make) { const auto key = juce::int64(0x74637631726f6f00) + i; auto im = juce::ImageCache::getFromHashCode(key); if (im.isValid()) return im; im = make(); if (im.isValid()) juce::ImageCache::addImageToCache(im, key); return im; }
    static int amount(const juce::Image::BitmapData& m, int x, int y, int k) { const auto c = m.getPixelColour(x, y); return k == navi ? c.getRed() : k == luigi ? c.getGreen() : c.getBlue(); }
    juce::Image light(int k) const {   // the rest of the room steps back a little, and the machine gets a thin warm edge
        const int w = masks.getWidth(), h = masks.getHeight(); if (w == 0) return {}; juce::Image im(juce::Image::ARGB, w, h, true, juce::SoftwareImageType()); juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly); const juce::Image::BitmapData m(masks, juce::Image::BitmapData::readOnly);
        const auto by = (area[size_t(k)].toFloat() * (float(w) / float(tcv::faceW))).getSmallestIntegerContainer().expanded(4);
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) { const int in = by.contains(x, y) ? amount(m, x, y, k) : 0; int near = 0; if (in < 255 && by.contains(x, y)) for (int d = 1; d <= 3; ++d) for (auto q : { juce::Point<int>(d, 0), { -d, 0 }, { 0, d }, { 0, -d }, { d, d }, { -d, -d }, { d, -d }, { -d, d } }) if (juce::isPositiveAndBelow(x + q.x, w) && juce::isPositiveAndBelow(y + q.y, h)) near = juce::jmax(near, amount(m, x + q.x, y + q.y, k) * (4 - d) / 3);
            const float edge = float(near) / 255 * float(255 - in) / 255, dark = .26f * float(255 - in) / 255; o.setPixelColour(x, y, edge > .05f ? juce::Colour(0xffffe2b0).withAlpha(juce::jmax(dark, edge * .9f)) : juce::Colour(0xff120c06).withAlpha(dark)); }
        return juce::NativeImageType().convert(im);
    }
    void little(juce::Graphics& g, int k) const {   // the sound each one is set to, on its own small screen; the one he is playing moves
        const auto& s = room::screens[k]; auto& y = *p.synth[size_t(k)]; const auto c = at(k, s.x, s.y), u = at(k, s.x + 1, s.y) - at(k, s.x - 1, s.y), v = at(k, s.x, s.y + 1) - at(k, s.x, s.y - 1); const juce::AffineTransform t { u.x / 2, v.x / 2, c.x, u.y / 2, v.y / 2, c.y };
        const juce::Colour ink = k == navi ? juce::Colour(0xffffc98a) : k == luigi ? juce::Colour(0xffffcf8a) : juce::Colour(0xffff6a72); juce::Graphics::ScopedSaveState keep(g); g.addTransform(t); const float w = s.w - 14; g.setColour(ink.withAlpha(k == p.chosen ? 1.0f : .72f));
        if (y.loudness() > .0005f) { juce::Path q; for (int i = 0; i < 80; ++i) { const float px = -w + 2 * w * float(i) / 79, py = -s.h * .75f * juce::jlimit(-1.0f, 1.0f, y.waveAt(256 + i * 3) * 1.6f); if (i) q.lineTo(px, py); else q.startNewSubPath(px, py); } g.strokePath(q, juce::PathStrokeType(7)); return; }
        juce::GlyphArrangement a; a.addFittedText(type(56), y.title(), -w, -s.h + 7, 2 * w, 2 * s.h, juce::Justification::centred, 1, .4f); a.draw(g);
    }
    void tag(juce::Graphics& g, int k, float e) const {   // its name, just above it, and what it is set to
        const auto a = area[size_t(k)].toFloat(); const auto t = String(names[k]), s = p.synth[size_t(k)]->title(); const auto f = type(19).withExtraKerningFactor(.24f), f2 = type(12.5f, false); const float w = juce::jmax(juce::GlyphArrangement::getStringWidth(f, t), juce::GlyphArrangement::getStringWidth(f2, s)) + 34; const auto box = juce::Rectangle<float>(w, 50).withCentre({ a.getCentreX(), a.getY() - 34 });
        g.setColour(juce::Colour(0xff14100a).withAlpha(.82f * e)); g.fillRoundedRectangle(box, 11); g.setColour(juce::Colour(0xfffff3dc).withAlpha(e)); g.setFont(f); g.drawText(t, box.withTrimmedBottom(20).translated(2, 3), juce::Justification::centred); g.setColour(juce::Colour(0xffe6c48e).withAlpha(e)); g.setFont(f2); g.drawText(s, box.withTrimmedTop(27).translated(0, -3), juce::Justification::centred);
    }
    void timerCallback() override {
        if (!isShowing()) return; for (int k = 0; k < whoCount; ++k) { auto& e = glow[size_t(k)]; const float to = k == over ? 1.0f : 0.0f; if (std::abs(to - e) > .01f) { e += (to - e) * .35f; if (std::abs(to - e) <= .02f) e = to; repaint(); } }
        for (int k = 0; k < whoCount; ++k) { auto& y = *p.synth[size_t(k)]; const bool on = y.loudness() > .0005f; const auto t = y.title(); if (on || was[size_t(k)] || t != shown[size_t(k)] || (k == p.chosen) != (k == lit)) repaint(area[size_t(k)]); was[size_t(k)] = on; shown[size_t(k)] = t; } lit = p.chosen;
    }
    RoomProcessor& p; juce::Image wide, masks; std::array<juce::Image, whoCount> spot; std::array<float, whoCount> glow {}; std::array<bool, whoCount> was {}; std::array<String, whoCount> shown; int lit = -1;
};

// The walk between the door and a machine: a short run of pictures, unpacked on a helper thread so the first one is up straight away
class Flight final : public juce::Component, private juce::Thread, private juce::Timer {
public:
    Flight() : Thread("TCV1 walk") { setSize(tcv::faceW, tcv::faceH); setInterceptsMouseClicks(true, false); }
    ~Flight() override { stopTimer(); stopThread(4000); }
    std::function<void()> arrived;
    void go(int k, bool in) {
        stopTimer(); stopThread(4000); who = k; inward = in; for (auto& f : frames) f = {}; got = 0; step = -1; fade = 1; fading = false; begun = 0; setAlpha(1); setVisible(true); toFront(false); startThread(); startTimerHz(60);
    }
    void finish() { stopTimer(); setVisible(false); stopThread(4000); for (auto& f : frames) f = {}; }
    bool busy() const { return isVisible() && !fading; }
    void paint(juce::Graphics& g) override { if (step < 0) return; g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.setOpacity(fade); if (frames[size_t(step)].isValid()) g.drawImage(frames[size_t(step)], getLocalBounds().toFloat()); }
    static constexpr int steps = room::flightSteps, room_ = steps > 0 ? steps : 1;
private:
    void run() override { for (int i = 0; i < steps && !threadShouldExit(); ++i) { const int f = inward ? i : steps - 1 - i; frames[size_t(i)] = juce::NativeImageType().convert(picture("fly" + String(flights[who]) + String(f).paddedLeft('0', 2) + "_jpg")); got = i + 1; } if (steps == 0) got = 1; }
    void timerCallback() override {
        const double now = juce::Time::getMillisecondCounterHiRes();
        if (fading) { fade = float(juce::jmax(0.0, 1 - (now - begun) / 170)); if (fade <= 0) finish(); else repaint(); return; }
        if (got == 0) return; if (begun <= 0) begun = now; const int want = juce::jmin(int((now - begun) / 34), steps - 1, int(got) - 1); if (want != step) { step = juce::jmax(0, want); repaint(); }
        if (steps == 0 || (step >= steps - 1 && now - begun > 34.0 * steps)) { if (arrived) arrived(); fading = true; begun = juce::Time::getMillisecondCounterHiRes(); }
    }
    std::array<juce::Image, size_t(room_)> frames; std::atomic<int> got { 0 }; int who = 0, step = -1; bool inward = true, fading = false; double begun = 0; float fade = 1;
};

// Back to the room
struct Door final : juce::Component {
    Door() { setSize(92, 30); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle("Back to the room"); }
    std::function<void()> open;
    void paint(juce::Graphics& g) override { const auto r = getLocalBounds().toFloat().reduced(1); g.setColour(juce::Colour(0xff14100a).withAlpha(isMouseOver() ? .95f : .80f)); g.fillRoundedRectangle(r, 9); const auto c = juce::Colour(0xfffff3dc); g.setColour(c); juce::Path a; a.startNewSubPath(23, 9.5f); a.lineTo(16.5f, 15); a.lineTo(23, 20.5f); g.strokePath(a, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setFont(type(13).withExtraKerningFactor(.12f)); g.drawText("ROOM", juce::Rectangle<float>(30, 0, 58, 30), juce::Justification::centredLeft); }
    void mouseEnter(const juce::MouseEvent&) override { repaint(); } void mouseExit(const juce::MouseEvent&) override { repaint(); } void mouseUp(const juce::MouseEvent& e) override { if (open && getLocalBounds().toFloat().contains(e.position)) open(); }
};

class RoomEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit RoomEditor(RoomProcessor& pr) : AudioProcessorEditor(pr), p(pr), view(pr) {
        stage.setSize(tcv::faceW, tcv::faceH); addAndMakeVisible(stage); stage.addAndMakeVisible(view); stage.addChildComponent(door); stage.addChildComponent(flight); door.setTopLeftPosition(14, 12); view.enter = [this](int k) { enter(k); }; door.open = [this] { leave(); };
        setWantsKeyboardFocus(true); setResizable(true, true); getConstrainer()->setFixedAspectRatio(double(tcv::faceW) / tcv::faceH); setResizeLimits(800, 530, 2560, 1696); setSize(p.width, juce::roundToInt(float(p.width) * tcv::faceH / tcv::faceW)); ready = true; seen = p.version; if (p.inside) show(p.chosen); startTimerHz(10);
    }
    ~RoomEditor() override { flight.finish(); }
    void resized() override { stage.setTransform(juce::AffineTransform::scale(float(getWidth()) / tcv::faceW, float(getHeight()) / tcv::faceH)); if (ready) p.width = getWidth(); }
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff1a1510)); }
    void enter(int k) { if (flight.busy() || here >= 0) return; p.choose(k); view.over = -1; flight.arrived = [this, k] { show(k); }; flight.go(k, true); }
    void leave() { if (flight.busy() || here < 0) return; const int k = here; hush(); flight.arrived = [this] { show(-1); }; flight.go(k, false); }
    void show(int k) {   // the change itself, always hidden behind the last picture of the walk
        if (k >= 0 && !faces[size_t(k)]) { faces[size_t(k)] = p.synth[size_t(k)]->face(); stage.addChildComponent(*faces[size_t(k)]); } here = k; p.inside = k >= 0; for (int i = 0; i < whoCount; ++i) if (auto* f = faces[size_t(i)].get()) f->setVisible(i == k); view.setVisible(k < 0); door.setVisible(k >= 0); door.toFront(false); if (flight.isVisible()) flight.toFront(false);
        if (auto* f = k >= 0 ? faces[size_t(k)].get() : static_cast<juce::Component*>(&view); f->isShowing()) f->grabKeyboardFocus();
    }
    bool keyPressed(const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey && here >= 0) { leave(); return true; } return false; }   // whatever a machine doesn't use itself ends up here
    std::array<std::unique_ptr<juce::Component>, whoCount> faces; int here = -1;
private:
    void hush() { if (auto* f = faces[size_t(here)].get()) if (f->hasKeyboardFocus(true)) grabKeyboardFocus(); }
    void timerCallback() override { if (p.version != seen) { seen = p.version; if (!flight.isVisible()) show(p.inside ? p.chosen.load() : -1); } }   // another song or preset was loaded
    friend struct RoomTest; RoomProcessor& p; juce::Component stage; RoomView view; Door door; Flight flight; bool ready = false; int seen = 0;
};
juce::AudioProcessorEditor* RoomProcessor::createEditor() { return new RoomEditor(*this); }
#ifndef TCV_TEST
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RoomProcessor(); }
#endif
