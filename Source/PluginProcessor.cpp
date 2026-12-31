#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace soi;

juce::AudioProcessorValueTreeState::ParameterLayout SoireeProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& info = kParams[i];
        const juce::ParameterID id { info.id, 1 };
        const juce::String name (info.label);

        if (i == p_play || i == p_songMode || i == p_seqSound)
        {
            layout.add (std::make_unique<juce::AudioParameterBool> (id, name, info.def > 0.5f));
            continue;
        }
        const bool isTempo = i == p_tempo;
        const auto attributes = juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([isTempo] (float v, int)
                { return isTempo ? juce::String (juce::roundToInt (v)) + " bpm" : juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
            .withValueFromStringFunction ([isTempo] (const juce::String& t)
                { return isTempo ? t.getFloatValue() : t.getFloatValue() / 100.0f; });
        layout.add (std::make_unique<juce::AudioParameterFloat> (id, name, juce::NormalisableRange<float> (info.min, info.max), info.def, attributes));
    }
    return layout;
}

SoireeProcessor::SoireeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "SOIREE", createLayout())
{
    for (int i = 0; i < kNumParams; ++i)
        rawValues[static_cast<size_t> (i)] = state.getRawParameterValue (kParams[i].id);
    initProject (project);
    audioProject = project;
}

void SoireeProcessor::prepareToPlay (double sampleRate, int)
{
    sampleRateNow = sampleRate;
    bank = bankCache->get (sampleRate);
    engine.prepare (sampleRate, bank.get());
    offCount = 0;
}

