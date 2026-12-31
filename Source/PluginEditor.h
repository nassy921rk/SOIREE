// 画面
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Art.h"
#include "KitView.h"

// ───── 色の一覧(色を変えるときはここだけ) ─────
namespace colour
{
    const juce::Colour woodDark   { 0xff1e0e07 };   // 壁の木目(暗いほう)
    const juce::Colour woodLight  { 0xff7a4323 };   // 壁の木目(明るいほう)
    const juce::Colour night      { 0xff1a0f09 };   // くぼみ
    const juce::Colour panel      { 0xd0180d07 };   // 板にかける暗いニス(木目が少し透ける)
    const juce::Colour panelHi    { 0xff4b2e1c };
    const juce::Colour line       { 0xff6e4a2e };
    const juce::Colour ivory      { 0xfff1e3c2 };   // 古い紙
    const juce::Colour ivoryDim   { 0xffdfcba0 };
    const juce::Colour ink        { 0xff2c190e };   // 紙の上の文字
    const juce::Colour inkDim     { 0xff86694a };
    const juce::Colour muted      { 0xffb4966f };
    const juce::Colour brass      { 0xffd4a752 };   // 真鍮
    const juce::Colour terracotta { 0xffa8402c };   // ワインレッドの革
    const juce::Colour sage       { 0xff93a06a };
    const juce::Colour slotColours[soi::kSlots] = { brass, juce::Colour (0xffc9694a), sage, juce::Colour (0xff8ea3b4), juce::Colour (0xffb88a96), juce::Colour (0xffcdb994) };
}

class SoireeLook final : public juce::LookAndFeel_V4
{
public:
    SoireeLook();
    juce::Font display (float size, bool italic = false) const;
    juce::Font sans (float size, bool medium = false) const;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return sans (13.0f); }
    juce::Font getPopupMenuFont() override { return sans (14.0f); }
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

private:
    juce::Typeface::Ptr serif, serifItalic, plain, medium;
};

// 外へドラッグすると MIDI ファイルを渡すボタン
class DragButton final : public juce::TextButton
{
public:
    std::function<juce::File()> makeFile;
    void mouseDown (const juce::MouseEvent& e) override { dragged = false; juce::TextButton::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        juce::TextButton::mouseDrag (e);
        if (! dragged && e.getDistanceFromDragStart() > 6 && makeFile)
        {
            const auto file = makeFile();
            if (file.existsAsFile())
            {
                dragged = true;
                juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
            }
        }
    }
    void clicked() override { if (! dragged && onTap) onTap(); }
    std::function<void()> onTap;
private:
    bool dragged = false;
};

// 打ち込みの升目
class GridView final : public juce::Component, public juce::SettableTooltipClient
{
public:
    GridView (SoireeProcessor& p, SoireeLook& l) : processor (p), look (l) {}
    static constexpr int kLabel = 132;
    int kRow = 23;   // 行が少ないときは少し高くする

    void rebuild();                 // 表示する楽器の行を作り直す
    void addLane (int inst);
    int getNumRows() const { return static_cast<int> (lanes.size()); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { lastPainted = { -1, -1 }; }

private:
    int columns() const;
    bool cellAt (juce::Point<int>, int& row, int& column) const;
    void setCell (int inst, int column, std::uint8_t value, bool undoable);

    SoireeProcessor& processor;
    SoireeLook& look;
    std::vector<int> lanes;
    std::array<std::uint64_t, soi::kSlots> extra {};   // 手で足した行
    std::uint8_t paintValue = 0;
    juce::Point<int> lastPainted { -1, -1 };
};

// 曲の流れ(区切りが横に並ぶ)
class SongView final : public juce::Component
{
public:
    SongView (SoireeProcessor& p, SoireeLook& l) : processor (p), look (l) {}
    int selected = 0;
    std::function<void()> onSelect;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    std::vector<juce::Rectangle<int>> blocks() const;
    SoireeProcessor& processor;
    SoireeLook& look;
};

class LibraryModel final : public juce::ListBoxModel
{
public:
    struct Row { juce::String title, detail; int index = -1; juce::File file; bool header = false; };
    std::vector<Row> rows;
    SoireeLook* look = nullptr;
    int current = -1;
    std::function<void (const Row&)> onPick;

    int getNumRows() override { return static_cast<int> (rows.size()); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override
    {
        if (row >= 0 && row < getNumRows() && ! rows[static_cast<size_t> (row)].header && onPick) onPick (rows[static_cast<size_t> (row)]);
    }
};

class SoireeEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int kWidth = 1200, kHeight = 910;

    explicit SoireeEditor (SoireeProcessor&);
    ~SoireeEditor() override;
    void paint (juce::Graphics&) override { }
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    struct Canvas final : public juce::Component
    {
        std::function<void (juce::Graphics&)> onPaint;
        void paint (juce::Graphics& g) override { if (onPaint) onPaint (g); }
    };

    enum Tab { tabGrooves = 0, tabPerc, tabSongs, tabMine, kNumTabs };

    void timerCallback() override;
    void paintCanvas (juce::Graphics&);
    void refresh();
    void fillLibrary();
    void pickLibrary (const LibraryModel::Row&);
    void editSection (const std::function<void (soi::Section&)>&);
    void setupButton (juce::TextButton&, const juce::String& text, juce::Rectangle<int>, std::function<void()>);
    void setupCombo (juce::ComboBox&, juce::Rectangle<int>, std::function<void()>);
    void addKnob (int param, juce::Rectangle<int>);
    void say (const juce::String& text) { notice = text; noticeTicks = 150; canvas.repaint(); }

    SoireeProcessor& processor;
    SoireeLook look;
    juce::Image background, sheen;
    Canvas canvas;
    juce::TooltipWindow tooltips { this, 600 };

    LibraryModel library;
    juce::ListBox list;
    juce::TextButton tabButtons[kNumTabs];
    juce::ComboBox categoryBox;
    int tab = tabGrooves;
    juce::TextButton useTempoButton, saveBeatButton, saveSongButton;
    juce::TextEditor nameBox;

    juce::TextButton playButton, rewindButton, loopButton, songButton;
    juce::Slider tempoSlider, swingSlider, volumeSlider;

    juce::TextButton slotButtons[soi::kSlots];
    juce::ComboBox divisionBox, barsBox, beatsBox, addBox;
    juce::TextButton clearButton, undoButton, copyButton;
    juce::Viewport gridPort;
    GridView grid;

    juce::ComboBox fillBox, everyBox;
    juce::TextButton fillButton, autoButton;
    DragButton dragFill, dragBeat, dragSong;

    KitView kit;

    SongView song;
    juce::ComboBox secSlot, secBars, secFill, secEvery, secLayer, secEnding;
    juce::TextButton secCrash, secChime, secAdd, secDup, secDel, secLeft, secRight;

    struct Knob { int param; std::unique_ptr<juce::Slider> slider; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment; };
    std::vector<Knob> knobs;
    juce::TextButton learnButton, seqButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tempoA, swingA, volumeA;

    bool useTempo = true;
    int frame = 0;
    int shownVersion = -1, shownTick = -2, shownSection = -2, shownProgress = -1, shownLearn = -2, noticeTicks = 0;
    bool shownRunning = false;
    juce::String notice;
};
