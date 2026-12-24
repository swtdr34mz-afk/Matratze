/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
/* MATRATZE as a plugin (VST3, AU on the Mac, LV2 on Linux) and a standalone app: the engine (dsp/matratze.h), its
 * parameters for the host (automation, MIDI learn through the host, saved with the project), the patch (cables and
 * splitters, saved with the project and in the presets), the sequences, the factory sounds and the user's own. */
#pragma once
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include <vector>
#include "../common/SwtdGlide.h"
#include "matratze.h"
#include "SwtdMidiLearn.h"

class MzProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    std::shared_ptr<void> uiKeep;   /* (the editor's drawn parts, see createEditor) */
private:
public:
    swtd::MidiLearn midiLearn;                   /* the plugin's own MIDI learn (saved with the project) */
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    void applyPresetText(const char *text);   /* (public for the window's test: a Legacy sound with cables) */
    MzProcessor();
    ~MzProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MATRATZE"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    /* the host sees the factory sounds; the panel's list has the user's too */
    int getNumPrograms() override { return mz_npresets; }
    int getCurrentProgram() override { return program < mz_npresets ? program : hostProgram; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}
    int numPatches() const { return mz_npresets + (int)userPresets.size(); }
    int currentPatch() const { return program; }
    void loadPatch(int index);

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    /* the user's own sounds: Documents/MATRATZE/Presets/<NAME>.mzp (the state as XML) */
    struct UserPreset { juce::String name; juce::File file; };
    std::vector<UserPreset> userPresets;
    static juce::File userFolder();
    static juce::File presetFolder();
    void loadUserPresets();
    void keepLegacyBank();
    int savePreset(const juce::String &name);

    /* the parameters */
    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter *param(int i) const { return params[(size_t)i]; }
    float value(int i) const { auto *p = params[(size_t)i]; return p->convertFrom0to1(p->getValue()); }
    void setValue(int i, float v);
    int paramIndex(const juce::String &id) const { return mz_param_find(id.toRawUTF8()); }

    /* the patch: cables between nodes (jacks, splitters' jacks) and the splitters' places on the panel */
    struct Cable { int a, b, colour; };
    struct Hub { int id; float x, y; bool on = true; };   /* on: its button (7.12.) - off, nothing passes */
    std::vector<Cable> cables;          /* (message thread) */
    std::vector<Hub> hubs;
    std::atomic<int> patchVersion{ 0 }; /* (changes: the panel repaints) */
    void patchChanged();                /* after a change: the engine gets it */
    void addCable(int a, int b, int colour);
    void removeCablesAt(int node);
    int addHub(float x, float y);       /* -1: no room */
    void removeHub(int id);
    void toggleHub(int id);             /* a splitter's on/off button */

    /* the panel's view (saved with the project) */
    std::atomic<float> uiScale{ -1.0f };
    std::atomic<bool> cablesShown{ true }, studioView{ false };

    /* momentary actions from the panel, done in the audio thread */
    std::atomic<int> tapRequest{ 0 }, restRequest{ 0 }, tieRequest{ 0 }, ratchetRequest{ 0 }, panicRequest{ 0 };
    std::atomic<float> pitchWheel{ 0.0f };
    std::atomic<bool> pitchWheelHeld{ false };
    std::atomic<float> modWheelShown{ 0.0f }, bendShown{ 0.0f };
    std::atomic<int> lastNote{ -1 };

    /* for the panel (each block) */
    mz_ui ui{};
    juce::SpinLock uiLock;
    mz_ui getUi() { const juce::SpinLock::ScopedLockType l(uiLock); return ui; }

private:
    mz_t *engine = nullptr;
    std::vector<juce::RangedAudioParameter *> params;
    std::vector<std::atomic<float> *> raw;
    float sent[MZ_NPARAM];
    swtd::Glide glide;                       /* knobs on their way: no steps, no clicks */
    std::vector<float> scratch;
    int program = 0, hostProgram = 0;
    juce::CriticalSection stateLock;
    mz_patch pending{};
    std::atomic<bool> patchPending{ false };
    juce::SpinLock patchLock;
    bool hostBend = false;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleMidi(const juce::MidiMessage &m);
    void sendParams(bool all);
    std::unique_ptr<juce::XmlElement> stateXml();
    void applyStateXml(const juce::XmlElement &xml, bool withView);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MzProcessor)
};