void SoireeProcessor::setParam (int index, float value)
{
    if (auto* p = state.getParameter (kParams[index].id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

void SoireeProcessor::setLiveSlot (int slot)
{
    liveSlot = juce::jlimit (0, kSlots - 1, slot);
    ++version;
}

void SoireeProcessor::pushUndo()
{
    undoStack.push_back (std::make_unique<Project> (project));
    if (undoStack.size() > 40) undoStack.erase (undoStack.begin());
}

bool SoireeProcessor::undo()
{
    if (undoStack.empty()) return false;
    {
        const juce::SpinLock::ScopedLockType sl (projectLock);
        project = *undoStack.back();
    }
    undoStack.pop_back();
    ++version;
    return true;
}

void SoireeProcessor::loadGrooveIntoSlot (int index, bool useTempo)
{
    if (index < 0 || index >= static_cast<int> (grooves().size())) return;
    const int slot = liveSlot.load();
    edit ([&] (Project& pr)
    {
        const auto s = static_cast<size_t> (slot);
        loadGroove (index, pr.slot[s]);
        pr.groove[s] = index;
        // 重ねたパーカッションは残す。叩き方にパーカッションが含まれるときは、叩き方を優先する
        bool hasOwnPerc = false;
        for (int i = 0; i < kNumInst; ++i)
            if (kInst[i].group == gPerc && pr.slot[s].uses (i)) hasOwnPerc = true;
        if (hasOwnPerc) pr.perc[s] = -1;
        else if (pr.perc[s] >= 0) applyPercLayer (pr.perc[s], pr.slot[s]);
    });
    setParam (p_swing, grooves()[static_cast<size_t> (index)].swing);
    if (useTempo) setParam (p_tempo, static_cast<float> (grooves()[static_cast<size_t> (index)].tempo));
}

void SoireeProcessor::loadPercIntoSlot (int index)
{
    const int slot = liveSlot.load();
    edit ([&] (Project& pr)
    {
        const auto s = static_cast<size_t> (slot);
        // 外すときは、叩き方に元々あったパーカッションに戻す
        if (index < 0 && pr.groove[s] >= 0) loadGroove (pr.groove[s], pr.slot[s]);
        else applyPercLayer (index, pr.slot[s]);
        pr.perc[s] = index;
    });
}

void SoireeProcessor::loadSongTemplate (int index)
{
    if (index < 0 || index >= static_cast<int> (songTemplates().size())) return;
    edit ([&] (Project& pr) { loadTemplate (pr, index); });
    const auto& t = songTemplates()[static_cast<size_t> (index)];
    setParam (p_tempo, static_cast<float> (t.tempo));
    const int g = findGroove (t.slot[0].groove);
    if (g >= 0) setParam (p_swing, grooves()[static_cast<size_t> (g)].swing);
    setParam (p_songMode, 1.0f);
    rewind();
}

// ───────────── 音の処理 ─────────────
void SoireeProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
    {
        const int target = learnTarget.load();
        if (target >= kLearnInstBase)
        {
            learnTarget = -1;
            midiMap->assignNote (m.getNoteNumber(), target - kLearnInstBase);
        }
        const int inst = midiMap->instFor (m.getNoteNumber());
        if (inst >= 0)
        {
            // ブラシでこする音は、1回のノートで1拍ぶんのストローク
            const float bpm = juce::jlimit (40.0f, 260.0f, hostTempo > 0 ? static_cast<float> (hostTempo.load()) : getParam (p_tempo));
            engine.trigger (inst, m.getFloatVelocity(), 0, inst == i_swirl ? static_cast<int> (sampleRateNow * 60.0 / bpm) : 0);
        }
    }
    else if (m.isAllSoundOff())
        engine.allSoundOff();
    else if (m.isController())
    {
        const int cc = m.getControllerNumber();
        if (! MidiMap::canAssign (cc)) return;
        const int target = learnTarget.load();
        if (target >= 0 && target < kLearnInstBase)
        {
            learnTarget = -1;
            midiMap->assign (cc, target);
        }
        const int param = midiMap->paramFor (cc);
        if (param >= 0)
            if (auto* p = state.getParameter (kParams[param].id))
                p->setValueNotifyingHost (static_cast<float> (m.getControllerValue()) / 127.0f);
    }
}

void SoireeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || total <= 0) { buffer.clear(); return; }

    // 書き出し(バウンス)のときは、音ができるまで待つ
    if (isNonRealtime() && bank != nullptr)
        for (int i = 0; i < 3000 && bank->progress() < 1.0f; ++i) juce::Thread::sleep (10);

    if (audioVersion != version.load())
    {
        const juce::SpinLock::ScopedTryLockType tl (projectLock);
        if (tl.isLocked())
        {
            audioVersion = version.load();
            audioProject = project;
        }
    }

    float values[kNumParams];
    for (int i = 0; i < kNumParams; ++i) values[i] = rawValues[static_cast<size_t> (i)]->load (std::memory_order_relaxed);

    double bpm = 0.0, ppq = 0.0;
    bool hostRuns = false;
    if (auto* head = getPlayHead())
        if (const auto info = head->getPosition())
        {
            if (const auto b = info->getBpm()) bpm = *b;
            if (const auto q = info->getPpqPosition()) { ppq = *q; hostRuns = info->getIsPlaying(); }
        }
    hostTempo = bpm;
    hostPlaying = hostRuns;
    // DAW が再生中は DAW のテンポと位置に合わせる。それ以外は自分の TEMPO
    if (hostRuns && bpm > 0) values[p_tempo] = static_cast<float> (bpm);
    engine.setValues (values);

    // 画面の操作
    const int auditioned = uiTrigger.exchange (-1);
    if (auditioned >= 0)
        engine.trigger (auditioned, 0.7f, 0, auditioned == i_swirl ? static_cast<int> (sampleRateNow) : 0);
    const int fill = uiFill.exchange (-1);
    if (fill >= 0) engine.requestFill (fill);

    const bool internalPlay = values[p_play] > 0.5f;
    const bool run = hostRuns || internalPlay;
    const double ticksPerSample = static_cast<double> (values[p_tempo]) / 60.0 * kTicks / sampleRateNow;

    if (wantRewind.exchange (false) || (run && ! wasRunning) || (wasHost && ! hostRuns))
    {
        internalTick = 0;
        engine.stopSequence();
    }

    if (run)
    {
        const double position = hostRuns ? ppq * kTicks : internalTick;
        engine.sequence (audioProject, liveSlot.load(), values[p_songMode] > 0.5f, position, ticksPerSample, total);
        internalTick = position + ticksPerSample * total;
    }
    else
    {
        engine.stopSequence();
        engine.clearEvents();
    }
    wasRunning = run;
    wasHost = hostRuns;

    // 受け取った MIDI は先に処理して、代わりにシーケンサの音を MIDI として送り出す
    for (const auto metadata : midi) handleMidi (metadata.getMessage());
    midi.clear();

    const std::uint64_t mute = muteMask.load();
    const bool seqSound = values[p_seqSound] > 0.5f;
    for (int i = 0; i < engine.getEventCount(); ++i)
    {
        const auto& e = engine.getEvent (i);
        if ((mute >> e.inst) & 1u) continue;
        if (seqSound) engine.trigger (e.inst, e.vel, e.sample, e.length);
        const int note = midiMap->noteFor (e.inst);
        if (note < 0) continue;
        midi.addEvent (juce::MidiMessage::noteOn (10, note, juce::jlimit (0.01f, 1.0f, e.vel)), e.sample);
        if (offCount < static_cast<int> (offs.size()))
            offs[static_cast<size_t> (offCount++)] = { note, e.sample + (e.length > 0 ? e.length : static_cast<int> (sampleRateNow * 0.06)) };
    }
    for (int i = 0; i < offCount;)
    {
        auto& off = offs[static_cast<size_t> (i)];
        if (off.remaining < total || ! run)
        {
            midi.addEvent (juce::MidiMessage::noteOff (10, off.note), juce::jlimit (0, total - 1, off.remaining));
            off = offs[static_cast<size_t> (--offCount)];
        }
        else { off.remaining -= total; ++i; }
    }

    engine.render (buffer.getWritePointer (0), buffer.getWritePointer (1), total);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, total);

    running = run;
    for (size_t i = 0; i < engine.flash.size(); ++i)
        if (engine.flash[i] > 0.0f) { hits[i].store (engine.flash[i]); engine.flash[i] = 0.0f; }
    shownTick = run ? static_cast<int> (engine.currentTick) : -1;
    shownSlot = run ? engine.currentSlot : liveSlot.load();
    shownSection = run && values[p_songMode] > 0.5f ? engine.currentSection : -1;
    shownPatternBar = engine.currentPatternBar;
    shownBarInSection = engine.currentBarInSection;
}

