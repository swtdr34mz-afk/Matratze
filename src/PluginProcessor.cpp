/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MATRATZE) */
#include "PluginProcessor.h"
#include "SwtdPresets.h"
#include "PluginEditor.h"
#include "SwtdWelcome.h"
#include <cmath>
#include "SwtdFolder.h"
#include "../common/SwtdReachXml.h"
#include "../dsp/EnvReach.h"

/* the ENV AMOUNT knobs: a project or a preset from before their longer reach is converted when it is read */
static bool isEnvAmount(const juce::String &id) { return id == "envAmt"; }

/* ------------------------------------------------------------------------------- parameters --- */
static juce::String valueText(int i, float v)
{
    char t[40];
    mz_param_text(i, v, t, (int)sizeof t);
    return juce::String(t);
}

juce::AudioProcessorValueTreeState::ParameterLayout MzProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < MZ_NPARAM; i++) {
        const mz_param_info &d = mz_params[i];
        juce::ParameterID id{ d.id, 1 };
        if (d.kind == MZ_CHOICE) {
            juce::StringArray ch = juce::StringArray::fromTokens(d.choices, "|", "");
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d.name, ch, (int)d.def));
        } else if (d.kind == MZ_BOOL) {
            /* (a switch as a choice: hosts and pluginval give it any value, a choice comes back exactly) */
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d.name, juce::StringArray{ "OFF", "ON" }, d.def > 0.5f ? 1 : 0));
        } else if (d.kind == MZ_INT) {
            layout.add(std::make_unique<juce::AudioParameterInt>(id, d.name, (int)d.lo, (int)d.hi, (int)d.def,
                juce::AudioParameterIntAttributes().withStringFromValueFunction([i](int v, int) { return valueText(i, (float)v); })));
        } else {
            layout.add(std::make_unique<juce::AudioParameterFloat>(id, d.name, juce::NormalisableRange<float>(d.lo, d.hi), d.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return valueText(i, v); })));
        }
    }
    /* VCM (not part of a sound: the instrument's own voice cards, for every sound; 0 = off) */
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ "vcm", 1 }, "VCM", juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 0.0f,
                                                           juce::AudioParameterFloatAttributes().withLabel("%")));
    return layout;
}

MzProcessor::MzProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "MATRATZE", createLayout())
{
    for (int i = 0; i < MZ_NPARAM; i++) {
        params.push_back(apvts.getParameter(mz_params[i].id));
        raw.push_back(apvts.getRawParameterValue(mz_params[i].id));
        sent[i] = -1e9f;
    }
    engine = mz_new(44100.0f);
    keepLegacyBank();
    loadUserPresets();
    /* a new instance: the INIT PATCH */
    applyPresetText(mz_presets[0].text);
}

MzProcessor::~MzProcessor() { mz_free(engine); }

bool MzProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void MzProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const juce::ScopedLock sl(stateLock);
    glide.prepare(sampleRate, params);
    scratch.assign((size_t)juce::jmax(samplesPerBlock, 4096), 0.0f);
    mz_set_rate(engine, (float)sampleRate);
    for (int i = 0; i < MZ_NPARAM; i++) sent[i] = -1e9f;
    sendParams(true);
    patchPending = true;
}

void MzProcessor::sendParams(bool all)
{
    for (int i = 0; i < MZ_NPARAM; i++) {
        float v = raw[(size_t)i]->load();
        if (all || v != sent[i]) {
            if (!glide.to(i, v, all)) mz_set_param(engine, i, v);
            if (i == P_MOD_WHEEL && v != sent[i]) modWheelShown = v;
            sent[i] = v;
        }
    }
    glide.settle([&](int i, float v) { mz_set_param(engine, i, v); });
}

void MzProcessor::setValue(int i, float v)
{
    auto *p = params[(size_t)i];
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(mz_params[i].lo, mz_params[i].hi, v)));
}

