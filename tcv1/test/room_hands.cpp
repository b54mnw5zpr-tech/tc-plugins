// Uses the whole of TCV1: the room, walking up to each machine and back, who answers the keys, and what a song remembers. room_hands [picture-folder]
#define TCV_TEST 1
#include "../src/Plugin.cpp"
#include <cstdio>
#include <set>
#include <thread>
static int bad = 0;
#define CHECK(x) do { if (!(x)) { ++bad; std::printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)
struct RoomTest {
    static std::unique_ptr<RoomProcessor> fresh(double rate = 48000, int block = 256) { auto p = std::make_unique<RoomProcessor>(); p->setPlayConfigDetails(0, 2, rate, block); p->prepareToPlay(rate, block); return p; }
    static float run(RoomProcessor& p, float seconds, std::vector<juce::MidiMessage> first = {}) { juce::AudioBuffer<float> a(2, 256); float pk = 0; for (int b = 0; b < juce::jmax(1, int(seconds * 48000) / 256); ++b) { juce::MidiBuffer m; if (b == 0) for (auto& x : first) m.addEvent(x, 0); p.processBlock(a, m); const float q = a.getMagnitude(0, 256); CHECK(std::isfinite(q)); pk = juce::jmax(pk, q); } return pk; }
    static void put(RoomProcessor& p, const char* id, float v) { for (auto* q : p.getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(q); r && r->paramID == id) { r->setValueNotifyingHost(r->convertTo0to1(v)); return; } ++bad; std::printf("no parameter %s\n", id); }
    static float get(RoomProcessor& p, const char* id) { for (auto* q : p.getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(q); r && r->paramID == id) return r->convertFrom0to1(r->getValue()); return -999; }
    static void picture(juce::Component& c, const String& f, float s = 1.5f) { const auto im = c.createComponentSnapshot(c.getLocalBounds(), true, s); juce::File(f).deleteFile(); juce::FileOutputStream o { juce::File(f) }; juce::PNGImageFormat().writeImageToStream(im, o); }
    static juce::MouseEvent ev(juce::Component& c, Pt q) { return { juce::Desktop::getInstance().getMainMouseSource(), q, juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, &c, &c, juce::Time::getCurrentTime(), q, juce::Time::getCurrentTime(), 1, false }; }
    static void wait(int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil(ms); }
    static bool until(const std::function<bool()>& ok, int ms = 6000) { const auto end = juce::Time::getMillisecondCounter() + juce::uint32(ms); while (!ok() && juce::Time::getMillisecondCounter() < end) wait(15); return ok(); }
    static void go(const char* shots) {
        const auto on = [](int n) { return juce::MidiMessage::noteOn(1, n, .8f); }; const auto off = [](int n) { return juce::MidiMessage::noteOff(1, n); };
        { auto p = fresh(); std::set<String> ids, said; for (auto* q : p->getParameters()) { auto* r = dynamic_cast<juce::RangedAudioParameter*>(q); CHECK(r); CHECK(ids.insert(r->paramID).second); CHECK(said.insert(r->getName(100)).second); } std::printf("%d controls for the song to automate\n", int(ids.size())); }
        // each one answers alone; the one left behind rings out and never sticks
        for (int k = 0; k < whoCount; ++k) { auto p = fresh(); p->choose(k); CHECK(run(*p, .4f, { on(48) }) > .02f); for (int j = 0; j < whoCount; ++j) CHECK((p->synth[size_t(j)]->loudness() > .001f) == (j == k)); const int other = (k + 1) % whoCount; p->choose(other); run(*p, 25); CHECK(run(*p, .1f) < 1e-3f); CHECK(p->synth[size_t(k)]->resting()); run(*p, .1f, { off(48) }); CHECK(run(*p, .3f, { on(50) }) > .02f); CHECK(p->synth[size_t(k)]->loudness() < .001f); run(*p, .1f, { off(50) }); }
        { auto p = fresh(); for (int i = 0; i < 40; ++i) { p->choose(i % 3); run(*p, .02f, { on(40 + i), juce::MidiMessage::pitchWheel(1, 16000) }); } for (int n = 0; n < 128; ++n) run(*p, .006f, { off(n) }); run(*p, 25); CHECK(run(*p, .1f) < 1e-3f); }   // hopping between them mid-chord leaves nothing hanging
        // a song remembers all three, who was playing, and whether he was up close
        { auto p = fresh(); put(*p, "lui_cutoff", 777); put(*p, "dax_reso", .61f); put(*p, "navi_cutoff", 2222); p->choose(daxter); p->inside = true; p->width = 1111; juce::MemoryBlock m; p->getStateInformation(m); auto q = fresh(); q->setStateInformation(m.getData(), int(m.getSize())); CHECK(std::abs(get(*q, "lui_cutoff") - 777) < 3); CHECK(std::abs(get(*q, "dax_reso") - .61f) < .01f); CHECK(std::abs(get(*q, "navi_cutoff") - 2222) < 9); CHECK(q->chosen == daxter && q->inside && q->width == 1111); q->setStateInformation("junk", 4); CHECK(q->chosen == daxter); for (int k = 0; k < whoCount; ++k) CHECK(q->synth[size_t(k)]->title() == p->synth[size_t(k)]->title()); }
        { auto p = fresh(44100, 64); juce::AudioBuffer<float> big(2, 5000); juce::MidiBuffer m; m.addEvent(on(50), 10); p->processBlock(big, m); p->choose(navi); m.clear(); p->processBlock(big, m); juce::AudioBuffer<float> none(2, 0); p->choose(daxter); p->processBlock(none, m); p->processBlock(big, m); CHECK(std::isfinite(big.getMagnitude(0, 5000))); }   // pieces bigger than promised, and empty ones
        // the room
        auto p = fresh(); { std::unique_ptr<juce::AudioProcessorEditor> e(p->createEditor()); auto& r = dynamic_cast<RoomEditor&>(*e); r.addToDesktop(0); r.setVisible(true); wait(200); if (shots) picture(r, String(shots) + "/room.png", 1.5f);
        for (int k = 0; k < whoCount; ++k) {
            const auto a = r.view.area[size_t(k)]; CHECK(!a.isEmpty()); const auto c = a.getCentre().toFloat(); CHECK(r.view.machineAt(c) == k); r.view.mouseMove(ev(r.view, c)); CHECK(r.view.over == k); if (shots) { for (int i = 0; i < 25; ++i) { r.view.over = k; wait(16); } picture(r, String(shots) + "/room-hover-" + tags[k] + ".png", 1.5f); }
            r.view.mouseDown(ev(r.view, c)); CHECK(p->chosen == k); wait(150); if (shots && k == luigi) picture(r, String(shots) + "/walk.png", 1); CHECK(until([&] { return r.here == k && !r.flight.isVisible(); })); CHECK(r.faces[size_t(k)] && r.faces[size_t(k)]->isVisible()); CHECK(!r.view.isVisible()); CHECK(p->inside); if (shots) picture(r, String(shots) + "/close-" + tags[k] + ".png", 1.5f);
            CHECK(run(*p, .2f, { on(55) }) > .02f); run(*p, .1f, { off(55) }); if (k == daxter) r.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)); else r.door.mouseUp(ev(r.door, { 20, 15 })); CHECK(until([&] { return r.here < 0 && !r.flight.isVisible(); })); CHECK(r.view.isVisible()); CHECK(!p->inside); CHECK(!r.door.isVisible());
        }
        CHECK(r.view.machineAt({ 20, 20 }) == -1); r.view.mouseDown(ev(r.view, { 20, 20 })); CHECK(!r.flight.isVisible());
        r.enter(luigi); r.enter(navi); r.leave(); CHECK(until([&] { return r.here == luigi && !r.flight.isVisible(); }));   // impatient clicks
        { juce::MemoryBlock m; auto q = fresh(); q->choose(navi); q->inside = true; q->getStateInformation(m); p->setStateInformation(m.getData(), int(m.getSize())); CHECK(until([&] { return r.here == navi; })); }   // a preset loaded while the window is open
        for (int w : { 800, 1280, 2000 }) { r.setSize(w, w * 848 / 1280); wait(20); CHECK(p->width == r.getWidth()); } r.leave(); wait(60); }   // and closed in the middle of the walk
        { std::unique_ptr<juce::AudioProcessorEditor> e(p->createEditor()); e->setVisible(true); wait(50); } for (int i = 0; i < 6; ++i) { std::unique_ptr<juce::AudioProcessorEditor> e(p->createEditor()); auto& r = dynamic_cast<RoomEditor&>(*e); r.enter(i % 3); wait(i * 40); }
        // hands everywhere while it plays
        std::atomic<bool> going { true }; std::atomic<int> wrong { 0 }; std::thread t([&] { juce::AudioBuffer<float> a(2, 128); juce::Random q(5); while (going) { juce::MidiBuffer m; if (q.nextInt(20) == 0) m.addEvent(juce::MidiMessage::noteOn(1, 36 + q.nextInt(48), .7f), 0); if (q.nextInt(12) == 0) m.addEvent(juce::MidiMessage::allNotesOff(1), 0); p->processBlock(a, m); if (!std::isfinite(a.getMagnitude(0, 128))) ++wrong; } });
        { std::unique_ptr<juce::AudioProcessorEditor> e(p->createEditor()); auto& r = dynamic_cast<RoomEditor&>(*e); juce::Random q(3); auto all = p->getParameters(); const auto end = juce::Time::getMillisecondCounter() + 8000; while (juce::Time::getMillisecondCounter() < end) { const int k = q.nextInt(9); if (k < 5) all[q.nextInt(all.size())]->setValueNotifyingHost(q.nextFloat()); if (k == 5) p->choose(q.nextInt(3)); if (k == 6) { if (r.here < 0) r.enter(q.nextInt(3)); else r.leave(); } if (k == 7) { juce::MemoryBlock m; p->getStateInformation(m); } wait(3); } } going = false; t.join(); CHECK(wrong == 0);
    }
};
#include <dlfcn.h>
#if JUCE_LINUX
static void prepareScreen() {   // a bare test screen has no window manager, so the names JUCE's menus look up are made here first
    if (auto* x = dlopen("libX11.so.6", RTLD_NOW)) { using Open = void* (*)(const char*); using Atom_ = unsigned long (*)(void*, const char*, int); auto* o = reinterpret_cast<Open>(dlsym(x, "XOpenDisplay")); auto* a = reinterpret_cast<Atom_>(dlsym(x, "XInternAtom")); if (auto* d = o(nullptr)) for (const char* n : { "WM_CHANGE_STATE", "WM_DELETE_WINDOW", "WM_PROTOCOLS", "WM_STATE", "WM_TAKE_FOCUS", "XdndActionCopy", "XdndAware", "XdndDrop", "XdndEnter", "XdndLeave", "XdndPosition", "XdndStatus", "_KDE_NET_WM_WINDOW_TYPE_OVERRIDE", "_MOTIF_WM_HINTS", "_NET_ACTIVE_WINDOW", "_NET_FRAME_EXTENTS", "_NET_WM_ACTION_CLOSE", "_NET_WM_ACTION_FULLSCREEN", "_NET_WM_ACTION_MINIMIZE", "_NET_WM_ACTION_RESIZE", "_NET_WM_ALLOWED_ACTIONS", "_NET_WM_ICON", "_NET_WM_MOVERESIZE", "_NET_WM_PID", "_NET_WM_PING", "_NET_WM_STATE", "_NET_WM_STATE_ABOVE", "_NET_WM_STATE_FULLSCREEN", "_NET_WM_STATE_HIDDEN", "_NET_WM_STATE_MAXIMIZED_HORZ", "_NET_WM_STATE_MAXIMIZED_VERT", "_NET_WM_STATE_SKIP_TASKBAR", "_NET_WM_USER_TIME", "_NET_WM_WINDOW_TYPE", "_NET_WM_WINDOW_TYPE_COMBO", "_NET_WM_WINDOW_TYPE_NORMAL", "_NET_WORKAREA", "_WIN_HINTS", "_XEMBED", "_XEMBED_INFO", "_XSETTINGS_SETTINGS" }) a(d, n, 0); }
}
#else
static void prepareScreen() {}
#endif
int main(int argc, char** argv) { prepareScreen(); juce::ScopedJuceInitialiser_GUI gui; RoomTest::go(argc > 1 ? argv[1] : nullptr); std::printf("%s\n", bad ? "PROBLEMS" : "ALL PASS"); return bad != 0; }