// ───────────── 保存と復元 ─────────────
namespace
{
juce::String patternToText (const Pattern& p)
{
    juce::String out;
    for (int i = 0; i < kNumInst; ++i)
    {
        juce::String cells;
        for (int t = 0; t < p.length(); ++t)
            if (p.cell[i][t] != 0) cells << t << ":" << static_cast<int> (p.cell[i][t]) << ",";
        if (cells.isNotEmpty()) out << kInst[i].id << "=" << cells << ";";
    }
    return out;
}

void patternFromText (const juce::String& text, Pattern& p)
{
    p.clear();
    for (const auto& lane : juce::StringArray::fromTokens (text, ";", ""))
    {
        const auto id = lane.upToFirstOccurrenceOf ("=", false, false);
        for (int i = 0; i < kNumInst; ++i)
        {
            if (id != kInst[i].id) continue;
            for (const auto& item : juce::StringArray::fromTokens (lane.fromFirstOccurrenceOf ("=", false, false), ",", ""))
            {
                const int tick = item.upToFirstOccurrenceOf (":", false, false).getIntValue();
                const int value = item.fromFirstOccurrenceOf (":", false, false).getIntValue();
                if (item.isNotEmpty() && tick >= 0 && tick < kCells && value > 0 && value < kNumArts * 4)
                    p.cell[i][tick] = static_cast<std::uint8_t> (value);
            }
        }
    }
}

juce::ValueTree slotToTree (const Project& pr, int s)
{
    const auto& p = pr.slot[static_cast<size_t> (s)];
    juce::ValueTree t ("SLOT");
    t.setProperty ("beats", p.beats, nullptr);
    t.setProperty ("bars", p.bars, nullptr);
    t.setProperty ("division", p.division, nullptr);
    t.setProperty ("comping", p.comping, nullptr);
    const int g = pr.groove[static_cast<size_t> (s)], layer = pr.perc[static_cast<size_t> (s)];
    t.setProperty ("groove", g >= 0 ? juce::String (grooves()[static_cast<size_t> (g)].name) : juce::String(), nullptr);
    t.setProperty ("perc", layer >= 0 ? juce::String (percLayers()[static_cast<size_t> (layer)].name) : juce::String(), nullptr);
    t.setProperty ("cells", patternToText (p), nullptr);
    return t;
}

void slotFromTree (const juce::ValueTree& t, Project& pr, int s)
{
    auto& p = pr.slot[static_cast<size_t> (s)];
    patternFromText (t.getProperty ("cells").toString(), p);
    p.beats = juce::jlimit (3, kMaxBeats, static_cast<int> (t.getProperty ("beats", 4)));
    p.bars = juce::jlimit (1, kMaxBars, static_cast<int> (t.getProperty ("bars", 1)));
    p.division = juce::jlimit (2, 6, static_cast<int> (t.getProperty ("division", 3)));
    p.comping = static_cast<bool> (t.getProperty ("comping", false));
    pr.groove[static_cast<size_t> (s)] = findGroove (t.getProperty ("groove").toString().toRawUTF8());
    pr.perc[static_cast<size_t> (s)] = findPerc (t.getProperty ("perc").toString().toRawUTF8());
}

int fillFromName (const juce::var& v) { return findFill (v.toString().toRawUTF8()); }
juce::String fillName (int i) { return i >= 0 && i < static_cast<int> (fills().size()) ? juce::String (fills()[static_cast<size_t> (i)].name) : juce::String(); }
} // namespace