/* ------------------------------------------------------------------------------------ MIDI --- */
void MzProcessor::handleMidi(const juce::MidiMessage &m)
{
    /* a learned CC comes first (the fixed CCs below skip it); an MPE note's own CCs stay the note's */
    if (midiLearn.handle(m, *this, false))
        return;
    if (m.isNoteOn()) {
        mz_note_on(engine, m.getNoteNumber(), m.getVelocity());
        lastNote = m.getNoteNumber();
    } else if (m.isNoteOff()) {
        mz_note_off(engine, m.getNoteNumber());
    } else if (m.isPitchWheel()) {
        float b = (float)(m.getPitchWheelValue() - 8192) / 8192.0f;
        mz_pitch_bend(engine, b);
        bendShown = b;
        hostBend = true;
    } else if (m.isController()) {
        int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc == 1) {
            mz_mod_wheel(engine, (float)v / 127.0f);
            modWheelShown = (float)v / 127.0f;
        } else if (cc == 74) {
            mz_cc74(engine, (float)v / 127.0f);   /* (around the CUTOFF knob: never holds it) */
        } else if (cc == 120 || cc == 123) {
            mz_all_notes_off(engine);
        }
    } else if (m.isAllNotesOff() || m.isAllSoundOff()) {
        mz_all_notes_off(engine);
    }
}

void MzProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const juce::ScopedTryLock sl(stateLock);
    const int n = buffer.getNumSamples();
    if (!sl.isLocked()) {
        buffer.clear();
        return;
    }
    if (auto *vcmp = apvts.getRawParameterValue("vcm")) mz_vcm(engine, vcmp->load() / 100.0f);   /* (VCM) */
    if (patchPending.load()) {
        const juce::SpinLock::ScopedTryLockType pl(patchLock);
        if (pl.isLocked()) {
            mz_set_patch(engine, &pending);
            patchPending = false;
        }
    }
    sendParams(false);
    if (panicRequest.exchange(0)) mz_all_notes_off(engine);
    if (tapRequest.exchange(0)) mz_tap(engine);
    if (restRequest.exchange(0)) mz_seq_rest(engine);
    if (tieRequest.exchange(0)) mz_seq_tie(engine);
    if (ratchetRequest.exchange(0)) mz_seq_ratchet(engine);
    /* the panel's pitch wheel (springs back; the keyboard's own wheel wins while it moves) */
    if (pitchWheelHeld.load() || !hostBend) {
        float b = pitchWheel.load();
        mz_pitch_bend(engine, b);
        bendShown = b;
        if (pitchWheelHeld.load()) hostBend = false;
    }
    double bpm = 0.0;
    bool playing = false;
    if (auto *ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm()) bpm = *b;
            playing = pos->getIsPlaying();
        }
    mz_set_tempo(engine, bpm, playing ? 1 : 0);

    float *l = buffer.getWritePointer(0);
    float *r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    if (!r) {
        if (scratch.size() < (size_t)n) scratch.resize((size_t)n);
        r = scratch.data();
    }
    int pos = 0;
    auto render = [&](int from, int len) {
        glide.render(len, [&](int i, float v) { mz_set_param(engine, i, v); },
                     [&](int at, int k) { mz_render(engine, l + from + at, r + from + at, k); });
    };
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) {
            render(pos, at - pos);
            pos = at;
        }
        handleMidi(meta.getMessage());
    }
    if (pos < n) render(pos, n - pos);
    if (buffer.getNumChannels() == 1)
        for (int i = 0; i < n; i++) l[i] = 0.5f * (l[i] + r[i]);
    for (int c = 2; c < buffer.getNumChannels(); c++) buffer.clear(c, 0, n);
    midi.clear();
    mz_ui u;
    mz_get_ui(engine, &u);
    const juce::SpinLock::ScopedTryLockType ul(uiLock);
    if (ul.isLocked()) ui = u;
}

