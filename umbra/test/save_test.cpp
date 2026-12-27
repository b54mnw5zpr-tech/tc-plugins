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
    static void drag(PatchBay& b, juce::Point<float> from, juce::Point<float> to) {
        auto ev = [&](juce::Point<float> q, bool moved) { return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), q, juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, &b, &b, juce::Time::getCurrentTime(), from, juce::Time::getCurrentTime(), 1, moved); };
        b.mouseDown(ev(from, false)); b.mouseDrag(ev(from + (to - from) * 0.5f, true)); b.mouseDrag(ev(to, true)); b.mouseUp(ev(to, true));
    }
    static void patching(const char* shots) {
        UmbraProcessor p; p.setCurrentProgram(48); UmbraEditor e(p); auto& b = e.bay; for (int i = patch0; i < count; ++i) b.set(i, 0);
        auto plugs = [&p] { int n = 0; for (int i = patch0; i < count; ++i) n += std::abs(p.value(i)) > .004f; return n; }; const juce::Point<float> nowhere { 460, 690 };
        drag(b, b.from(0), b.to(0)); CHECK(plugs() == 1); CHECK(p.value(cable(0, 0)) > .3f); b.set(cable(0, 0), .6f);
        drag(b, b.to(0), b.to(7)); CHECK(plugs() == 1); CHECK(std::abs(p.value(cable(0, 7)) - .6f) < 1e-3f);                      // move the plug: same amount, new place
        drag(b, b.to(7), nowhere); CHECK(plugs() == 0);                                                                         // pull it off
        CHECK(p.undo()); CHECK(plugs() == 1); CHECK(std::abs(p.value(cable(0, 7)) - .6f) < 1e-3f);                                // undo puts it back
        const auto vine = PatchBay::hang(b.from(0), b.to(7)); const auto nearSource = vine.getPointAlongPath(vine.getLength() * .12f); drag(b, nearSource, b.from(5)); CHECK(plugs() == 1); CHECK(p.value(cable(5, 7)) > .5f);   // swap the source end
        drag(b, b.to(7), b.to(7) + juce::Point<float>(2, 1)); CHECK(plugs() == 1); drag(b, b.from(3), nowhere); CHECK(plugs() == 1);   // a click, or a cable dropped nowhere, changes nothing
        for (int k = 0; k < 8; ++k) { b.set(cable(k, (k * 3) % 8), .5f); } if (shots) picture(e, juce::String(shots) + "/patched.png");
        for (int i = patch0; i < count; ++i) b.set(i, 0); for (int s = 0; s < 8; ++s) for (int d = 0; d < 8; ++d) { drag(b, b.from(s), b.to(d)); CHECK(plugs() == 1); drag(b, b.to(d), nowhere); CHECK(plugs() == 0); }
        e.choose(10); const float before = p.value(cutoff); p.remember(); auto* q = p.state.getParameter("cutoff"); q->setValueNotifyingHost(.99f); CHECK(p.undo()); CHECK(std::abs(p.value(cutoff) - before) < 1);
        CHECK(e.keyPressed(juce::KeyPress(juce::KeyPress::rightKey))); CHECK(p.getCurrentProgram() == 11); e.keyPressed(juce::KeyPress(juce::KeyPress::leftKey)); e.keyPressed(juce::KeyPress(juce::KeyPress::leftKey)); CHECK(p.getCurrentProgram() == 9);
        CHECK(!e.keyPressed(juce::KeyPress('a'))); CHECK(!e.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey))); CHECK(p.undo()); CHECK(p.getCurrentProgram() == 10);
        e.choose(0); e.step(-1); CHECK(e.current() == numPresets + int(e.library.size()) - 1);
        // a song saved by the first version, which had only 20 cables, opens the same
        p.setCurrentProgram(48); juce::MemoryBlock m; p.getStateInformation(m); auto x = juce::AudioProcessor::getXmlFromBinary(m.getData(), int(m.getSize())); int cut = 0;
        for (auto* c = x->getFirstChildElement(); c != nullptr;) { auto* n = c->getNextElement(); for (int i = patch0 + 20; i < count; ++i) if (c->getStringAttribute("id") == idOf(i)) { x->removeChildElement(c, true); ++cut; break; } c = n; }
        CHECK(cut == 44); juce::AudioProcessor::copyXmlToBinary(*x, m); UmbraProcessor o; for (int i = patch0; i < count; ++i) o.state.getParameter(idOf(i))->setValueNotifyingHost(.9f); o.setStateInformation(m.getData(), int(m.getSize())); for (int i = 0; i < count; ++i) CHECK(std::abs(o.value(i) - p.value(i)) < 1e-2f * std::max(1.0f, std::abs(p.value(i))));
    }
};
int main(int n, char** a) { juce::ScopedJuceInitialiser_GUI g; SaveTest::run(n > 1 ? a[1] : nullptr); SaveTest::patching(n > 1 ? a[1] : nullptr); std::puts(bad ? "SAVE TEST FAILED" : "SAVE TEST PASS"); return bad != 0; }
