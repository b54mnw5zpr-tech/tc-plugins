// Saving his own sounds: name it, find it again, update it, never overwrite another one, survive a song reload.
// Build it against the plugin's libraries; run it with HOME pointing at an empty folder.
#include "../src/Plugin.cpp"
#include <cstdio>
static int bad = 0;
#define CHECK(x) do { if (!(x)) { ++bad; std::printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)
struct SaveTest {
    static void picture(juce::Component& c, const juce::String& f) { const auto im = c.createComponentSnapshot(c.getLocalBounds(), true, 2.0f); juce::File(f).deleteFile(); juce::FileOutputStream o { juce::File(f) }; juce::PNGImageFormat().writeImageToStream(im, o); }
    static void run(const char* shots) {
        UmbraProcessor p; p.setCurrentProgram(48); auto set = [&p](int i, float v) { auto* q = p.state.getParameter(idOf(i)); q->setValueNotifyingHost(q->convertTo0to1(v)); };
        UmbraEditor e(p); set(cutoff, 4321); set(fold, .77f); set(patch0 + 7, -.4f); std::array<float, count> want {}; for (int i = 0; i < count; ++i) want[size_t(i)] = p.value(i);
        e.ask(); CHECK(e.naming.isVisible()); CHECK(e.naming.getText() == "My Twin Moons"); e.naming.setText(juce::String::fromUTF8("Night/Bus: caf\xc3\xa9")); if (shots) picture(e, juce::String(shots) + "/save1.png"); e.finish(true); if (shots) picture(e, juce::String(shots) + "/save2.png");
        const auto name = juce::String::fromUTF8("Night/Bus: caf\xc3\xa9"); CHECK(p.mine() == name); CHECK(e.library.size() == 1); CHECK(e.current() == numPresets);
        auto same = [&want](UmbraProcessor& q) { for (int i = 0; i < count; ++i) if (std::abs(q.value(i) - want[size_t(i)]) > 1e-3f * std::max(1.0f, std::abs(want[size_t(i)]))) return false; return true; };
        e.choose(3); CHECK(p.mine().isEmpty()); CHECK(!same(p)); e.choose(numPresets); CHECK(p.mine() == name); CHECK(same(p));   // away and back
        { UmbraProcessor q; UmbraEditor f(q); CHECK(f.library.size() == 1); f.choose(numPresets); CHECK(same(q)); }                    // another copy of the plugin sees it
        { juce::MemoryBlock m; p.getStateInformation(m); UmbraProcessor q; q.setStateInformation(m.getData(), int(m.getSize())); CHECK(q.mine() == name); CHECK(same(q)); }   // song reload
        set(cutoff, 900); CHECK(p.save(name) == name); CHECK(UmbraProcessor::saved().size() == 1); CHECK(std::abs(UmbraProcessor::saved()[0].values[cutoff] - 900) < 1);          // same name updates it
        p.setCurrentProgram(5); CHECK(p.save(name) == name + " 2"); CHECK(UmbraProcessor::saved().size() == 2); CHECK(std::abs(UmbraProcessor::saved()[0].values[cutoff] - 900) < 1);  // never overwrites another
        CHECK(p.save("   ").isEmpty()); CHECK(p.save("..").isNotEmpty()); e.ask(); e.naming.setText("nope"); e.finish(false); CHECK(UmbraProcessor::saved().size() == 3);
        UmbraProcessor::folder().getChildFile("junk.umbra").replaceWithText("not a sound"); CHECK(UmbraProcessor::saved().size() == 3);
    }
};
int main(int n, char** a) { juce::ScopedJuceInitialiser_GUI g; SaveTest::run(n > 1 ? a[1] : nullptr); std::puts(bad ? "SAVE TEST FAILED" : "SAVE TEST PASS"); return bad != 0; }