juce::ValueTree SoireeProcessor::projectToTree() const
{
    juce::ValueTree t ("PROJECT");
    for (int s = 0; s < kSlots; ++s) t.appendChild (slotToTree (project, s), nullptr);
    for (int i = 0; i < project.song.count; ++i)
    {
        const auto& s = project.song.sections[static_cast<size_t> (i)];
        juce::ValueTree c ("SECTION");
        c.setProperty ("slot", s.slot, nullptr);
        c.setProperty ("bars", s.bars, nullptr);
        c.setProperty ("fill", fillName (s.fill), nullptr);
        c.setProperty ("every", s.every, nullptr);
        c.setProperty ("layer", s.layer, nullptr);
        c.setProperty ("crash", s.crash, nullptr);
        c.setProperty ("chime", s.chime, nullptr);
        c.setProperty ("ending", s.ending, nullptr);
        t.appendChild (c, nullptr);
    }
    t.setProperty ("loopFill", fillName (project.loopFill), nullptr);
    t.setProperty ("loopEvery", project.loopEvery, nullptr);
    return t;
}

void SoireeProcessor::projectFromTree (const juce::ValueTree& t)
{
    if (! t.hasType ("PROJECT")) return;
    edit ([&] (Project& pr)
    {
        int slot = 0;
        pr.song.count = 0;
        for (const auto& c : t)
        {
            if (c.hasType ("SLOT") && slot < kSlots) slotFromTree (c, pr, slot++);
            else if (c.hasType ("SECTION") && pr.song.count < kMaxSections)
            {
                Section s;
                s.slot = juce::jlimit (0, kSlots - 1, static_cast<int> (c.getProperty ("slot", 0)));
                s.bars = juce::jlimit (1, 64, static_cast<int> (c.getProperty ("bars", 8)));
                s.fill = fillFromName (c.getProperty ("fill"));
                s.every = juce::jlimit (0, 16, static_cast<int> (c.getProperty ("every", 0)));
                s.layer = juce::jlimit (0, static_cast<int> (kNumLayers) - 1, static_cast<int> (c.getProperty ("layer", 0)));
                s.crash = static_cast<bool> (c.getProperty ("crash", false));
                s.chime = static_cast<bool> (c.getProperty ("chime", false));
                s.ending = juce::jlimit (0, 2, static_cast<int> (c.getProperty ("ending", 0)));
                setSection (pr.song, pr.song.count++, s);
            }
        }
        pr.loopFill = fillFromName (t.getProperty ("loopFill"));
        pr.loopEvery = juce::jlimit (0, 16, static_cast<int> (t.getProperty ("loopEvery", 4)));
    });
}

void SoireeProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    auto tree = state.copyState();
    tree.removeChild (tree.getChildWithName ("PROJECT"), nullptr);
    tree.appendChild (projectToTree(), nullptr);
    tree.setProperty ("liveSlot", liveSlot.load(), nullptr);
    tree.setProperty ("mute", juce::String::toHexString (static_cast<juce::int64> (muteMask.load())), nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary (*xml, destination);
}

void SoireeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            const auto projectTree = tree.getChildWithName ("PROJECT");
            projectFromTree (projectTree);
            undoStack.clear();
            tree.removeChild (projectTree, nullptr);
            liveSlot = juce::jlimit (0, kSlots - 1, static_cast<int> (tree.getProperty ("liveSlot", 0)));
            muteMask = static_cast<std::uint64_t> (tree.getProperty ("mute", "0").toString().getHexValue64());
            state.replaceState (tree);
            // DAW を開いた直後に勝手に鳴らないように
            if (auto* p = state.getParameter ("play")) p->setValueNotifyingHost (0.0f);
            ++version;
        }
}

bool SoireeProcessor::saveSong (const juce::String& name)
{
    auto tree = projectToTree();
    tree.setProperty ("tempo", getParam (p_tempo), nullptr);
    tree.setProperty ("swing", getParam (p_swing), nullptr);
    const auto legal = juce::File::createLegalFileName (name.trim());
    if (legal.isEmpty() || songsFolder().createDirectory().failed()) return false;
    const auto xml = tree.createXml();
    return xml != nullptr && xml->writeTo (songsFolder().getChildFile (legal + ".soiree"));
}

bool SoireeProcessor::loadSong (const juce::File& file)
{
    const auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName ("PROJECT")) return false;
    const auto tree = juce::ValueTree::fromXml (*xml);
    projectFromTree (tree);
    setParam (p_tempo, static_cast<float> (tree.getProperty ("tempo", 120.0)));
    setParam (p_swing, static_cast<float> (tree.getProperty ("swing", 0.6)));
    rewind();
    return true;
}

bool SoireeProcessor::saveBeat (const juce::String& name)
{
    auto tree = slotToTree (project, liveSlot.load());
    tree.setProperty ("tempo", getParam (p_tempo), nullptr);
    tree.setProperty ("swing", getParam (p_swing), nullptr);
    const auto legal = juce::File::createLegalFileName (name.trim());
    if (legal.isEmpty() || beatsFolder().createDirectory().failed()) return false;
    const auto xml = tree.createXml();
    return xml != nullptr && xml->writeTo (beatsFolder().getChildFile (legal + ".beat"));
}

bool SoireeProcessor::loadBeat (const juce::File& file)
{
    const auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName ("SLOT")) return false;
    const auto tree = juce::ValueTree::fromXml (*xml);
    const int slot = liveSlot.load();
    edit ([&] (Project& pr) { slotFromTree (tree, pr, slot); });
    setParam (p_tempo, static_cast<float> (tree.getProperty ("tempo", 120.0)));
    setParam (p_swing, static_cast<float> (tree.getProperty ("swing", 0.6)));
    return true;
}

