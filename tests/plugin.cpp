// プラグイン全体の自動テスト: 再生・MIDI 出力・MIDI LEARN・保存と復元・MIDI 書き出し・画面
// 引数にフォルダーを渡すと、画面の画像も書き出します。
// 注意: 実行すると、このパソコンの MIDI LEARN の割り当て表と、テスト用の保存ファイルを作って消します。
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>

using namespace soi;
static int failures = 0;
static void check (bool ok, const char* what) { if (! ok) { ++failures; std::printf ("NG  %s\n", what); } }

static int runBlocks (SoireeProcessor& p, int blocks, int& noteOffs, float& peak)
{
    juce::AudioBuffer<float> buffer (2, 512);
    int ons = 0;
    noteOffs = 0;
    peak = 0;
    for (int i = 0; i < blocks; ++i)
    {
        juce::MidiBuffer midi;
        p.processBlock (buffer, midi);
        for (const auto m : midi)
        {
            if (m.getMessage().isNoteOn()) ++ons;
            if (m.getMessage().isNoteOff()) ++noteOffs;
        }
        peak = juce::jmax (peak, buffer.getMagnitude (0, 512));
    }
    return ons;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto map = soireeFolder().getChildFile ("midi-map.xml");
    map.deleteFile();

    SoireeProcessor p;
    p.setPlayConfigDetails (0, 2, 48000, 512);
    p.prepareToPlay (48000, 512);
    for (int i = 0; i < 2000 && p.soundProgress() < 1.0f; ++i) juce::Thread::sleep (10);
    check (p.soundProgress() >= 1.0f, "sounds are built in the background");

    int offs = 0; float peak = 0;
    check (runBlocks (p, 50, offs, peak) == 0 && peak < 0.001f, "silent while stopped");
    p.setParam (p_play, 1.0f);
    int ons = runBlocks (p, 400, offs, peak);
    check (ons > 10 && peak > 0.05f, "loop playback makes sound and MIDI");
    check (ons - offs >= 0 && ons - offs < 6, "note offs follow note ons");

    p.setParam (p_seqSound, 0.0f);
    runBlocks (p, 400, offs, peak);   // 余韻を流す
    ons = runBlocks (p, 200, offs, peak);
    check (ons > 0 && peak < 0.02f, "SEQ SOUND off: MIDI only");
    p.setParam (p_seqSound, 1.0f);

    p.setParam (p_songMode, 1.0f);
    p.rewind();
    ons = runBlocks (p, 3000, offs, peak);
    check (ons > 100 && p.shownSection >= 1, "song mode advances through sections");
    p.setParam (p_play, 0.0f);
    runBlocks (p, 2, offs, peak);

    // MIDI LEARN
    auto send = [&p] (const juce::MidiMessage& m)
    {
        juce::AudioBuffer<float> b (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (m, 0);
        p.processBlock (b, midi);
        return b.getMagnitude (0, 512);
    };
    p.setLearnTarget (p_roomMix);
    send (juce::MidiMessage::controllerEvent (1, 21, 127));
    check (p.getMidiMap().ccFor (p_roomMix) == 21 && p.getParam (p_roomMix) > 0.99f, "CC learn");
    p.setLearnTarget (kLearnInstBase + i_claves);
    send (juce::MidiMessage::noteOn (1, 100, 0.8f));
    check (p.getMidiMap().instFor (100) == i_claves, "note learn");
    check (send (juce::MidiMessage::noteOn (1, 36, 0.9f)) > 0.02f, "MIDI note plays a drum");

    // 保存と復元
    p.loadSongTemplate (1);
    p.setLiveSlot (2);
    p.toggleMute (i_kick);
    p.edit ([] (Project& pr) { pr.slot[2].cell[i_cowbell][5] = cellMake (3, artFlam); pr.loopFill = findFill ("Conga Roll"); pr.loopEvery = 8; });
    juce::MemoryBlock data;
    p.getStateInformation (data);
    {
        SoireeProcessor q;
        q.setStateInformation (data.getData(), static_cast<int> (data.getSize()));
        const auto& a = p.getProject();
        const auto& b = q.getProject();
        bool same = a.song.count == b.song.count && a.loopFill == b.loopFill && a.loopEvery == b.loopEvery;
        for (int s = 0; s < kSlots; ++s)
            same = same && std::memcmp (a.slot[(size_t) s].cell, b.slot[(size_t) s].cell, sizeof (a.slot[0].cell)) == 0
                        && a.slot[(size_t) s].beats == b.slot[(size_t) s].beats && a.slot[(size_t) s].bars == b.slot[(size_t) s].bars
                        && a.slot[(size_t) s].division == b.slot[(size_t) s].division && a.groove[(size_t) s] == b.groove[(size_t) s];
        for (int i = 0; i < a.song.count && same; ++i)
        {
            const auto& x = a.song.sections[(size_t) i];
            const auto& y = b.song.sections[(size_t) i];
            same = x.slot == y.slot && x.bars == y.bars && x.fill == y.fill && x.every == y.every && x.layer == y.layer
                && x.crash == y.crash && x.chime == y.chime && x.ending == y.ending;
        }
        check (same, "state restores the whole song");
        check (q.getLiveSlot() == 2 && q.isMuted (i_kick) && q.getParam (p_play) < 0.5f, "state restores view and mutes, stays stopped");
    }

    // 元に戻す
    const int before = p.getProject().song.count;
    p.loadSongTemplate (0);
    check (p.undo() && p.getProject().song.count == before, "undo");

    // 自分の曲・ビート
    check (p.saveSong ("zz test song") && p.saveBeat ("zz test beat"), "save song and beat");
    const auto songFile = SoireeProcessor::songsFolder().getChildFile ("zz test song.soiree");
    const auto beatFile = SoireeProcessor::beatsFolder().getChildFile ("zz test beat.beat");
    check (p.loadSong (songFile) && p.loadBeat (beatFile), "load song and beat");
    songFile.deleteFile();
    beatFile.deleteFile();

    // MIDI 書き出し
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("SOIREE-test");
    auto notes = [] (const juce::File& f, double& lengthInBeats)
    {
        juce::FileInputStream in (f);
        juce::MidiFile file;
        int n = 0;
        lengthInBeats = 0;
        if (! in.openedOk() || ! file.readFrom (in)) return 0;
        for (const auto* e : *file.getTrack (0))
        {
            if (e->message.isNoteOn()) ++n;
            lengthInBeats = juce::jmax (lengthInBeats, e->message.getTimeStamp() / 480.0);
        }
        return n;
    };
    p.loadSongTemplate (0);
    double len = 0;
    int n = notes (p.exportMidi (SoireeProcessor::Export::song, folder), len);
    check (n > 200 && std::abs (len - p.getProject().song.totalBars() * 4) < 2.0, "song MIDI has every bar");
    n = notes (p.exportMidi (SoireeProcessor::Export::beat, folder), len);
    check (n > 4 && len <= 8.1, "beat MIDI");
    n = notes (p.exportMidi (SoireeProcessor::Export::fill, folder, findFill ("Tom Melody")), len);
    check (n >= 5 && len <= 4.1, "fill MIDI");
    folder.deleteRecursively();

    // すべての叩き方・重ね・ひな形を読み込める
    for (int i = 0; i < (int) grooves().size(); ++i) p.loadGrooveIntoSlot (i, true);
    for (int i = 0; i < (int) percLayers().size(); ++i) { p.loadPercIntoSlot (i); p.loadPercIntoSlot (-1); }
    for (int i = 0; i < (int) songTemplates().size(); ++i) p.loadSongTemplate (i);

    // 画面
    if (argc > 1)
    {
        const juce::File out { juce::String (argv[1]) };
        p.loadSongTemplate (1);
        p.setLiveSlot (1);
        p.prepareToPlay (48000, 512);
        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
        editor->setSize (SoireeEditor::kWidth, SoireeEditor::kHeight);
        p.setParam (p_play, 1.0f);
        p.rewind();
        runBlocks (p, 1500, offs, peak);
        for (int i = 0; i < 2; ++i) { juce::Thread::sleep (60); juce::Timer::callPendingTimersSynchronously(); }
        const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
        const auto file = out.getChildFile ("screen_bossa.png");
        file.deleteFile();
        juce::FileOutputStream stream (file);
        juce::PNGImageFormat().writeImageToStream (image, stream);
    }

    map.deleteFile();
    std::printf (failures == 0 ? "ALL PLUGIN TESTS PASSED\n" : "%d TEST(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
