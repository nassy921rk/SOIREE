// DAW とやりとりする部分
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Samples.h"
#include "dsp/Engine.h"
#include "MidiMap.h"

// 楽器の音は、同じサンプルレートの SOIREE どうしで共有し、裏のスレッドで作る
class BankCache
{
public:
    BankCache() : pool (juce::ThreadPoolOptions().withThreadName ("SOIREE sounds")
                                                  .withNumberOfThreads (juce::jlimit (1, 4, juce::SystemStats::getNumCpus() - 1))) {}
    ~BankCache() { pool.removeAllJobs (true, 20000); }

    std::shared_ptr<soi::Bank> get (double sampleRate)
    {
        const juce::ScopedLock sl (lock);
        const int key = juce::roundToInt (sampleRate);
        for (auto& b : banks)
            if (juce::roundToInt (b->getSampleRate()) == key) return b;

        auto bank = std::make_shared<soi::Bank> (sampleRate, loadRecordedSample);
        banks.push_back (bank);
        // よく使う楽器から作る
        std::vector<int> order { soi::i_kick, soi::i_brushTap, soi::i_brushSlap, soi::i_rim, soi::i_hatF, soi::i_hatC, soi::i_ride };
        for (int i = 0; i < soi::kNumInst; ++i)
            if (std::find (order.begin(), order.end(), i) == order.end()) order.push_back (i);
        for (int inst : order)
            pool.addJob ([bank, inst] { juce::ScopedNoDenormals noDenormals; bank->build (inst); });
        return bank;
    }

private:
    juce::CriticalSection lock;
    std::vector<std::shared_ptr<soi::Bank>> banks;
    juce::ThreadPool pool;
};

class SoireeProcessor final : public juce::AudioProcessor
{
public:
    SoireeProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override { engine.allSoundOff(); }
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SOIREE"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ───── 画面から使う(曲データは画面のスレッドでだけ書き換える) ─────
    const soi::Project& getProject() const { return project; }
    int getVersion() const { return version.load(); }
    int getLiveSlot() const { return liveSlot.load(); }
    void setLiveSlot (int slot);
    // 書き換える前の状態を UNDO に積んでから、fn で書き換える
    template <typename Fn> void edit (Fn&& fn, bool undoable = true)
    {
        if (undoable) pushUndo();
        {
            const juce::SpinLock::ScopedLockType sl (projectLock);
            fn (project);
        }
        ++version;
    }
    bool undo();

    void loadGrooveIntoSlot (int index, bool useTempo);
    void loadPercIntoSlot (int index);
    void loadSongTemplate (int index);

    bool isMuted (int inst) const { return (muteMask.load() >> inst) & 1u; }
    void toggleMute (int inst) { muteMask.fetch_xor (std::uint64_t (1) << inst); ++version; }
    void audition (int inst) { uiTrigger.store (inst); }
    // 画面の絵を光らせる: 前に聞いてから鳴った強さ(0 なら鳴っていない)
    float takeHit (int inst) { return hits[static_cast<size_t> (inst)].exchange (0.0f); }
    void playFill (int fillIndex) { uiFill.store (fillIndex); }
    void rewind() { wantRewind = true; }

    void setParam (int index, float value);
    float getParam (int index) const { return rawValues[static_cast<size_t> (index)]->load(); }

    // 保存(自分の曲・自分のビート)
    static juce::File songsFolder() { return soireeFolder().getChildFile ("songs"); }
    static juce::File beatsFolder() { return soireeFolder().getChildFile ("beats"); }
    bool saveSong (const juce::String& name);
    bool loadSong (const juce::File&);
    bool saveBeat (const juce::String& name);
    bool loadBeat (const juce::File&);

    // MIDI 書き出し
    enum class Export { beat, song, fill };
    juce::File exportMidi (Export what, const juce::File& folder, int fillIndex = -1) const;

    void setLearnTarget (int target) { learnTarget = target; }
    int getLearnTarget() const { return learnTarget.load(); }
    MidiMap& getMidiMap() { return *midiMap; }
    float soundProgress() const { return bank != nullptr ? bank->progress() : 1.0f; }

    juce::AudioProcessorValueTreeState state;

    // 画面表示用
    std::atomic<double> hostTempo { 0.0 };
    std::atomic<bool> hostPlaying { false }, running { false };
    std::array<std::atomic<float>, soi::kNumInst> hits {};
    std::atomic<int> shownTick { -1 }, shownSlot { 0 }, shownSection { -1 }, shownPatternBar { 0 }, shownBarInSection { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void pushUndo();
    juce::ValueTree projectToTree() const;
    void projectFromTree (const juce::ValueTree&);
    void handleMidi (const juce::MidiMessage&);

    soi::Project project, audioProject;
    mutable juce::SpinLock projectLock;
    std::atomic<int> version { 1 };
    int audioVersion = 0;
    std::vector<std::unique_ptr<soi::Project>> undoStack;

    soi::Engine engine;
    juce::SharedResourcePointer<BankCache> bankCache;
    std::shared_ptr<soi::Bank> bank;
    std::array<std::atomic<float>*, soi::kNumParams> rawValues {};

    std::atomic<int> liveSlot { 0 };
    std::atomic<std::uint64_t> muteMask { 0 };
    std::atomic<int> uiTrigger { -1 }, uiFill { -1 };
    std::atomic<bool> wantRewind { false };
    double internalTick = 0, sampleRateNow = 48000;
    bool wasRunning = false, wasHost = false;

    struct PendingOff { int note; int remaining; };
    std::array<PendingOff, 128> offs {};
    int offCount = 0;

    juce::SharedResourcePointer<MidiMap> midiMap;
    std::atomic<int> learnTarget { -1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SoireeProcessor)
};