// ───────────── MIDI ファイル ─────────────
juce::File SoireeProcessor::exportMidi (Export what, const juce::File& folder, int fillIndex) const
{
    constexpr int ppq = 480;
    constexpr double perTick = static_cast<double> (ppq) / kTicks;
    const float tempo = juce::jlimit (40.0f, 260.0f, hostPlaying && hostTempo > 0 ? static_cast<float> (hostTempo.load()) : getParam (p_tempo));
    const Perform perf { getParam (p_swing), getParam (p_human), getParam (p_comp), getParam (p_softness) };
    const float msPerTick = 60000.0f / tempo / static_cast<float> (kTicks);
    const std::uint64_t mute = muteMask.load();
    auto* self = const_cast<SoireeProcessor*> (this);
    const int slot = liveSlot.load();

    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::tempoMetaEvent (juce::roundToInt (60000000.0f / tempo)), 0.0);

    auto bars = std::make_unique<BarEvents>();
    int lastBeats = 0;
    double offset = 0;
    auto addBar = [&] (const Where& w, bool onlyFill, int fillBeats)
    {
        if (w.plan.pattern == nullptr) return;
        if (w.plan.pattern->beats != lastBeats)
        {
            lastBeats = w.plan.pattern->beats;
            seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (lastBeats, 4), offset * perTick);
        }
        renderBar (w.plan, perf, msPerTick, *bars);
        const double skip = onlyFill ? w.barTicks - fillBeats * kTicks : 0;
        for (int i = 0; i < bars->n; ++i)
        {
            const auto& e = bars->ev[static_cast<size_t> (i)];
            if ((mute >> e.inst) & 1u) continue;
            if (onlyFill && e.tick < skip - 1.5) continue;
            const int note = self->midiMap->noteFor (e.inst);
            if (note < 0) continue;
            const double start = juce::jmax (0.0, (offset + e.tick - skip) * perTick);
            const double length = e.length > 0 ? e.length * perTick - 2.0 : 40.0;
            const auto velocity = static_cast<juce::uint8> (juce::jlimit (1, 127, juce::roundToInt (e.vel * 127.0f)));
            seq.addEvent (juce::MidiMessage::noteOn (10, note, velocity), start);
            seq.addEvent (juce::MidiMessage::noteOff (10, note), start + juce::jmax (10.0, length));
        }
        offset += onlyFill ? fillBeats * kTicks : w.barTicks;
    };

    juce::String name = "SOIREE ";
    if (what == Export::song)
    {
        for (long b = 0; b < project.song.totalBars(); ++b) addBar (whereInSong (project, b), false, 0);
        name << "song";
    }
    else if (what == Export::fill)
    {
        if (fillIndex < 0 || fillIndex >= static_cast<int> (fills().size())) return {};
        auto w = whereInLoop (project, slot, 0, 0, fillIndex);
        addBar (w, true, juce::jmin (fills()[static_cast<size_t> (fillIndex)].beats, project.slot[static_cast<size_t> (slot)].beats));
        name << "fill " << fills()[static_cast<size_t> (fillIndex)].name;
    }
    else
    {
        const int count = project.slot[static_cast<size_t> (slot)].bars;
        for (long b = 0; b < count; ++b) addBar (whereInLoop (project, slot, b, -1, -1), false, 0);
        const int g = project.groove[static_cast<size_t> (slot)];
        name << kSlotNames[slot] << " " << (g >= 0 ? grooves()[static_cast<size_t> (g)].name : "beat");
    }

    seq.sort();
    seq.updateMatchedPairs();
    seq.addEvent (juce::MidiMessage::endOfTrack(), juce::jmax (offset * perTick, seq.getEndTime()));

    juce::MidiFile file;
    file.setTicksPerQuarterNote (ppq);
    file.addTrack (seq);

    folder.createDirectory();
    const auto target = folder.getChildFile (juce::File::createLegalFileName (name) + ".mid");
    juce::TemporaryFile temp (target);
    if (auto stream = temp.getFile().createOutputStream())
    {
        file.writeTo (*stream);
        stream.reset();
        if (temp.overwriteTargetFileWithTemporary()) return target;
    }
    return {};
}

juce::AudioProcessorEditor* SoireeProcessor::createEditor() { return new SoireeEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SoireeProcessor(); }