/* ---------------------------------------------------------------------------------- patch --- */
void MzProcessor::patchChanged()
{
    std::vector<mz_cable> c;
    auto offHub = [this](int n) {   /* a node on a splitter that is switched off: its cables carry nothing */
        if (n < MZ_NJACK) return false;
        int id = (n - MZ_NJACK) / MZ_HUBJACKS;
        for (auto &h : hubs) if (h.id == id) return !h.on;
        return false;
    };
    for (auto &k : cables)
        if (!offHub(k.a) && !offHub(k.b)) c.push_back({ (short)k.a, (short)k.b });
    mz_patch p;
    mz_patch_build(&p, c.data(), (int)c.size());
    {
        const juce::SpinLock::ScopedLockType l(patchLock);
        pending = p;
    }
    patchPending = true;
    ++patchVersion;
}

void MzProcessor::addCable(int a, int b, int colour)
{
    if (a == b || a < 0 || b < 0) return;
    for (auto &k : cables)
        if ((k.a == a && k.b == b) || (k.a == b && k.b == a)) return;
    cables.push_back({ a, b, colour });
    patchChanged();
}

void MzProcessor::removeCablesAt(int node)
{
    cables.erase(std::remove_if(cables.begin(), cables.end(), [node](const Cable &k) { return k.a == node || k.b == node; }), cables.end());
    patchChanged();
}

int MzProcessor::addHub(float x, float y)
{
    for (int id = 0; id < MZ_MAXHUB; id++) {
        bool used = false;
        for (auto &h : hubs) used |= h.id == id;
        if (!used) {
            hubs.push_back({ id, x, y, true });
            ++patchVersion;
            return id;
        }
    }
    return -1;
}

void MzProcessor::removeHub(int id)
{
    hubs.erase(std::remove_if(hubs.begin(), hubs.end(), [id](const Hub &h) { return h.id == id; }), hubs.end());
    cables.erase(std::remove_if(cables.begin(), cables.end(), [id](const Cable &k) {
        auto in = [id](int n) { return n >= MZ_NJACK && (n - MZ_NJACK) / MZ_HUBJACKS == id; };
        return in(k.a) || in(k.b);
    }), cables.end());
    patchChanged();
}

void MzProcessor::toggleHub(int id)
{
    for (auto &h : hubs) if (h.id == id) h.on = !h.on;
    patchChanged();
}

/* -------------------------------------------------------------------------------- programs --- */
void MzProcessor::applyPresetText(const char *text)
{
    std::vector<float> v((size_t)MZ_NPARAM);
    mz_cable c[64];
    int nc = mz_preset_parse(text, v.data(), c, 64);
    for (int i = 0; i < MZ_NPARAM; i++) {
        if (i == P_VOLUME || i == P_BEND_RANGE || i == P_KB_OCTAVE) continue;   /* (settings, not sound) */
        setValue(i, v[(size_t)i]);
    }
    cables.clear();
    hubs.clear();
    static const int colours = 5;
    for (int k = 0; k < nc; k++) cables.push_back({ c[k].a, c[k].b, k % colours });
    patchChanged();
}

void MzProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= mz_npresets || index == getCurrentProgram()) return;
    loadPatch(index);
}

