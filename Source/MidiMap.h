// MIDI LEARN の割り当て表
//   ・CC(ノブやフェーダー) → つまみ
//   ・ノート(パッド・鍵盤)  → 楽器
// パソコンに1つ保存します。Windows の保存先: %APPDATA%\BedroomLab\SOIREE\midi-map.xml
#pragma once
#include <array>
#include <atomic>
#include <juce_events/juce_events.h>
#include <juce_data_structures/juce_data_structures.h>
#include "Params.h"
#include "dsp/Instruments.h"

inline juce::File soireeFolder()
{
    auto folder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    folder = folder.getChildFile ("Application Support");
   #endif
    return folder.getChildFile ("BedroomLab").getChildFile ("SOIREE");
}

// MIDI LEARN の対象: 0〜 はつまみ、kLearnInstBase + 楽器番号 は楽器
inline constexpr int kLearnInstBase = 1000;

class MidiMap final : private juce::AsyncUpdater
{
public:
    MidiMap()
    {
        for (auto& s : ccToParam) s = -1;
        setDefaultNotes();
        load();
    }

    ~MidiMap() override
    {
        cancelPendingUpdate();
        saveIfChanged();
    }

    static bool canAssign (int cc) { return cc >= 0 && cc < 120 && cc != 64; }

    int paramFor (int cc) const { return cc >= 0 && cc < 128 ? ccToParam[static_cast<size_t> (cc)].load() : -1; }

    int ccFor (int param) const
    {
        for (int cc = 0; cc < 128; ++cc)
            if (ccToParam[static_cast<size_t> (cc)].load() == param) return cc;
        return -1;
    }

    void assign (int cc, int param)
    {
        if (! canAssign (cc) || param < 0 || param >= soi::kNumParams) return;
        for (auto& s : ccToParam) if (s.load() == param) s = -1;
        ccToParam[static_cast<size_t> (cc)] = param;
        markChanged();
    }

    void removeParam (int param)
    {
        for (auto& s : ccToParam) if (s.load() == param) s = -1;
        markChanged();
    }

    int instFor (int note) const { return note >= 0 && note < 128 ? noteToInst[static_cast<size_t> (note)].load() : -1; }

    int noteFor (int inst) const
    {
        if (inst < 0 || inst >= soi::kNumInst) return -1;
        const int standard = soi::kInst[inst].note;
        if (noteToInst[static_cast<size_t> (standard)].load() == inst) return standard;
        for (int n = 0; n < 128; ++n)
            if (noteToInst[static_cast<size_t> (n)].load() == inst) return n;
        return -1;
    }

    void assignNote (int note, int inst)
    {
        if (note < 0 || note >= 128 || inst < 0 || inst >= soi::kNumInst) return;
        for (auto& s : noteToInst) if (s.load() == inst) s = -1;
        noteToInst[static_cast<size_t> (note)] = inst;
        customNotes = true;
        markChanged();
    }

    void clear()
    {
        for (auto& s : ccToParam) s = -1;
        setDefaultNotes();
        customNotes = false;
        markChanged();
    }

    static juce::String noteName (int note) { return juce::MidiMessage::getMidiNoteName (note, true, true, 3); }

private:
    static juce::File getFile() { return soireeFolder().getChildFile ("midi-map.xml"); }

    void setDefaultNotes()
    {
        for (auto& s : noteToInst) s = -1;
        for (int i = 0; i < soi::kNumInst; ++i) noteToInst[static_cast<size_t> (soi::kInst[i].note)] = i;
    }

    void markChanged()
    {
        unsaved = true;
        triggerAsyncUpdate();
    }

    void handleAsyncUpdate() override { saveIfChanged(); }

    void saveIfChanged()
    {
        if (! unsaved.exchange (false)) return;
        juce::XmlElement xml ("SOIREE_MIDI_MAP");
        for (int cc = 0; cc < 128; ++cc)
        {
            const int p = ccToParam[static_cast<size_t> (cc)].load();
            if (p < 0) continue;
            auto* e = xml.createNewChildElement ("MAP");
            e->setAttribute ("cc", cc);
            e->setAttribute ("param", soi::kParams[p].id);
        }
        if (customNotes)
        {
            xml.setAttribute ("notes", "custom");
            for (int n = 0; n < 128; ++n)
            {
                const int i = noteToInst[static_cast<size_t> (n)].load();
                if (i < 0) continue;
                auto* e = xml.createNewChildElement ("PAD");
                e->setAttribute ("note", n);
                e->setAttribute ("inst", soi::kInst[i].id);
            }
        }
        const auto file = getFile();
        if (file.getParentDirectory().createDirectory().wasOk())
            xml.writeTo (file);
    }

    void load()
    {
        const auto xml = juce::parseXML (getFile());
        if (xml == nullptr || ! xml->hasTagName ("SOIREE_MIDI_MAP")) return;
        for (auto* e : xml->getChildWithTagNameIterator ("MAP"))
        {
            const int cc = e->getIntAttribute ("cc", -1);
            const auto id = e->getStringAttribute ("param");
            for (int i = 0; i < soi::kNumParams; ++i)
                if (id == soi::kParams[i].id && canAssign (cc)) ccToParam[static_cast<size_t> (cc)] = i;
        }
        if (xml->getStringAttribute ("notes") == "custom")
        {
            for (auto& s : noteToInst) s = -1;
            customNotes = true;
            for (auto* e : xml->getChildWithTagNameIterator ("PAD"))
            {
                const int n = e->getIntAttribute ("note", -1);
                const auto id = e->getStringAttribute ("inst");
                for (int i = 0; i < soi::kNumInst; ++i)
                    if (id == soi::kInst[i].id && n >= 0 && n < 128) noteToInst[static_cast<size_t> (n)] = i;
            }
        }
    }

    std::array<std::atomic<int>, 128> ccToParam;
    std::array<std::atomic<int>, 128> noteToInst;
    std::atomic<bool> unsaved { false };
    std::atomic<bool> customNotes { false };
};
