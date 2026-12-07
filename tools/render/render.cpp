/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* The panel as pictures, without a DAW (for checking the look, the README and the manual):
 *   mz_render <out dir> [preset] [scale] [studio]
 * writes panel.png (the whole editor at that scale), sec<i>.png (each section as the section zoom shows it: as large as
 * a 1600 x 1000 window allows) and sections.json (the sections' places in panel.png's pixels, for the manual's crops).
 * TIPALL=1 lists every control's tooltip; TIPAT="#n,0" draws the n-th control's tooltip onto tip.png. */
#include "../../src/PluginEditor.h"
#include <iostream>

static bool writePng(const juce::Image &img, const juce::File &f)
{
    f.deleteFile();
    juce::FileOutputStream os(f);
    juce::PNGImageFormat png;
    return png.writeImageToStream(img, os);
}

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "shots");
    dir.createDirectory();
    int preset = argc > 2 ? juce::String(argv[2]).getIntValue() : 0;
    float scale = argc > 3 ? juce::String(argv[3]).getFloatValue() : 1.0f;
    bool studio = argc > 4 && juce::String(argv[4]) == "studio";
    {
        MzProcessor proc;
        proc.uiScale = 1.0f;
        proc.loadPatch(preset);
        if (studio) proc.studioView = true;
        /* a splitter, as on the preview, with a few cables */
        if (!studio && preset == 0) {
            int h = proc.addHub(1498.0f, 689.0f);   /* right of the name, where new splitters go (not in the envelopes) */
            proc.addCable(J_LFO_WAVE_OUT, mz_hub_node(h, 0), 0);
            proc.addCable(mz_hub_node(h, 3), J_DLY_FB_IN, 3);
            proc.addCable(mz_hub_node(h, 2), J_DLY_MIX_IN, 2);
            proc.addCable(mz_hub_node(h, 1), J_VCA2_CV, 1);
            proc.addCable(J_LFO_SH_OUT, J_CUTOFF2_IN, 4);
            proc.addCable(J_LFO2_TRI_OUT, J_DLY_TIME1_IN, 2);
        }
        MzEditor ed(proc);
        ed.setSize((int)std::lround(mzp::Panel::W * scale), (int)std::lround(mzp::Panel::H * scale));
        auto &panel = ed.getPanel();

        auto img = ed.createComponentSnapshot(ed.getLocalBounds(), true, 1.0f);
        writePng(img, dir.getChildFile("panel.png"));
        std::cout << "wrote panel.png (" << img.getWidth() << " x " << img.getHeight() << ")\n";
        if (!studio) {
            auto secs = panel.zoomSections();
            juce::String json = "[";
            for (size_t i = 0; i < secs.size(); i++) {
                auto r = secs[i].area.getUnion(secs[i].tab).expanded(14.0f);
                float z = juce::jmin(1600.0f / r.getWidth(), 1000.0f / r.getHeight(), 3.0f);
                panel.setTransform({});
                auto si = panel.createComponentSnapshot(r.getSmallestIntegerContainer(), true, z);
                writePng(si, dir.getChildFile("sec" + juce::String((int)i) + ".png"));
                auto a = secs[i].area * scale;
                json << (i ? "," : "") << "{\"x\":" << a.getX() << ",\"y\":" << a.getY() << ",\"w\":" << a.getWidth() << ",\"h\":" << a.getHeight() << "}";
            }
            json << "]";
            dir.getChildFile("sections.json").replaceWithText(json);
            std::cout << "wrote " << secs.size() << " sections\n";
        }
        if (std::getenv("TIPALL") != nullptr) {
            /* every control's tooltip (the finder as the window uses it) */
            juce::TooltipWindow *tw = nullptr;
            for (auto *c : ed.getChildren()) juce::ignoreUnused(c);
            int n = 0;
            std::function<void(juce::Component &)> walk = [&](juce::Component &c) {
                for (auto *ch : c.getChildren()) {
                    if (auto *p = dynamic_cast<mzp::Part *>(ch)) {
                        swtd::Tips t(&ed, "matratze", kTips);
                        juce::ignoreUnused(t);
                        std::cout << "#" << n++ << " " << p->label << (p->param >= 0 ? " [" + juce::String(mz_params[p->param].name) + "]" : juce::String()) << "\n";
                    }
                    walk(*ch);
                }
            };
            walk(panel);
            juce::ignoreUnused(tw);
        }
    }
    return 0;
}
