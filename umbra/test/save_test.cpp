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
        e.ask(); CHECK(e.naming.isVisible()); CHECK(e.naming.getText() == "My Neon Smoke"); e.naming.setText(juce::String::fromUTF8("Night/Bus: caf\xc3\xa9")); if (shots) picture(e, juce::String(shots) + "/save1.png"); e.finish(true); if (shots) picture(e, juce::String(shots) + "/save2.png");
        const auto name = juce::String::fromUTF8("Night/Bus: caf\xc3\xa9"); CHECK(p.mine() == name); CHECK(e.library.size() == 1); CHECK(e.current() == numPresets);
        auto same = [&want](UmbraProcessor& q) { for (int i = 0; i < count; ++i) if (std::abs(q.value(i) - want[size_t(i)]) > 1e-3f * std::max(1.0f, std::abs(want[size_t(i)]))) return false; return true; };
        e.choose(3); CHECK(p.mine().isEmpty()); CHECK(!same(p)); e.choose(numPresets); CHECK(p.mine() == name); CHECK(same(p));   // away and back
        { UmbraProcessor q; UmbraEditor f(q); CHECK(f.library.size() == 1); f.choose(numPresets); CHECK(same(q)); }                    // another copy of the plugin sees it
        { juce::MemoryBlock m; p.getStateInformation(m); UmbraProcessor q; q.setStateInformation(m.getData(), int(m.getSize())); CHECK(q.mine() == name); CHECK(same(q)); }   // song reload
        set(cutoff, 900); CHECK(p.save(name, true) == name); CHECK(UmbraProcessor::saved().size() == 1); CHECK(std::abs(UmbraProcessor::saved()[0].values[cutoff] - 900) < 1);          // replacing on purpose
        p.setCurrentProgram(5); CHECK(p.save(name, false) == name + " 2"); CHECK(UmbraProcessor::saved().size() == 2); CHECK(std::abs(UmbraProcessor::saved()[0].values[cutoff] - 900) < 1);  // never overwrites another
        CHECK(p.save("   ", false).isEmpty()); CHECK(p.save("..", false).isNotEmpty()); e.ask(); e.naming.setText("nope"); e.finish(false); CHECK(UmbraProcessor::saved().size() == 3);
        UmbraProcessor::folder().getChildFile("junk.umbra").replaceWithText("not a sound"); CHECK(UmbraProcessor::saved().size() == 3);
        // through the panel: same name asks first, and each answer does what it says
        auto cut = [](const juce::String& n) { for (auto& s : UmbraProcessor::saved()) if (s.name == n) return s.values[cutoff]; return -1.0f; };
        p.setCurrentProgram(7); set(cutoff, 500); e.ask(); e.naming.setText("Keeper"); e.finish(true); CHECK(!e.question.isVisible()); CHECK(p.mine() == "Keeper"); CHECK(UmbraProcessor::saved().size() == 4);
        set(cutoff, 600); e.ask(); CHECK(e.naming.getText() == "Keeper"); e.finish(true); CHECK(e.question.isVisible()); CHECK(std::abs(cut("Keeper") - 500) < 1); if (shots) picture(e, juce::String(shots) + "/ask.png"); e.question.cancel.onClick(); CHECK(!e.question.isVisible()); CHECK(std::abs(cut("Keeper") - 500) < 1);
        e.ask(); e.naming.setText("keeper"); e.finish(true); CHECK(e.question.isVisible()); e.question.second.onClick(); CHECK(p.mine() == "keeper 2"); CHECK(std::abs(cut("Keeper") - 500) < 1); CHECK(std::abs(cut("keeper 2") - 600) < 1);
        set(cutoff, 700); e.ask(); e.finish(true); e.question.replace.onClick(); CHECK(std::abs(cut("keeper 2") - 700) < 1); CHECK(UmbraProcessor::saved().size() == 5);
        set(cutoff, 800); e.askRename(); CHECK(e.naming.getText() == "keeper 2"); e.naming.setText("Keeper"); e.finish(true); CHECK(e.naming.isVisible()); CHECK(cut("keeper 2") > 0);                      // name in use: nothing happens yet
        e.naming.setText("Moon Dust"); e.finish(true); CHECK(!e.naming.isVisible()); CHECK(p.mine() == "Moon Dust"); CHECK(std::abs(cut("Moon Dust") - 700) < 1); CHECK(cut("keeper 2") < 0); CHECK(UmbraProcessor::saved().size() == 5);
        e.askRename(); e.naming.setText("MOON DUST"); e.finish(true); CHECK(p.mine() == "MOON DUST"); e.askRename(); e.naming.setText("x"); e.finish(false); CHECK(p.mine() == "MOON DUST"); CHECK(e.current() >= numPresets);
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
        auto twice = [&b](juce::Point<float> q) { const auto now = juce::Time::getCurrentTime(); const juce::MouseEvent ev(juce::Desktop::getInstance().getMainMouseSource(), q, juce::ModifierKeys::leftButtonModifier, 1, 0, 0, 0, 0, &b, &b, now, q, now, 2, false); b.mouseDown(ev); b.mouseUp(ev); b.mouseDown(ev); b.mouseDoubleClick(ev); b.mouseUp(ev); };
        for (int i = patch0; i < count; ++i) b.set(i, 0);
        for (int where = 0; where < 4; ++where) { b.set(cable(0, 0), .5f); b.set(cable(3, 6), .5f); const auto v = PatchBay::hang(b.from(0), b.to(0)); twice(where == 0 ? b.to(0) : where == 1 ? b.from(0) : where == 2 ? PatchBay::spot(cable(0, 0)) : v.getPointAlongPath(v.getLength() * .8f)); CHECK(plugs() == 1); CHECK(p.value(cable(3, 6)) > .4f); CHECK(p.undo()); CHECK(plugs() == 2); }
        b.set(cable(1, 0), .5f); twice(b.to(0)); CHECK(plugs() == 2); twice(b.to(0)); CHECK(plugs() == 1); twice(b.to(0)); CHECK(plugs() == 1); b.set(cable(3, 6), 0);   // shared jack: one at a time, and an empty one is safe
        for (int k = 0; k < 8; ++k) { b.set(cable(k, (k * 3) % 8), .5f); } if (shots) picture(e, juce::String(shots) + "/patched.png");
        for (int i = patch0; i < count; ++i) b.set(i, 0); for (int s = 0; s < 8; ++s) for (int d = 0; d < 8; ++d) { drag(b, b.from(s), b.to(d)); CHECK(plugs() == 1); drag(b, b.to(d), nowhere); CHECK(plugs() == 0); }
        e.choose(10); const float before = p.value(cutoff); p.remember(); auto* q = p.state.getParameter("cutoff"); q->setValueNotifyingHost(.99f); CHECK(p.undo()); CHECK(std::abs(p.value(cutoff) - before) < 1);
        CHECK(e.keyPressed(juce::KeyPress(juce::KeyPress::rightKey))); CHECK(p.getCurrentProgram() == 11); e.keyPressed(juce::KeyPress(juce::KeyPress::leftKey)); e.keyPressed(juce::KeyPress(juce::KeyPress::leftKey)); CHECK(p.getCurrentProgram() == 9);
        CHECK(!e.keyPressed(juce::KeyPress('a'))); CHECK(!e.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey))); CHECK(p.undo()); CHECK(p.getCurrentProgram() == 10);
        e.choose(0); e.step(-1); CHECK(e.current() == numPresets + int(e.library.size()) - 1);
        {   // Shuffle: unnamed until saved, undo brings the old sound back, and a song remembers it
            e.choose(10); const float was = p.value(cutoff); e.shuffleButton.onClick(); CHECK(p.mine() == UmbraProcessor::unnamed); CHECK(e.current() == 10); const float one = p.value(cutoff); if (shots) picture(e, juce::String(shots) + "/shuffle.png");
            juce::MemoryBlock d; p.getStateInformation(d); UmbraProcessor o; o.setStateInformation(d.getData(), int(d.getSize())); CHECK(o.mine() == UmbraProcessor::unnamed); CHECK(std::abs(o.value(cutoff) - one) < 1);
            e.shuffleButton.onClick(); CHECK(p.undo()); CHECK(std::abs(p.value(cutoff) - one) < 1); CHECK(p.undo()); CHECK(std::abs(p.value(cutoff) - was) < 1); CHECK(p.mine().isEmpty());
            e.shuffleButton.onClick(); e.ask(); CHECK(e.naming.getText().isEmpty()); e.finish(true); CHECK(e.naming.isVisible()); e.naming.setText("Untitled"); e.finish(true); CHECK(p.mine() == "Untitled"); CHECK(e.current() >= numPresets); e.shuffleButton.onClick(); CHECK(e.current() < numPresets); e.step(1); CHECK(p.mine() != UmbraProcessor::unnamed);
        }
        {   // a song made with a factory sound that has since been replaced keeps its sound and its name
            p.setCurrentProgram(20); juce::MemoryBlock d; p.getStateInformation(d); auto y = juce::AudioProcessor::getXmlFromBinary(d.getData(), int(d.getSize())); y->setAttribute("preset", "Broken Satellite"); juce::AudioProcessor::copyXmlToBinary(*y, d);
            UmbraProcessor o; o.setStateInformation(d.getData(), int(d.getSize())); CHECK(o.mine() == "Broken Satellite"); CHECK(std::abs(o.value(cutoff) - p.value(cutoff)) < 1);
        }
        {   // the sun: quiet when nothing is played, charges up while notes are held, never past its limit, cools down after
            UmbraProcessor o; o.prepareToPlay(48000, 512); juce::AudioBuffer<float> b(2, 512); juce::MidiBuffer m; o.processBlock(b, m); CHECK(!o.holding()); m.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0); o.processBlock(b, m); CHECK(o.holding()); m.clear(); o.processBlock(b, m); CHECK(o.holding());
            m.addEvent(juce::MidiMessage::noteOff(1, 60), 0); o.processBlock(b, m); juce::Thread::sleep(300); CHECK(!o.holding());
            float was = e.power = 0; for (int k = 0; k < 24 * 20; ++k) { e.charge(1 / 24.0, true); CHECK(e.power >= was && e.power <= 1); was = e.power; if (k == 24) CHECK(was < 0.4f); } CHECK(was > 0.95f); for (int k = 0; k < 24 * 5; ++k) e.charge(1 / 24.0, false); CHECK(e.power < 0.02f);
        }
        {   // the vines: still at first, drop in and bounce when a sound changes, stay inside the window, then settle and stop
            UmbraProcessor o; UmbraEditor f(o); auto& v = f.bay; for (int i = patch0; i < count; ++i) v.set(i, 0); v.set(cable(0, 0), .5f); CHECK(!v.sway(0.02f)); v.set(cable(1, 7), .4f); CHECK(v.sway(0.001f));
            auto lowest = [](const juce::Path& q) { float y = 0; const float l = q.getLength(); for (int k = 0; k <= 40; ++k) y = std::max(y, q.getPointAlongPath(l * float(k) / 40).y); return y; };
            const auto w = size_t(cable(1, 7) - patch0); float low = 0, high = 0; int n = 0; while (v.sway(1 / 60.0f) && ++n < 600) { low = std::max(low, v.swing[w].at.y); high = std::min(high, v.swing[w].at.y); CHECK(lowest(v.vine(cable(1, 7))) < 710); } CHECK(low > 3); CHECK(low < 16); CHECK(high >= -16.1f); CHECK(n > 30 && n < 300);
            v.pulling = 0; v.mouse = PatchBay::from(0); v.sway(0.02f); float lag = 0; for (int k = 0; k < 40; ++k) { v.mouse += juce::Point<float>(15, k % 2 ? 9.0f : -9.0f); v.sway(1 / 60.0f); CHECK(lowest(v.vine(count)) < 715); lag = std::min(lag, v.swing.back().at.x); } CHECK(lag < -5); v.pulling = -1; CHECK(std::isfinite(v.swing[w].at.y)); v.sway(0.02f); CHECK(!v.swing.back().on);
        }
        // a song saved by the first version, which had only 20 cables, opens the same
        p.setCurrentProgram(49); juce::MemoryBlock m; p.getStateInformation(m); auto x = juce::AudioProcessor::getXmlFromBinary(m.getData(), int(m.getSize())); int cut = 0;
        for (auto* c = x->getFirstChildElement(); c != nullptr;) { auto* n = c->getNextElement(); for (int i = patch0 + 20; i < count; ++i) if (c->getStringAttribute("id") == idOf(i)) { x->removeChildElement(c, true); ++cut; break; } c = n; }
        CHECK(cut == 44); juce::AudioProcessor::copyXmlToBinary(*x, m); UmbraProcessor o; for (int i = patch0; i < count; ++i) o.state.getParameter(idOf(i))->setValueNotifyingHost(.9f); o.setStateInformation(m.getData(), int(m.getSize())); for (int i = 0; i < count; ++i) CHECK(std::abs(o.value(i) - p.value(i)) < 1e-2f * std::max(1.0f, std::abs(p.value(i))));
    }
};
int main(int n, char** a) { juce::ScopedJuceInitialiser_GUI g; SaveTest::run(n > 1 ? a[1] : nullptr); SaveTest::patching(n > 1 ? a[1] : nullptr); std::puts(bad ? "SAVE TEST FAILED" : "SAVE TEST PASS"); return bad != 0; }
