/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* MATRATZE's panel: two rows of modules as on the approved preview (ARP/SEQ, MODULATION, UTILITIES, OSCILLATORS,
 * MIXER, FILTERS; UTILITIES with LFO 2, ENVELOPE GENERATORS, STEREO DELAY, OUTPUT and the PERFORMANCE module), the
 * header (CABLES, STUDIO VIEW, + SPLITTER, the presets, SAVE, FOLDER, ?), patch cables between the jacks and
 * splitters placed anywhere. STUDIO VIEW puts a fader for everything in the panel's place. Drawn at 1725 x 1240
 * units, scaled to the window; the static parts as one picture made for the screen's pixels, the moving parts on top. */
#pragma once
#include "PluginProcessor.h"
#include "Art.h"
#include "Layout.h"
#include "TipsText.h"
#include "ManualText.h"
#include "SectionZoom.h"
#include "SwtdWelcome.h"
#include "WindowSize.h"
#include "../common/SwtdPicture.h"

namespace mzp {

struct UiResources
{
    UiResources();
    ~UiResources();
    mz_art::Fonts fonts;
    mz_art::Cache cache;
    juce::Image plate, logo, maker;   /* maker: the SWTDR34MZ logo */
};

class Panel;

/* a part on the panel, made from its Layout element */
class Part : public juce::Component
{
public:
    Part(Panel &p, int element);
    const mz_layout::Element &el() const;
    int param = -1;          /* the parameter it moves (-1: none) */
    int jack = -1;           /* a jack's id (-1: not a jack) */
    juce::String label;
    float value() const;
    void setValue(float v);
    void begin();
    void end();
    bool hostMenu(const juce::MouseEvent &e);   /* right-click: the host's menu (MIDI learn ...) */
    virtual bool needsRepaint() { float v = param >= 0 ? value() : 0.0f; bool c = v != shown; shown = v; return c; }
    float density(juce::Graphics &g) const;
    juce::String tipLabel() const;   /* the label with its section (the manual's lines are found by it: "LFO RATE") */
protected:
    Panel &panel;
    int element;
    float shown = -1e9f, startV = 0.0f;
    bool menuClick = false;
};

class Panel : public juce::Component, private juce::Timer
{
public:
    explicit Panel(MzProcessor &p, UiResources &r);
    ~Panel() override;
    void paint(juce::Graphics &) override;
    void paintFace(juce::Graphics &g, float d, juce::Rectangle<float> clip);   /* the static parts, at d pixels a unit */
    void resized() override {}
    std::vector<szoom::Section> zoomSections();
    void showHostMenu(int param);
    void setStudio(bool on);

    /* the cables */
    juce::Point<float> nodePos(int node) const;
    int nodeAt(juce::Point<float> p, int except = -1) const;   /* the jack (or splitter jack) at a point (-1: none) */
    void cableDown(int node, const juce::MouseEvent &e);
    void cableDrag(const juce::MouseEvent &e);
    void cableUp(const juce::MouseEvent &e);
    int dragFrom = -1, dragColour = 0;
    juce::Point<float> dragAt;
    int nextColour = 0;
    void addSplitter();
    void syncHubs();

    MzProcessor &proc;
    UiResources &res;
    szoom::Sharp sharp;
    bool resizing = false;
    static constexpr float W = mz_layout::W, H = mz_layout::H;
    float paraShown = 2.0f;   /* (the PARAPHONY toggle: the last para mode, while POLY is on) */
    std::function<void()> onStudio;
    juce::Component *studio = nullptr;
    juce::Component *header = nullptr;

private:
    void timerCallback() override;
    juce::Image face;
    float faceDensity = 0.0f;
    std::vector<std::unique_ptr<Part>> parts;
    std::vector<std::unique_ptr<juce::Component>> hubComps;
    std::unique_ptr<juce::Component> cableLayer;
    int seenPatch = -1, headerShown = -1;
    void paintElementStatic(juce::Graphics &g, const mz_layout::Element &e, float d, int index);
    void paintPerformanceStatic(juce::Graphics &g, float d);
};

} // namespace mzp

class MzEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MzEditor(MzProcessor &);
    ~MzEditor() override;
    void resized() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0b0b0c)); }
    mzp::Panel &getPanel() { return panel; }
    void setStudio(bool on);
private:
    void timerCallback() override;
    MzProcessor &proc;
    juce::SharedResourcePointer<mzp::UiResources> resources;
    mzp::Panel panel;
    szoom::Driver zoom{ *this, panel, mzp::Panel::W, mzp::Panel::H, mz_art::CYAN, mz_art::TXT, &panel.sharp };
    bool ready = false;
    swtd::Tips tips{ this, "matratze", kTips };
    swtd::ValueEntry values{ this, tips };
    swtd::HelpButton help{ "matratze" };
    std::unique_ptr<welcome::Card> welcomeCard;   /* the first start of a new player (SwtdWelcome.h) */
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MzEditor)
};