void MzProcessor::loadPatch(int index)
{
    if (index < 0 || index >= numPatches()) return;
    program = index;
    if (index < mz_npresets) {
        hostProgram = index;
        applyPresetText(mz_presets[index].text);
    } else if (auto xml = swtd::reach::upgraded(juce::XmlDocument::parse(userPresets[(size_t)(index - mz_npresets)].file), ENV_REACH, isEnvAmount)) {
        applyStateXml(*xml, false);
    }
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

const juce::String MzProcessor::getProgramName(int index)
{
    if (index >= 0 && index < mz_npresets) return mz_presets[index].name;
    if (index >= mz_npresets && index < numPatches()) return userPresets[(size_t)(index - mz_npresets)].name;
    return {};
}

juce::File MzProcessor::userFolder() { return swtd::folder::of("MATRATZE"); }
juce::File MzProcessor::presetFolder() { return userFolder().getChildFile("Presets"); }

/* the factory is now the INIT PATCH and three SIGNATURE sounds; a player who had MATRATZE before keeps the old bank,
 * written once as their own presets (with their cables) into Presets/Legacy (new players start without it). Their own
 * presets are never touched. */
void MzProcessor::keepLegacyBank()
{
    if (!welcome::firstRun("MATRATZE", userFolder().isDirectory()))
        return;
    auto folder = presetFolder().getChildFile("Legacy");
    if (!folder.createDirectory())
        return;
    for (int k = 0; k < mz_nlegacy; k++) {
        applyPresetText(mz_legacy[k].text);
        auto xml = stateXml();
        xml->setAttribute("presetName", juce::String(mz_legacy[k].name));
        auto f = folder.getChildFile(juce::String(k + 1).paddedLeft('0', 3) + " " + juce::File::createLegalFileName(mz_legacy[k].name) + ".mzp");
        if (!f.existsAsFile())
            xml->writeTo(f);
    }
}

void MzProcessor::loadUserPresets()
{
    userPresets.clear();
    /* every subfolder is a category (Bass, Pads ...); loose files first, the old bank (Legacy) last */
    auto files = swtd::presets::files(presetFolder(), "*.mzp");
    for (auto &f : files)
        if (auto xml = juce::XmlDocument::parse(f))
            if (xml->hasTagName("MATRATZE")) userPresets.push_back({ xml->getStringAttribute("presetName", f.getFileNameWithoutExtension()), f });
}

int MzProcessor::savePreset(const juce::String &name)
{
    auto clean = name.trim().toUpperCase().substring(0, 20);
    if (clean.isEmpty()) return -1;
    auto xml = stateXml();
    xml->setAttribute("presetName", clean);
    auto folder = presetFolder();
    folder.createDirectory();
    if (!xml->writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".mzp"))) return -1;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean) {
            program = mz_npresets + (int)i;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

/* ----------------------------------------------------------------------------------- state --- */
static juce::String seqText(const mz_seq *q)
{
    juce::String s;
    for (int i = 0; i < q->len; i++)
        s << (int)q->note[i] << ":" << (int)q->vel[i] << ":" << (int)q->tie[i] << ":" << (int)q->ratchet[i] << " ";
    return s.trim();
}
static void seqFromText(mz_seq *q, const juce::String &t)
{
    auto steps = juce::StringArray::fromTokens(t, " ", "");
    q->len = 0;
    for (auto &st : steps) {
        auto f = juce::StringArray::fromTokens(st, ":", "");
        if (f.size() < 4 || q->len >= MZ_SEQ_STEPS) continue;
        q->note[q->len] = (signed char)juce::jlimit(-1, 127, f[0].getIntValue());
        q->vel[q->len] = (unsigned char)juce::jlimit(1, 127, f[1].getIntValue());
        q->tie[q->len] = (unsigned char)(f[2].getIntValue() ? 1 : 0);
        q->ratchet[q->len] = (unsigned char)juce::jlimit(1, 4, f[3].getIntValue());
        q->len++;
    }
}

std::unique_ptr<juce::XmlElement> MzProcessor::stateXml()
{
    auto state = apvts.copyState();
    midiLearn.save(state, *this);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    auto *pt = xml->createNewChildElement("PATCH");
    for (auto &k : cables) {
        auto *e = pt->createNewChildElement("CABLE");
        e->setAttribute("a", k.a);
        e->setAttribute("b", k.b);
        e->setAttribute("colour", k.colour);
    }
    for (auto &h : hubs) {
        auto *e = pt->createNewChildElement("SPLITTER");
        e->setAttribute("id", h.id);
        e->setAttribute("x", (double)h.x);
        e->setAttribute("y", (double)h.y);
        e->setAttribute("on", h.on);
    }
    auto *sq = xml->createNewChildElement("SEQUENCES");
    {
        const juce::ScopedLock sl(stateLock);
        for (int b = 0; b < MZ_SEQ_BANKS; b++)
            for (int s = 0; s < MZ_SEQ_NUM; s++) {
                auto *e = sq->createNewChildElement("SEQ");
                e->setAttribute("bank", b);
                e->setAttribute("num", s);
                e->setAttribute("steps", seqText(mz_sequence(engine, b, s)));
            }
    }
    swtd::reach::mark(*xml);
    return xml;
}

void MzProcessor::applyStateXml(const juce::XmlElement &xml, bool withView)
{
    juce::XmlElement copy(xml);
    std::unique_ptr<juce::XmlElement> patch, seqs;
    if (auto *p = copy.getChildByName("PATCH")) patch = std::make_unique<juce::XmlElement>(*p);
    if (auto *s = copy.getChildByName("SEQUENCES")) seqs = std::make_unique<juce::XmlElement>(*s);
    copy.deleteAllChildElementsWithTagName("PATCH");
    copy.deleteAllChildElementsWithTagName("SEQUENCES");
    if (withView) {
        auto mlState = juce::ValueTree::fromXml(copy);
        midiLearn.load(mlState, *this);
        apvts.replaceState(mlState);
    } else {
        /* a preset: the sound's parameters, not the settings */
        auto vt = juce::ValueTree::fromXml(copy);
        for (int i = 0; i < MZ_NPARAM; i++) {
            if (i == P_VOLUME || i == P_BEND_RANGE || i == P_KB_OCTAVE) continue;
            auto c = vt.getChildWithProperty("id", mz_params[i].id);
            if (c.isValid()) setValue(i, (float)c.getProperty("value", mz_params[i].def));
        }
    }
    cables.clear();
    hubs.clear();
    if (patch) {
        for (auto *e : patch->getChildWithTagNameIterator("SPLITTER")) {
            int id = e->getIntAttribute("id", -1);
            if (id >= 0 && id < MZ_MAXHUB) hubs.push_back({ id, (float)e->getDoubleAttribute("x"), (float)e->getDoubleAttribute("y"), e->getBoolAttribute("on", true) });
        }
        for (auto *e : patch->getChildWithTagNameIterator("CABLE")) {
            int a = e->getIntAttribute("a", -1), b = e->getIntAttribute("b", -1);
            if (a >= 0 && b >= 0 && a < MZ_NNODE && b < MZ_NNODE) cables.push_back({ a, b, e->getIntAttribute("colour", 0) });
        }
    }
    if (seqs) {
        const juce::ScopedLock sl(stateLock);
        for (auto *e : seqs->getChildWithTagNameIterator("SEQ"))
            if (auto *q = mz_sequence(engine, e->getIntAttribute("bank"), e->getIntAttribute("num"))) seqFromText(q, e->getStringAttribute("steps"));
    }
    patchChanged();
}

void MzProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto xml = stateXml();
    xml->setAttribute("program", program);
    xml->setAttribute("hostProgram", hostProgram);
    xml->setAttribute("patchName", getProgramName(program));
    if (uiScale.load() > 0.0f) xml->setAttribute("uiScale", (double)uiScale.load());
    xml->setAttribute("cables", cablesShown.load());
    xml->setAttribute("studio", studioView.load());
    copyXmlToBinary(*xml, dest);
}

void MzProcessor::setStateInformation(const void *data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(swtd::reach::upgraded(getXmlFromBinary(data, size), ENV_REACH, isEnvAmount));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    program = juce::jlimit(0, numPatches() - 1, xml->getIntAttribute("program", 0));
    hostProgram = juce::jlimit(0, mz_npresets - 1, xml->getIntAttribute("hostProgram", program < mz_npresets ? program : 0));
    auto savedName = xml->getStringAttribute("patchName");
    if (savedName.isNotEmpty() && program >= mz_npresets && getProgramName(program) != savedName)
        for (int i = mz_npresets; i < numPatches(); i++)
            if (getProgramName(i) == savedName) { program = i; break; }
    if (xml->hasAttribute("uiScale")) uiScale = (float)juce::jlimit(0.3, 3.0, xml->getDoubleAttribute("uiScale"));
    cablesShown = xml->getBoolAttribute("cables", true);
    studioView = xml->getBoolAttribute("studio", false);
    applyStateXml(*xml, true);
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<mzp::UiResources> r0;
};

} // namespace

juce::AudioProcessorEditor *MzProcessor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new MzEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new MzProcessor(); }
