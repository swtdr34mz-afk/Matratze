/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* The window and the patch kept: the editor's size goes with the project and is the start for a new instance; a new
 * instance without a project and without a size used before opens filling ~90 % of the screen; the cables, the
 * splitters and the sequences come back with the project; a preset brings its cables; nothing overlaps on the panel.
 *   mz_ui_test */
#include "../../src/PluginEditor.h"
#include <cstdio>

static int fails = 0;
static void check(bool ok, const char *what) { std::printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const int W = (int)mzp::Panel::W, H = (int)mzp::Panel::H;
    winsize::file("MATRATZE").deleteFile();
    {
        MzProcessor proc;
        MzEditor ed(proc);
        bool fills = true;
        if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) {
            float want = juce::jmin(1.0f, (float)d->userArea.getWidth() * 0.7f / W, (float)d->userArea.getHeight() * 0.7f / H);
            fills = std::abs((float)ed.getWidth() - juce::jmax(0.35f, want) * W) < 3.0f;
        }
        check(fills, "the very first window: a comfortable size (at most 100 % and 70 % of the screen; FL Studio: not too big)");
    }
    winsize::remember("MATRATZE", 3.9);
    {
        MzProcessor proc;
        MzEditor ed(proc);
        bool onScreen = true;
        if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            onScreen = ed.getWidth() <= d->userArea.getWidth() && ed.getHeight() <= d->userArea.getHeight();
        check(onScreen, "a saved size larger than the screen: opens no larger than the screen");
    }
    winsize::file("MATRATZE").deleteFile();
    juce::MemoryBlock state;
    {
        MzProcessor proc;
        { MzEditor ed(proc); ed.setSize(W, H); }
        { MzEditor ed(proc); check(ed.getWidth() == W, "opened again: the size it was left at (100 %)"); }
        { MzEditor ed(proc); ed.setSize(W * 6 / 10, H * 6 / 10); }
        int h = proc.addHub(600.0f, 1000.0f);
        proc.addCable(J_LFO_WAVE_OUT, mz_hub_node(h, 0), 1);
        proc.addCable(mz_hub_node(h, 1), J_CUTOFF1_IN, 1);
        proc.toggleHub(h);   /* switched off: kept so in the project */
        proc.getStateInformation(state);
    }
    {
        MzProcessor proc;
        proc.setStateInformation(state.getData(), (int)state.getSize());
        MzEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 6 / 10) <= 2, "a project loaded: its size (60 %)");
        check(proc.hubs.size() == 1 && proc.cables.size() == 2, "a project loaded: its splitter and cables");
        check(proc.hubs.size() == 1 && !proc.hubs[0].on, "a project loaded: its splitter still switched off");
        ed.setSize(W * 9 / 10, H * 9 / 10);
    }
    {
        MzProcessor proc;
        MzEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 9 / 10) <= 2, "a new instance: the size last used (90 %)");
        proc.applyPresetText(mz_legacy[7].text);
        check(proc.cables.size() == 3, "RING DER NACHT (Legacy): the preset brings its three cables");
        proc.loadPatch(0);
        check(proc.cables.empty(), "INIT PATCH: no cables");
        /* the parts: none overlapping another (the jacks' and knobs' hit areas) */
        auto &panel = ed.getPanel();
        std::vector<std::pair<juce::Rectangle<float>, juce::String>> boxes;
        for (auto *c : panel.getChildren())
            if (auto *p = dynamic_cast<mzp::Part *>(c)) {
                auto b = p->getBounds().toFloat();
                if (p->jack >= 0) b = b.reduced(b.getWidth() * 0.25f);
                else if (dynamic_cast<juce::Component *>(p) && p->getTitle().isNotEmpty()) b = b.reduced(b.getWidth() * 0.18f, b.getHeight() * 0.18f);
                boxes.push_back({ b, p->label });
            }
        int over = 0;
        for (size_t i = 0; i < boxes.size(); i++)
            for (size_t j = i + 1; j < boxes.size(); j++)
                if (boxes[i].first.intersects(boxes[j].first)) {
                    auto a = boxes[i].first.getIntersection(boxes[j].first);
                    if (a.getWidth() * a.getHeight() > 40.0f) {
                        std::printf("    overlap: %s / %s\n", boxes[i].second.toRawUTF8(), boxes[j].second.toRawUTF8());
                        over++;
                    }
                }
        check(over == 0, "the panel's parts: none in another's place");
    }
    std::printf("\n%s (%d failed)\n", fails ? "FAILED" : "all passed", fails);
    return fails ? 1 : 0;
}
