#include "PluginEditor.h"
#include <BinaryData.h>

using namespace soi;

namespace
{
juce::String utf8 (const char* t) { return juce::String::fromUTF8 (t); }

// 画面の区画
const juce::Rectangle<int> kHeader   { 0, 0, 1200, 84 };
const juce::Rectangle<int> kSide     { 14, 96, 246, 802 };
const juce::Rectangle<int> kStage    { 274, 88, 912, 208 };
const juce::Rectangle<int> kBeat     { 274, 304, 912, 274 };
const juce::Rectangle<int> kSongArea { 274, 586, 912, 194 };
const juce::Rectangle<int> kMix      { 274, 788, 912, 114 };
}

// ───────────── 見た目 ─────────────
SoireeLook::SoireeLook()
{
    serif       = juce::Typeface::createSystemTypefaceFor (BinaryData::Display_ttf, BinaryData::Display_ttfSize);
    serifItalic = juce::Typeface::createSystemTypefaceFor (BinaryData::DisplayItalic_ttf, BinaryData::DisplayItalic_ttfSize);
    plain       = juce::Typeface::createSystemTypefaceFor (BinaryData::Sans_ttf, BinaryData::Sans_ttfSize);
    medium      = juce::Typeface::createSystemTypefaceFor (BinaryData::SansMedium_ttf, BinaryData::SansMedium_ttfSize);

    setColour (juce::ComboBox::textColourId, colour::ivory);
    setColour (juce::PopupMenu::backgroundColourId, colour::ivory);
    setColour (juce::PopupMenu::textColourId, colour::ink);
    setColour (juce::PopupMenu::headerTextColourId, colour::terracotta);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colour::ink);
    setColour (juce::PopupMenu::highlightedTextColourId, colour::ivory);
    setColour (juce::TooltipWindow::backgroundColourId, colour::ivory);
    setColour (juce::TooltipWindow::textColourId, colour::ink);
    setColour (juce::Slider::textBoxTextColourId, colour::ivory);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ScrollBar::thumbColourId, colour::muted.withAlpha (0.6f));
    setColour (juce::TextEditor::backgroundColourId, colour::ivoryDim);
    setColour (juce::TextEditor::textColourId, colour::ink);
    setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::focusedOutlineColourId, colour::terracotta);
    setColour (juce::CaretComponent::caretColourId, colour::ink);
}

juce::Font SoireeLook::display (float size, bool italic) const
{
    return juce::Font (juce::FontOptions (italic ? serifItalic : serif).withHeight (size));
}
juce::Font SoireeLook::sans (float size, bool isMedium) const
{
    return juce::Font (juce::FontOptions (isMedium ? medium : plain).withHeight (size));
}
juce::Typeface::Ptr SoireeLook::getTypefaceForFont (const juce::Font& f)
{
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName()) return plain;
    return juce::LookAndFeel_V4::getTypefaceForFont (f);
}

void SoireeLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (2.0f);
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = a0 + pos * (a1 - a0);
    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r - 1, r - 1, 0, a0, a1, true);
    value.addCentredArc (c.x, c.y, r - 1, r - 1, 0, a0, angle, true);
    g.setColour (colour::line);
    g.strokePath (track, juce::PathStrokeType (1.6f));
    g.setColour (s.isEnabled() ? colour::brass.brighter (0.2f) : colour::muted);
    g.strokePath (value, juce::PathStrokeType (2.2f));
    const float inner = r - 4.5f, cap = inner * 0.66f;
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (c.x - inner + 1.5f, c.y - inner + 3.0f, inner * 2, inner * 2);
    g.setGradientFill ({ juce::Colour (0xff4a3d35), c.x - inner, c.y - inner, juce::Colour (0xff0c0806), c.x + inner, c.y + inner, false });
    g.fillEllipse (c.x - inner, c.y - inner, inner * 2, inner * 2);
    juce::ColourGradient top (colour::brass.brighter (0.7f), c.x - cap, c.y - cap, colour::brass.darker (0.8f), c.x + cap, c.y + cap, false);
    top.addColour (0.5, colour::brass);
    g.setGradientFill (top);
    g.fillEllipse (c.x - cap, c.y - cap, cap * 2, cap * 2);
    g.setColour (juce::Colour (0xfffff4da));
    g.drawLine ({ c.getPointOnCircumference (cap, angle), c.getPointOnCircumference (inner - 1.0f, angle) }, 2.4f);
    g.setColour (colour::ink);
    g.drawLine ({ c.getPointOnCircumference (cap * 0.25f, angle), c.getPointOnCircumference (cap - 1.0f, angle) }, 2.0f);
}

void SoireeLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const auto style = b.getProperties()["style"].toString();
    if (style == "play")
    {
        juce::ColourGradient face (on ? colour::terracotta.brighter (0.35f) : colour::brass.brighter (0.7f), r.getX(), r.getY(),
                                   on ? colour::terracotta.darker (0.6f) : colour::brass.darker (0.7f), r.getRight(), r.getBottom(), false);
        g.setGradientFill (face);
        g.fillEllipse (r);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawEllipse (r.reduced (3.5f), 1.2f);
        g.setColour (on ? colour::ivory : colour::ink);
        const auto c = r.getCentre();
        if (on) g.fillRect (juce::Rectangle<float> (13, 13).withCentre (c));
        else { juce::Path p; p.addTriangle (c.x - 5, c.y - 9, c.x - 5, c.y + 9, c.x + 10, c.y); g.fillPath (p); }
        return;
    }
    if (style == "tab")
    {
        if (on) { g.setColour (colour::ink); g.fillRect (r.removeFromBottom (2.0f)); }
        return;
    }
    if (style == "slot")
    {
        const auto col = colour::slotColours[static_cast<int> (b.getProperties()["slot"])];
        g.setColour (on ? col : colour::panelHi.brighter (over ? 0.1f : 0.0f));
        g.fillRoundedRectangle (r, 4.0f);
        if (! on) { g.setColour (col); g.fillRect (r.getX() + 9, r.getBottom() - 4, r.getWidth() - 18, 2.0f); }
        return;
    }
    const bool light = style == "light";   // 生成りの上
    if (on || style == "drag")
    {
        const auto base = on ? colour::brass : colour::ivory;
        g.setGradientFill ({ base.brighter (0.25f), 0, r.getY(), base.darker (on ? 0.35f : 0.18f), 0, r.getBottom(), false });
        g.fillRoundedRectangle (r, 4.0f);
    }
    else if (! light)
    {
        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.fillRoundedRectangle (r, 4.0f);
    }
    if (over || down) { g.setColour ((light ? colour::ink : colour::ivory).withAlpha (down ? 0.16f : 0.08f)); g.fillRoundedRectangle (r, 4.0f); }
    g.setColour (on ? colour::brass.darker (0.5f) : (light ? colour::ink.withAlpha (0.35f) : colour::brass.withAlpha (0.45f)));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void SoireeLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const auto style = b.getProperties()["style"].toString();
    if (style == "play") return;
    const bool on = b.getToggleState();
    if (style == "slot")
    {
        g.setColour (on ? colour::ink : colour::ivory);
        g.setFont (display (25.0f));
    }
    else
    {
        juce::Colour c = on ? colour::ink : colour::ivory;
        if (style == "drag") c = colour::ink;
        if (style == "light") c = colour::ink;
        if (style == "tab") c = on ? colour::ink : colour::inkDim;
        g.setColour (b.isEnabled() ? c : colour::muted);
        g.setFont (sans (style == "tab" ? 12.5f : 12.0f, true).withExtraKerningFactor (0.06f));
    }
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 0), juce::Justification::centred, 1);
}

void SoireeLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const bool light = box.getProperties()["style"].toString() == "light";
    const auto r = juce::Rectangle<int> (w, h).toFloat().reduced (0.5f);
    g.setColour (light ? colour::ivoryDim : colour::night);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (light ? colour::ink.withAlpha (0.25f) : colour::line);
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    juce::Path p;
    const float cx = static_cast<float> (w) - 11.0f, cy = static_cast<float> (h) * 0.5f;
    p.startNewSubPath (cx - 4, cy - 2); p.lineTo (cx, cy + 2); p.lineTo (cx + 4, cy - 2);
    g.setColour (light ? colour::ink : colour::brass);
    g.strokePath (p, juce::PathStrokeType (1.4f));
}

void SoireeLook::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (3, 0, box.getWidth() - 20, box.getHeight());
    label.setFont (sans (13.0f));
    label.setMinimumHorizontalScale (0.8f);
}

// ───────────── 升目 ─────────────
void GridView::rebuild()
{
    const int slot = processor.getLiveSlot();
    const auto& p = processor.getProject().slot[static_cast<size_t> (slot)];
    lanes.clear();
    for (int i = 0; i < kNumInst; ++i)
        if (p.uses (i) || ((extra[static_cast<size_t> (slot)] >> i) & 1u)) lanes.push_back (i);
    kRow = juce::jlimit (23, 32, 150 / juce::jmax (1, getNumRows()));
    setSize (getWidth(), juce::jmax (1, getNumRows()) * kRow);
    repaint();
}

void GridView::addLane (int inst)
{
    extra[static_cast<size_t> (processor.getLiveSlot())] |= std::uint64_t (1) << inst;
    rebuild();
}

int GridView::columns() const
{
    const auto& p = processor.getProject().slot[static_cast<size_t> (processor.getLiveSlot())];
    return p.beats * p.bars * p.division;
}

void GridView::paint (juce::Graphics& g)
{
    const int slot = processor.getLiveSlot();
    const auto& p = processor.getProject().slot[static_cast<size_t> (slot)];
    const int cols = columns(), step = kTicks / p.division, perBar = p.beats * p.division;
    const float cw = static_cast<float> (getWidth() - kLabel) / static_cast<float> (cols);
    const auto accent = colour::slotColours[slot];
    const int learn = processor.getLearnTarget();

    for (int row = 0; row < getNumRows(); ++row)
    {
        const int inst = lanes[static_cast<size_t> (row)];
        const float y = static_cast<float> (row * kRow);
        const bool muted = processor.isMuted (inst);

        g.setColour (row % 2 == 0 ? juce::Colours::white.withAlpha (0.018f) : juce::Colours::transparentBlack);
        g.fillRect (0.0f, y, static_cast<float> (getWidth()), static_cast<float> (kRow));

        if (learn == kLearnInstBase + inst) { g.setColour (colour::terracotta); g.fillRect (0.0f, y + 2, kLabel - 30.0f, kRow - 4.0f); }
        g.setColour (muted ? colour::muted.withAlpha (0.5f) : colour::ivory);
        g.setFont (look.sans (13.0f));
        g.drawText (kInst[inst].name, 10, static_cast<int> (y), kLabel - 42, kRow, juce::Justification::centredLeft);
        const juce::Rectangle<float> m (kLabel - 26.0f, y + 4.0f, 17.0f, kRow - 8.0f);
        g.setColour (muted ? colour::terracotta : colour::line);
        if (muted) g.fillRoundedRectangle (m, 3.0f); else g.drawRoundedRectangle (m, 3.0f, 1.0f);
        g.setColour (muted ? colour::ivory : colour::muted);
        g.setFont (look.sans (10.0f, true));
        g.drawText ("M", m.toNearestInt(), juce::Justification::centred);

        for (int c = 0; c < cols; ++c)
        {
            const float x = static_cast<float> (kLabel) + static_cast<float> (c) * cw;
            const juce::Rectangle<float> cell (x + 1.0f, y + 2.0f, cw - 2.0f, kRow - 4.0f);
            const bool beatStart = c % p.division == 0;
            g.setColour (beatStart ? colour::panelHi.withAlpha (0.9f) : juce::Colours::black.withAlpha (0.42f));
            g.fillRoundedRectangle (cell, 2.5f);

            // この升の中に音があるか(升より細かい位置の音も見えるように)
            for (int t = 0; t < step; ++t)
            {
                const auto v = p.cell[inst][c * step + t];
                if (v == 0) continue;
                const int level = cellLevel (v), art = cellArt (v);
                const float h = cell.getHeight() * (level == 1 ? 0.42f : level == 2 ? 0.72f : 1.0f);
                auto mark = cell.withTrimmedTop (cell.getHeight() - h);
                if (t > 0) mark = mark.withTrimmedLeft (cell.getWidth() * static_cast<float> (t) / static_cast<float> (step));
                const auto col = (kInst[inst].group == gPerc || kInst[inst].group == gExtra) ? colour::sage.brighter (0.2f) : accent;
                g.setColour (muted ? colour::muted.withAlpha (0.35f) : col.withAlpha (level == 1 ? 0.7f : 1.0f));
                if (art == artLong)
                {
                    g.fillRoundedRectangle (cell.withTrimmedTop (cell.getHeight() * 0.28f).withTrimmedBottom (cell.getHeight() * 0.28f), 4.0f);
                    g.setColour (colour::night);
                    juce::Path wave;
                    wave.startNewSubPath (cell.getX() + 2, cell.getCentreY());
                    wave.quadraticTo (cell.getCentreX(), cell.getCentreY() - 5, cell.getRight() - 2, cell.getCentreY());
                    g.strokePath (wave, juce::PathStrokeType (1.2f));
                }
                else
                    g.fillRoundedRectangle (mark, 2.5f);
                if (art != artNone && art != artLong && cell.getWidth() > 9)
                {
                    g.setColour (colour::ivory);
                    g.setFont (look.sans (10.0f, true));
                    g.drawText (art == artFlam ? "f" : art == artDrag ? "d" : art == artDouble ? "2" : "3", cell.toNearestInt(), juce::Justification::centredTop);
                }
                break;
            }
        }
    }

    // 拍と小節の線
    for (int c = 0; c <= cols; c += p.division)
    {
        const float x = static_cast<float> (kLabel) + static_cast<float> (c) * cw;
        const bool bar = c % perBar == 0;
        g.setColour (bar ? colour::ivory.withAlpha (0.45f) : colour::line.withAlpha (0.8f));
        g.fillRect (x - 0.5f, 0.0f, bar ? 1.4f : 1.0f, static_cast<float> (getNumRows() * kRow));
    }

    // いま鳴っている場所
    const int tick = processor.shownTick.load();
    if (tick >= 0 && processor.shownSlot.load() == slot)
    {
        const int at = (processor.shownPatternBar.load() % p.bars) * p.ticksPerBar() + tick;
        const float x = static_cast<float> (kLabel) + static_cast<float> (at / step) * cw;
        g.setColour (colour::ivory.withAlpha (0.16f));
        g.fillRect (x, 0.0f, cw, static_cast<float> (getNumRows() * kRow));
    }

    if (getNumRows() == 0)
    {
        g.setColour (colour::muted);
        g.setFont (look.display (20.0f, true));
        g.drawText ("Empty. Pick a groove on the left, or add an instrument.", getLocalBounds(), juce::Justification::centred);
    }
}

bool GridView::cellAt (juce::Point<int> pt, int& row, int& column) const
{
    row = pt.y / kRow;
    if (row < 0 || row >= getNumRows() || pt.x < kLabel || pt.x >= getWidth()) return false;
    column = (pt.x - kLabel) * columns() / (getWidth() - kLabel);
    return column >= 0 && column < columns();
}

void GridView::setCell (int inst, int column, std::uint8_t value, bool undoable)
{
    const int slot = processor.getLiveSlot();
    const int step = kTicks / processor.getProject().slot[static_cast<size_t> (slot)].division;
    processor.edit ([&] (Project& pr)
    {
        auto& p = pr.slot[static_cast<size_t> (slot)];
        for (int t = 0; t < step; ++t) p.cell[inst][column * step + t] = 0;
        p.cell[inst][column * step] = value;
    }, undoable);
    extra[static_cast<size_t> (slot)] |= std::uint64_t (1) << inst;   // 全部消しても行は残す
    repaint();
}

void GridView::mouseDown (const juce::MouseEvent& e)
{
    const int row = e.y / kRow;
    if (row < 0 || row >= getNumRows()) return;
    const int inst = lanes[static_cast<size_t> (row)];

    if (e.x < kLabel)
    {
        if (e.x >= kLabel - 30) { processor.toggleMute (inst); return; }
        if (processor.getLearnTarget() >= 0) processor.setLearnTarget (kLearnInstBase + inst);
        else processor.audition (inst);
        repaint();
        return;
    }

    int r = 0, column = 0;
    if (! cellAt (e.getPosition(), r, column)) return;
    const int slot = processor.getLiveSlot();
    const auto& p = processor.getProject().slot[static_cast<size_t> (slot)];
    const int step = kTicks / p.division;
    std::uint8_t current = 0;
    for (int t = 0; t < step && current == 0; ++t) current = p.cell[inst][column * step + t];

    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu menu;
        menu.setLookAndFeel (&look);
        menu.addSectionHeader ("Strength");
        const char* levels[] = { "Soft (ghost)", "Medium", "Accent" };
        for (int l = 1; l <= 3; ++l) menu.addItem (l, levels[l - 1], true, cellLevel (current) == l);
        menu.addSectionHeader ("Touch");
        for (int a = 0; a < kNumArts; ++a)
            if (a != artLong || inst == i_swirl) menu.addItem (10 + a, kArtNames[a], true, current != 0 && cellArt (current) == a);
        menu.addSeparator();
        menu.addItem (100, "Remove");
        juce::Component::SafePointer<GridView> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options(), [safe, inst, column, current, slot] (int result)
        {
            if (safe == nullptr || result == 0 || safe->processor.getLiveSlot() != slot) return;
            const int level = current != 0 ? cellLevel (current) : 2;
            const int art = current != 0 ? cellArt (current) : (inst == i_swirl ? artLong : artNone);
            if (result == 100) safe->setCell (inst, column, 0, true);
            else if (result < 10) safe->setCell (inst, column, cellMake (result, art), true);
            else safe->setCell (inst, column, cellMake (level, result - 10), true);
        });
        return;
    }

    // 左クリック: なし → 中 → 強 → 弱 → なし
    const int art = current != 0 ? cellArt (current) : (inst == i_swirl ? artLong : artNone);
    const int level = cellLevel (current);
    paintValue = level == 0 ? cellMake (2, art) : level == 2 ? cellMake (3, art) : level == 3 ? cellMake (1, art) : std::uint8_t (0);
    setCell (inst, column, paintValue, true);
    lastPainted = { column, row };
}

void GridView::mouseDrag (const juce::MouseEvent& e)
{
    int row = 0, column = 0;
    if (e.mods.isPopupMenu() || lastPainted.x < 0 || ! cellAt (e.getPosition(), row, column)) return;
    if (row != lastPainted.y || column == lastPainted.x) return;
    setCell (lanes[static_cast<size_t> (row)], column, paintValue, false);
    lastPainted.x = column;
}

// ───────────── 曲の流れ ─────────────
std::vector<juce::Rectangle<int>> SongView::blocks() const
{
    const auto& song = processor.getProject().song;
    std::vector<juce::Rectangle<int>> out;
    if (song.count == 0) return out;
    const int gap = 3, minW = juce::jmin (54, (getWidth() - gap * song.count) / song.count);
    const int spare = juce::jmax (0, getWidth() - (minW + gap) * song.count);
    const int total = juce::jmax (1, song.totalBars());
    int x = 0, acc = 0;
    for (int i = 0; i < song.count; ++i)
    {
        const int bars = song.sections[static_cast<size_t> (i)].bars;
        const int w = minW + spare * (acc + bars) / total - spare * acc / total;
        acc += bars;
        out.push_back ({ x, 0, w, getHeight() });
        x += w + gap;
    }
    return out;
}

void SongView::paint (juce::Graphics& g)
{
    const auto& pr = processor.getProject();
    const auto rects = blocks();
    const int playing = processor.shownSection.load();
    for (int i = 0; i < static_cast<int> (rects.size()); ++i)
    {
        const auto& s = pr.song.sections[static_cast<size_t> (i)];
        auto r = rects[static_cast<size_t> (i)].toFloat();
        const auto col = colour::slotColours[s.slot];
        g.setColour (i == selected ? col : col.withMultipliedSaturation (0.8f).interpolatedWith (colour::panel, 0.62f));
        g.fillRoundedRectangle (r, 4.0f);
        const auto text = i == selected ? colour::ink : colour::ivory;

        auto inner = rects[static_cast<size_t> (i)].reduced (5, 3);
        auto top = inner.removeFromTop (28);
        g.setColour (text);
        g.setFont (look.display (28.0f));
        g.drawText (kSlotNames[s.slot], top, juce::Justification::centredLeft);
        g.setFont (look.sans (11.0f));
        g.drawText (juce::String (s.bars), top, juce::Justification::centredRight);
        juce::String marks;
        if (s.crash) marks << "crash ";
        if (s.chime) marks << "chime ";
        if (s.layer != layFull) marks << kLayerNames[s.layer];
        g.setFont (look.sans (10.0f));
        g.drawText (marks, inner.removeFromTop (13), juce::Justification::centredLeft, true);
        juce::String tail = s.ending == 1 ? "break" : s.ending == 2 ? "END" : (s.fill >= 0 ? juce::String (fills()[static_cast<size_t> (s.fill)].name) : juce::String());
        g.setFont (look.display (13.0f, true));
        g.drawText (tail, inner.removeFromBottom (15), juce::Justification::centredRight, true);

        if (i == playing)
        {
            const float progress = (static_cast<float> (processor.shownBarInSection.load())) / static_cast<float> (s.bars);
            g.setColour (colour::ivory);
            g.drawRoundedRectangle (r.reduced (1.0f), 4.0f, 2.0f);
            g.fillRect (r.getX() + 4, r.getBottom() - 4, (r.getWidth() - 8) * juce::jmin (1.0f, progress + 1.0f / static_cast<float> (s.bars)), 2.0f);
        }
    }
    if (rects.empty())
    {
        g.setColour (colour::muted);
        g.setFont (look.display (19.0f, true));
        g.drawText ("No sections yet. Press + ADD to start your song.", getLocalBounds(), juce::Justification::centred);
    }
}

void SongView::mouseDown (const juce::MouseEvent& e)
{
    const auto rects = blocks();
    for (int i = 0; i < static_cast<int> (rects.size()); ++i)
        if (rects[static_cast<size_t> (i)].contains (e.getPosition()))
        {
            selected = i;
            if (onSelect) onSelect();
            repaint();
        }
}

// ───────────── 一覧 ─────────────
void LibraryModel::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool)
{
    if (row < 0 || row >= getNumRows() || look == nullptr) return;
    const auto& r = rows[static_cast<size_t> (row)];
    if (r.header)
    {
        g.setColour (colour::terracotta);
        g.setFont (look->display (17.0f, true));
        g.drawText (r.title, 14, 0, w - 20, h - 1, juce::Justification::bottomLeft);
        return;
    }
    const bool on = r.index >= 0 && r.index == current;
    if (on) { g.setColour (colour::ink); g.fillRoundedRectangle (6.0f, 1.0f, static_cast<float> (w) - 14.0f, static_cast<float> (h) - 2.0f, 4.0f); }
    g.setColour (on ? colour::ivory : colour::ink);
    g.setFont (look->sans (13.5f));
    g.drawText (r.title, 16, 0, w - 74, h, juce::Justification::centredLeft, true);
    g.setColour (on ? colour::ivoryDim : colour::inkDim);
    g.setFont (look->sans (11.0f));
    g.drawText (r.detail, w - 68, 0, 52, h, juce::Justification::centredRight);
}

// ───────────── 画面全体 ─────────────
SoireeEditor::SoireeEditor (SoireeProcessor& p)
    : AudioProcessorEditor (p), processor (p), grid (p, look), kit (p, look), song (p, look)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);
    canvas.setBounds (0, 0, kWidth, kHeight);
    canvas.onPaint = [this] (juce::Graphics& g) { paintCanvas (g); };
    canvas.addMouseListener (this, false);

    background = art::wood (kWidth, kHeight, 1.6f, colour::woodDark, colour::woodLight, 92.0f, 41);
    sheen = art::wood (kSide.getWidth(), kSide.getHeight(), 1.6f, colour::ivoryDim, colour::ivory.brighter (0.2f), 802.0f, 8);

    kit.setBounds (kStage.reduced (6, 2));
    kit.setTooltip ("Click a drum or cymbal to hear it");
    canvas.addAndMakeVisible (kit);

    // ── 左: 一覧 ──
    const char* tabNames[] = { "GROOVES", "PERC", "SONGS", "MINE" };
    for (int i = 0; i < kNumTabs; ++i)
    {
        setupButton (tabButtons[i], tabNames[i], { 20 + i * 58, 104, 58, 28 }, [this, i] { tab = i; categoryBox.setSelectedId (1, juce::dontSendNotification); fillLibrary(); });
        tabButtons[i].getProperties().set ("style", "tab");
    }
    categoryBox.getProperties().set ("style", "light");
    categoryBox.setColour (juce::ComboBox::textColourId, colour::ink);
    setupCombo (categoryBox, { 26, 140, 222, 26 }, [this] { fillLibrary(); });
    library.look = &look;
    library.onPick = [this] (const LibraryModel::Row& r) { pickLibrary (r); };
    list.setModel (&library);
    list.setRowHeight (25);
    list.setBounds (18, 172, 238, 632);
    canvas.addAndMakeVisible (list);

    setupButton (useTempoButton, "USE PRESET TEMPO", { 26, 812, 222, 22 }, [this] { useTempo = ! useTempo; useTempoButton.setToggleState (useTempo, juce::dontSendNotification); });
    useTempoButton.setToggleState (true, juce::dontSendNotification);
    useTempoButton.getProperties().set ("style", "light");
    nameBox.setBounds (26, 840, 222, 22);
    nameBox.setTextToShowWhenEmpty ("name to save...", colour::inkDim);
    nameBox.setFont (look.sans (13.0f));
    nameBox.setIndents (8, 3);
    canvas.addAndMakeVisible (nameBox);
    auto save = [this] (bool whole)
    {
        auto name = nameBox.getText().trim();
        if (name.isEmpty()) name = juce::Time::getCurrentTime().formatted (whole ? "song %m-%d %H%M" : "beat %m-%d %H%M");
        const bool ok = whole ? processor.saveSong (name) : processor.saveBeat (name);
        say (ok ? "Saved: " + name : juce::String ("Could not save"));
        tab = tabMine;
        fillLibrary();
    };
    setupButton (saveBeatButton, "SAVE BEAT", { 26, 867, 108, 20 }, [save] { save (false); });
    setupButton (saveSongButton, "SAVE SONG", { 140, 867, 108, 20 }, [save] { save (true); });
    for (auto* b : { &saveBeatButton, &saveSongButton }) b->getProperties().set ("style", "light");

    // ── 上: 再生 ──
    setupButton (playButton, {}, { 318, 18, 48, 48 }, [this] { processor.setParam (p_play, processor.getParam (p_play) > 0.5f ? 0.0f : 1.0f); });
    playButton.getProperties().set ("style", "play");
    setupButton (rewindButton, "TOP", { 376, 29, 44, 26 }, [this] { processor.rewind(); });
    rewindButton.setTooltip ("Back to the first bar");
    setupButton (loopButton, "LOOP BEAT", { 436, 29, 90, 26 }, [this] { processor.setParam (p_songMode, 0.0f); });
    setupButton (songButton, "PLAY SONG", { 529, 29, 90, 26 }, [this] { processor.setParam (p_songMode, 1.0f); });
    loopButton.setTooltip ("Repeat the selected beat (A-F)");
    songButton.setTooltip ("Play the song timeline below");

    auto bar = [this] (juce::Slider& s, int param, juce::Rectangle<int> r, std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& a)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setBounds (r);
        canvas.addAndMakeVisible (s);
        a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.state, kParams[param].id, s);
        s.addMouseListener (this, false);
        s.getProperties().set ("param", param);
    };
    bar (tempoSlider, p_tempo, { 900, 20, 44, 44 }, tempoA);
    bar (swingSlider, p_swing, { 1010, 20, 44, 44 }, swingA);
    bar (volumeSlider, p_volume, { 1112, 20, 44, 44 }, volumeA);

    // ── ビート ──
    for (int i = 0; i < kSlots; ++i)
    {
        setupButton (slotButtons[i], kSlotNames[i], { 292 + i * 46, 314, 42, 34 }, [this, i]
        {
            processor.setLiveSlot (i);
        });
        slotButtons[i].getProperties().set ("style", "slot");
        slotButtons[i].getProperties().set ("slot", i);
    }
    auto editSlot = [this] (const std::function<void (Pattern&)>& fn)
    {
        const auto s = static_cast<size_t> (processor.getLiveSlot());
        processor.edit ([&] (Project& pr) { fn (pr.slot[s]); });
    };
    divisionBox.addItem ("8th", 2); divisionBox.addItem ("Triplet", 3); divisionBox.addItem ("16th", 4); divisionBox.addItem ("16th triplet", 6);
    setupCombo (divisionBox, { 782, 356, 108, 24 }, [this, editSlot] { const int d = divisionBox.getSelectedId(); if (d > 0) editSlot ([d] (Pattern& pt) { pt.division = d; }); });
    for (int i = 1; i <= kMaxBars; ++i) barsBox.addItem (juce::String (i) + (i == 1 ? " bar" : " bars"), i);
    setupCombo (barsBox, { 896, 356, 76, 24 }, [this, editSlot]
    {
        const int n = barsBox.getSelectedId();
        if (n > 0) editSlot ([n] (Pattern& pt)
        {
            // 長くするときは、いまの中身を繰り返す
            const int old = pt.length();
            pt.bars = n;
            for (int i = 0; i < kNumInst; ++i)
                for (int t = old; t < pt.length(); ++t) pt.cell[i][t] = pt.cell[i][t % old];
        });
    });
    for (int i = 3; i <= kMaxBeats; ++i) beatsBox.addItem (juce::String (i) + "/4", i);
    setupCombo (beatsBox, { 978, 356, 62, 24 }, [this, editSlot] { const int n = beatsBox.getSelectedId(); if (n > 0) editSlot ([n] (Pattern& pt) { pt.beats = n; }); });
    for (int group = 0; group < kNumGroups; ++group)
    {
        addBox.addSectionHeading (kGroupNames[group]);
        for (int i = 0; i < kNumInst; ++i)
            if (kInst[i].group == group) addBox.addItem (kInst[i].name, i + 1);
    }
    addBox.setTextWhenNothingSelected ("+ Instrument");
    setupCombo (addBox, { 1046, 356, 130, 24 }, [this]
    {
        const int id = addBox.getSelectedId();
        if (id <= 0) return;
        grid.addLane (id - 1);
        processor.audition (id - 1);
        addBox.setSelectedId (0, juce::dontSendNotification);
        gridPort.setViewPosition (0, grid.getHeight());
    });
    setupButton (undoButton, "UNDO", { 1004, 318, 52, 24 }, [this] { if (! processor.undo()) say ("Nothing to undo"); });
    setupButton (copyButton, "COPY TO...", { 1060, 318, 68, 24 }, [this]
    {
        juce::PopupMenu menu;
        menu.setLookAndFeel (&look);
        const int from = processor.getLiveSlot();
        for (int i = 0; i < kSlots; ++i) if (i != from) menu.addItem (i + 1, juce::String ("Copy this beat to ") + kSlotNames[i]);
        juce::Component::SafePointer<SoireeEditor> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (copyButton), [safe, from] (int result)
        {
            if (safe == nullptr || result <= 0) return;
            const auto to = static_cast<size_t> (result - 1), f = static_cast<size_t> (from);
            safe->processor.edit ([&] (Project& pr) { pr.slot[to] = pr.slot[f]; pr.groove[to] = pr.groove[f]; pr.perc[to] = pr.perc[f]; });
            safe->processor.setLiveSlot (static_cast<int> (to));
        });
    });
    setupButton (clearButton, "CLEAR", { 1132, 318, 46, 24 }, [this]
    {
        const auto s = static_cast<size_t> (processor.getLiveSlot());
        processor.edit ([s] (Project& pr) { pr.slot[s].clear(); pr.groove[s] = -1; pr.perc[s] = -1; });
    });

    gridPort.setViewedComponent (&grid, false);
    gridPort.setScrollBarsShown (true, false);
    gridPort.setScrollBarThickness (8);
    gridPort.setBounds (284, 386, 894, 152);
    grid.setSize (884, 152);
    grid.setTooltip ("Click: medium > accent > soft > off.  Right-click: flam, drag, double...  Click a name to hear it.");
    canvas.addAndMakeVisible (gridPort);

    // フィル
    const auto& allFills = fills();
    juce::String category;
    for (int i = 0; i < static_cast<int> (allFills.size()); ++i)
    {
        if (category != allFills[static_cast<size_t> (i)].category)
        {
            category = allFills[static_cast<size_t> (i)].category;
            fillBox.addSectionHeading (category);
            secFill.addSectionHeading (category);
        }
        fillBox.addItem (allFills[static_cast<size_t> (i)].name, i + 1);
        secFill.addItem (allFills[static_cast<size_t> (i)].name, i + 1);
    }
    fillBox.setSelectedId (1, juce::dontSendNotification);
    setupCombo (fillBox, { 336, 544, 170, 26 }, [this]
    {
        if (autoButton.getToggleState())
        {
            const int f = fillBox.getSelectedId() - 1;
            processor.edit ([f] (Project& pr) { pr.loopFill = f; });
        }
    });
    setupButton (fillButton, "FILL NOW", { 512, 544, 82, 26 }, [this]
    {
        if (processor.getParam (p_songMode) > 0.5f) { say ("FILL NOW works in LOOP BEAT mode"); return; }
        if (! processor.running) { say ("Press play first, then FILL NOW"); return; }
        processor.playFill (fillBox.getSelectedId() - 1);
    });
    fillButton.setTooltip ("Play this fill at the end of the current bar (while looping)");
    setupButton (autoButton, "AUTO EVERY", { 604, 544, 94, 26 }, [this]
    {
        const bool on = processor.getProject().loopFill < 0;
        const int f = fillBox.getSelectedId() - 1;
        processor.edit ([on, f] (Project& pr) { pr.loopFill = on ? f : -1; });
    });
    for (int n : { 2, 4, 8, 16 }) everyBox.addItem (juce::String (n) + " bars", n);
    setupCombo (everyBox, { 702, 544, 76, 26 }, [this] { const int n = everyBox.getSelectedId(); if (n > 0) processor.edit ([n] (Project& pr) { pr.loopEvery = n; }); });

    auto dragSetup = [this] (DragButton& b, const juce::String& text, juce::Rectangle<int> r, SoireeProcessor::Export what)
    {
        b.setButtonText (text);
        b.setBounds (r);
        b.getProperties().set ("style", "drag");
        b.setTooltip ("Drag into a DAW track. Click to save to the desktop.");
        b.makeFile = [this, what]
        {
            return processor.exportMidi (what, juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("SOIREE"), fillBox.getSelectedId() - 1);
        };
        b.onTap = [this, what]
        {
            const auto file = processor.exportMidi (what, juce::File::getSpecialLocation (juce::File::userDesktopDirectory), fillBox.getSelectedId() - 1);
            say (file.existsAsFile() ? "Saved to desktop: " + file.getFileName() : juce::String ("Could not save"));
        };
        canvas.addAndMakeVisible (b);
    };
    dragSetup (dragFill, "DRAG FILL MIDI", { 942, 544, 112, 26 }, SoireeProcessor::Export::fill);
    dragSetup (dragBeat, "DRAG BEAT MIDI", { 1062, 544, 116, 26 }, SoireeProcessor::Export::beat);
    dragSetup (dragSong, "DRAG SONG MIDI", { 1062, 592, 116, 24 }, SoireeProcessor::Export::song);

    // ── 曲 ──
    song.setBounds (292, 620, 886, 84);
    song.onSelect = [this] { refresh(); };
    canvas.addAndMakeVisible (song);

    for (int i = 0; i < kSlots; ++i) secSlot.addItem (juce::String ("Beat ") + kSlotNames[i], i + 1);
    setupCombo (secSlot, { 292, 722, 82, 24 }, [this] { const int v = secSlot.getSelectedId() - 1; if (v >= 0) editSection ([v] (Section& s) { s.slot = v; }); });
    for (int n : { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64 }) secBars.addItem (juce::String (n) + (n == 1 ? " bar" : " bars"), n);
    setupCombo (secBars, { 380, 722, 82, 24 }, [this] { const int v = secBars.getSelectedId(); if (v > 0) editSection ([v] (Section& s) { s.bars = v; }); });
    secFill.addItem ("No fill", 1000);
    setupCombo (secFill, { 468, 722, 160, 24 }, [this]
    {
        const int id = secFill.getSelectedId();
        if (id > 0) editSection ([id] (Section& s) { s.fill = id == 1000 ? -1 : id - 1; });
    });
    secEvery.addItem ("End only", 1000); secEvery.addItem ("Also every 2", 2); secEvery.addItem ("Also every 4", 4); secEvery.addItem ("Also every 8", 8);
    setupCombo (secEvery, { 634, 722, 116, 24 }, [this] { const int id = secEvery.getSelectedId(); if (id > 0) editSection ([id] (Section& s) { s.every = id == 1000 ? 0 : id; }); });
    for (int i = 0; i < kNumLayers; ++i) secLayer.addItem (kLayerNames[i], i + 1);
    setupCombo (secLayer, { 756, 722, 124, 24 }, [this] { const int v = secLayer.getSelectedId() - 1; if (v >= 0) editSection ([v] (Section& s) { s.layer = v; }); });
    secEnding.addItem ("Keep going", 1); secEnding.addItem ("Break (stop)", 2); secEnding.addItem ("Final hit", 3);
    setupCombo (secEnding, { 886, 722, 116, 24 }, [this] { const int v = secEnding.getSelectedId() - 1; if (v >= 0) editSection ([v] (Section& s) { s.ending = v; }); });
    setupButton (secCrash, "CRASH IN", { 1010, 722, 80, 24 }, [this] { editSection ([] (Section& s) { s.crash = ! s.crash; }); });
    setupButton (secChime, "CHIME IN", { 1096, 722, 82, 24 }, [this] { editSection ([] (Section& s) { s.chime = ! s.chime; }); });

    setupButton (secAdd, "+ ADD", { 292, 752, 76, 22 }, [this]
    {
        const int at = song.selected, slot = processor.getLiveSlot();
        processor.edit ([&] (Project& pr)
        {
            auto& so = pr.song;
            if (so.count >= kMaxSections) return;
            const int to = so.count == 0 ? 0 : juce::jlimit (0, so.count, at + 1);
            for (int i = so.count; i > to; --i) so.sections[static_cast<size_t> (i)] = so.sections[static_cast<size_t> (i - 1)];
            Section s; s.slot = slot;
            so.sections[static_cast<size_t> (to)] = s;
            ++so.count;
            song.selected = to;
        });
    });
    secAdd.setTooltip ("Add a section that plays the selected beat");
    setupButton (secDup, "DUPLICATE", { 374, 752, 88, 22 }, [this]
    {
        const int at = song.selected;
        processor.edit ([&] (Project& pr)
        {
            auto& so = pr.song;
            if (so.count >= kMaxSections || at >= so.count) return;
            for (int i = so.count; i > at; --i) so.sections[static_cast<size_t> (i)] = so.sections[static_cast<size_t> (i - 1)];
            ++so.count;
            song.selected = at + 1;
        });
    });
    setupButton (secDel, "DELETE", { 468, 752, 70, 22 }, [this]
    {
        const int at = song.selected;
        processor.edit ([&] (Project& pr)
        {
            auto& so = pr.song;
            if (at >= so.count) return;
            for (int i = at; i + 1 < so.count; ++i) so.sections[static_cast<size_t> (i)] = so.sections[static_cast<size_t> (i + 1)];
            --so.count;
            song.selected = juce::jmax (0, juce::jmin (at, so.count - 1));
        });
    });
    auto move = [this] (int dir)
    {
        const int at = song.selected, to = at + dir;
        if (to < 0 || to >= processor.getProject().song.count) return;
        processor.edit ([&] (Project& pr) { std::swap (pr.song.sections[static_cast<size_t> (at)], pr.song.sections[static_cast<size_t> (to)]); song.selected = to; });
    };
    setupButton (secLeft, "< MOVE", { 544, 752, 70, 22 }, [move] { move (-1); });
    setupButton (secRight, "MOVE >", { 620, 752, 70, 22 }, [move] { move (1); });

    // ── つまみ ──
    const int order[] = { p_kickLevel, p_snareLevel, p_hatLevel, p_rideLevel, p_tomLevel, p_percLevel, p_extraLevel,
                          p_roomMix, p_roomSize, p_warmth, p_tape, p_vinyl, p_width,
                          p_human, p_comp, p_softness };
    for (int i = 0; i < 16; ++i)
    {
        const int group = i < 7 ? 0 : i < 13 ? 1 : 2;
        addKnob (order[i], { 290 + i * 51 + group * 12, 808, 51, 68 });
    }
    setupButton (learnButton, "MIDI LEARN", { 1068, 877, 108, 19 }, [this]
    {
        processor.setLearnTarget (processor.getLearnTarget() >= 0 ? -1 : 0);
        if (processor.getLearnTarget() >= 0) say ("Click a knob or an instrument name, then move a control / hit a pad");
    });
    learnButton.setTooltip ("Right-click a knob to remove its MIDI assignment");
    setupButton (seqButton, "SEQ SOUND", { 964, 877, 98, 19 }, [this] { processor.setParam (p_seqSound, processor.getParam (p_seqSound) > 0.5f ? 0.0f : 1.0f); });
    seqButton.setTooltip ("Turn off when your DAW plays the dragged MIDI, to avoid double hits");

    fillLibrary();
    refresh();

    setResizable (true, true);
    setResizeLimits (kWidth * 6 / 10, kHeight * 6 / 10, kWidth * 2, kHeight * 2);
    getConstrainer()->setFixedAspectRatio (static_cast<double> (kWidth) / kHeight);
    double scale = 1.0;
    if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        scale = juce::jlimit (0.6, 1.0, juce::jmin ((display->userBounds.getWidth() - 40.0) / kWidth, (display->userBounds.getHeight() - 90.0) / kHeight));
    setSize (juce::roundToInt (kWidth * scale), juce::roundToInt (kHeight * scale));
    startTimerHz (30);
}

SoireeEditor::~SoireeEditor()
{
    stopTimer();
    processor.setLearnTarget (-1);
    list.setModel (nullptr);
    setLookAndFeel (nullptr);
}

void SoireeEditor::resized()
{
    canvas.setTransform (juce::AffineTransform::scale (static_cast<float> (getWidth()) / kWidth));
}

void SoireeEditor::setupButton (juce::TextButton& b, const juce::String& text, juce::Rectangle<int> r, std::function<void()> fn)
{
    b.setButtonText (text);
    b.setBounds (r);
    b.onClick = std::move (fn);
    canvas.addAndMakeVisible (b);
}

void SoireeEditor::setupCombo (juce::ComboBox& c, juce::Rectangle<int> r, std::function<void()> fn)
{
    c.setBounds (r);
    c.onChange = std::move (fn);
    canvas.addAndMakeVisible (c);
}

void SoireeEditor::addKnob (int param, juce::Rectangle<int> r)
{
    Knob k;
    k.param = param;
    k.slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
    k.slider->setBounds (r.getX() + 5, r.getY(), r.getWidth() - 10, r.getWidth() - 10);
    k.slider->setPopupDisplayEnabled (true, false, this);
    k.slider->getProperties().set ("param", param);
    k.slider->addMouseListener (this, false);
    canvas.addAndMakeVisible (*k.slider);
    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.state, kParams[param].id, *k.slider);
    knobs.push_back (std::move (k));
}

// つまみのクリック(MIDI LEARN)
void SoireeEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto& props = e.eventComponent->getProperties();
    if (! props.contains ("param")) return;
    const int param = static_cast<int> (props["param"]);
    if (e.mods.isPopupMenu()) { processor.getMidiMap().removeParam (param); say ("MIDI assignment removed"); }
    else if (processor.getLearnTarget() >= 0)
    {
        processor.setLearnTarget (param);
        say (juce::String ("Learning: ") + kParams[param].label);
    }
}

void SoireeEditor::editSection (const std::function<void (Section&)>& fn)
{
    const int at = song.selected;
    if (at < 0 || at >= processor.getProject().song.count) return;
    processor.edit ([&] (Project& pr) { fn (pr.song.sections[static_cast<size_t> (at)]); });
}

void SoireeEditor::fillLibrary()
{
    for (int i = 0; i < kNumTabs; ++i) tabButtons[i].setToggleState (i == tab, juce::dontSendNotification);
    const int chosen = juce::jmax (1, categoryBox.getSelectedId());
    juce::StringArray categories;
    if (tab == tabGrooves) for (const auto& g : grooves()) categories.addIfNotAlreadyThere (g.category);
    if (tab == tabPerc) for (const auto& g : percLayers()) categories.addIfNotAlreadyThere (g.category);
    categoryBox.clear (juce::dontSendNotification);
    categoryBox.addItem (tab == tabSongs ? "Full song starters" : tab == tabMine ? "My songs and beats" : "All styles", 1);
    for (int i = 0; i < categories.size(); ++i) categoryBox.addItem (categories[i], i + 2);
    categoryBox.setSelectedId (chosen <= categories.size() + 1 ? chosen : 1, juce::dontSendNotification);
    const auto only = categoryBox.getSelectedId() > 1 ? categories[categoryBox.getSelectedId() - 2] : juce::String();

    library.rows.clear();
    juce::String last;
    auto header = [&] (const juce::String& text) { if (text != last) { last = text; library.rows.push_back ({ text, {}, -1, {}, true }); } };
    if (tab == tabGrooves)
        for (int i = 0; i < static_cast<int> (grooves().size()); ++i)
        {
            const auto& g = grooves()[static_cast<size_t> (i)];
            if (only.isNotEmpty() && only != g.category) continue;
            header (g.category);
            library.rows.push_back ({ g.name, juce::String (g.tempo), i, {}, false });
        }
    if (tab == tabPerc)
    {
        library.rows.push_back ({ "Remove percussion layer", {}, -2, {}, false });
        for (int i = 0; i < static_cast<int> (percLayers().size()); ++i)
        {
            const auto& g = percLayers()[static_cast<size_t> (i)];
            if (only.isNotEmpty() && only != g.category) continue;
            header (g.category);
            library.rows.push_back ({ g.name, {}, i, {}, false });
        }
    }
    if (tab == tabSongs)
    {
        header ("Song starters");
        for (int i = 0; i < static_cast<int> (songTemplates().size()); ++i)
            library.rows.push_back ({ songTemplates()[static_cast<size_t> (i)].name, juce::String (songTemplates()[static_cast<size_t> (i)].tempo), i, {}, false });
    }
    if (tab == tabMine)
    {
        for (const bool songs : { true, false })
        {
            header (songs ? "My songs" : "My beats");
            auto files = (songs ? SoireeProcessor::songsFolder() : SoireeProcessor::beatsFolder())
                             .findChildFiles (juce::File::findFiles, false, songs ? "*.soiree" : "*.beat");
            files.sort();
            for (const auto& f : files) library.rows.push_back ({ f.getFileNameWithoutExtension(), {}, -1, f, false });
        }
    }
    const auto slot = static_cast<size_t> (processor.getLiveSlot());
    library.current = tab == tabGrooves ? processor.getProject().groove[slot] : tab == tabPerc ? processor.getProject().perc[slot] : -1;
    list.updateContent();
    list.repaint();
}

void SoireeEditor::pickLibrary (const LibraryModel::Row& row)
{
    if (tab == tabGrooves) processor.loadGrooveIntoSlot (row.index, useTempo);
    else if (tab == tabPerc) processor.loadPercIntoSlot (row.index == -2 ? -1 : row.index);
    else if (tab == tabSongs)
    {
        processor.loadSongTemplate (row.index);
        processor.setLiveSlot (0);
        song.selected = 0;
        say ("Loaded song: " + row.title + "  (UNDO brings the old one back)");
    }
    else if (row.file.existsAsFile())
    {
        const bool isSong = row.file.hasFileExtension ("soiree");
        const bool ok = isSong ? processor.loadSong (row.file) : processor.loadBeat (row.file);
        say (ok ? "Loaded: " + row.title : juce::String ("Could not load"));
    }
}

void SoireeEditor::refresh()
{
    const auto& pr = processor.getProject();
    const int slot = processor.getLiveSlot();
    const auto& p = pr.slot[static_cast<size_t> (slot)];
    for (int i = 0; i < kSlots; ++i) slotButtons[i].setToggleState (i == slot, juce::dontSendNotification);
    divisionBox.setSelectedId (p.division, juce::dontSendNotification);
    barsBox.setSelectedId (p.bars, juce::dontSendNotification);
    beatsBox.setSelectedId (p.beats, juce::dontSendNotification);
    autoButton.setToggleState (pr.loopFill >= 0, juce::dontSendNotification);
    if (pr.loopFill >= 0) fillBox.setSelectedId (pr.loopFill + 1, juce::dontSendNotification);
    everyBox.setSelectedId (pr.loopEvery, juce::dontSendNotification);

    song.selected = juce::jlimit (0, juce::jmax (0, pr.song.count - 1), song.selected);
    const bool has = pr.song.count > 0;
    for (auto* c : { &secSlot, &secBars, &secFill, &secEvery, &secLayer, &secEnding }) c->setEnabled (has);
    for (auto* b : { &secCrash, &secChime, &secDup, &secDel, &secLeft, &secRight }) b->setEnabled (has);
    if (has)
    {
        const auto& s = pr.song.sections[static_cast<size_t> (song.selected)];
        secSlot.setSelectedId (s.slot + 1, juce::dontSendNotification);
        secBars.setSelectedId (s.bars, juce::dontSendNotification);
        if (secBars.getSelectedId() != s.bars) secBars.setText (juce::String (s.bars) + " bars", juce::dontSendNotification);
        secFill.setSelectedId (s.fill < 0 ? 1000 : s.fill + 1, juce::dontSendNotification);
        secEvery.setSelectedId (s.every == 0 ? 1000 : s.every, juce::dontSendNotification);
        secLayer.setSelectedId (s.layer + 1, juce::dontSendNotification);
        secEnding.setSelectedId (s.ending + 1, juce::dontSendNotification);
        secCrash.setToggleState (s.crash, juce::dontSendNotification);
        secChime.setToggleState (s.chime, juce::dontSendNotification);
    }
    library.current = tab == tabGrooves ? pr.groove[static_cast<size_t> (slot)] : tab == tabPerc ? pr.perc[static_cast<size_t> (slot)] : -1;
    list.repaint();
    grid.setSize (gridPort.getWidth() - 10, grid.getHeight());
    grid.rebuild();
    song.repaint();
    canvas.repaint();
}

void SoireeEditor::timerCallback()
{
    kit.tick();
    const int version = processor.getVersion();
    if (version != shownVersion) { shownVersion = version; refresh(); }

    const bool playing = processor.getParam (p_play) > 0.5f;
    playButton.setToggleState (playing || processor.hostPlaying, juce::dontSendNotification);
    const bool songMode = processor.getParam (p_songMode) > 0.5f;
    loopButton.setToggleState (! songMode, juce::dontSendNotification);
    songButton.setToggleState (songMode, juce::dontSendNotification);
    seqButton.setToggleState (processor.getParam (p_seqSound) > 0.5f, juce::dontSendNotification);
    learnButton.setToggleState (processor.getLearnTarget() >= 0, juce::dontSendNotification);

    const int tick = processor.shownTick, section = processor.shownSection, learn = processor.getLearnTarget();
    const int progress = juce::roundToInt (processor.soundProgress() * 100.0f);
    if (tick / 2 != shownTick / 2 || section != shownSection || learn != shownLearn)
    {
        shownTick = tick;
        shownLearn = learn;
        grid.repaint();
        if (section != shownSection) shownSection = section;
        song.repaint();
    }
    const bool running = processor.running;
    if (noticeTicks > 0 && --noticeTicks == 0) canvas.repaint (kHeader);
    // 上の帯(テンポなど)は、1秒に5回描き直す
    if (++frame % 6 == 0 || progress != shownProgress || running != shownRunning)
    {
        shownProgress = progress;
        shownRunning = running;
        canvas.repaint (kHeader);
    }
}

void SoireeEditor::paintCanvas (juce::Graphics& g)
{
    g.drawImage (background, getLocalBounds().withSize (kWidth, kHeight).toFloat());
    // 天井の灯りと、すみの暗がり
    g.setGradientFill ({ juce::Colour (0x38ffc877), 730, 40, juce::Colour (0x00ffc877), 730, 620, true });
    g.fillRect (0, 0, kWidth, kHeight);
    g.setGradientFill ({ juce::Colour (0x00000000), 600, 430, juce::Colour (0xb0000000), 1420, 1100, true });
    g.fillRect (0, 0, kWidth, kHeight);

    // 左: 革の下敷きに置いた品書き
    const auto card = kSide.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (card.translated (3, 5), 6.0f);
    {
        juce::Graphics::ScopedSaveState state (g);
        juce::Path clip;
        clip.addRoundedRectangle (card, 6.0f);
        g.reduceClipRegion (clip);
        g.setOpacity (1.0f);
        g.drawImage (sheen, card);
    }
    art::brassFrame (g, card, colour::brass, 6.0f);
    g.setColour (colour::ink.withAlpha (0.3f));
    g.drawRoundedRectangle (card.reduced (6.0f), 3.0f, 0.8f);
    g.fillRect (26, 133, 222, 1);

    // 看板
    const juce::Rectangle<float> sign (14, 10, 246, 74);
    g.setColour (juce::Colour (0xe0140a05));
    g.fillRoundedRectangle (sign, 8.0f);
    art::brassFrame (g, sign, colour::brass, 8.0f);
    g.setGradientFill ({ colour::brass.brighter (0.8f), 0, 16, colour::brass.darker (0.2f), 0, 62, false });
    g.setFont (look.display (46.0f, true));
    g.drawText (utf8 ("Soir\xc3\xa9" "e"), sign.toNearestInt().withTrimmedBottom (18), juce::Justification::centred);
    g.setColour (colour::muted);
    g.setFont (look.sans (8.5f, true).withExtraKerningFactor (0.3f));
    g.drawText ("BRUSH & BOSSA  /  EST. 1959", 14, 62, 246, 14, juce::Justification::centred);

    // 上の帯の下地
    const juce::Rectangle<float> strip (274, 10, 912, 70);
    g.setColour (colour::panel);
    g.fillRoundedRectangle (strip, 8.0f);
    art::brassFrame (g, strip, colour::brass, 8.0f);

    // 上の帯
    auto value = [&] (const juce::String& label, const juce::String& text, int x, int w)
    {
        g.setColour (colour::muted);
        g.setFont (look.sans (9.5f, true).withExtraKerningFactor (0.16f));
        g.drawText (label, x, 20, w, 12, juce::Justification::centredRight);
        g.setColour (colour::ivory);
        g.setFont (look.display (27.0f));
        g.drawText (text, x, 32, w, 32, juce::Justification::centredRight);
    };
    const bool host = processor.hostPlaying && processor.hostTempo > 0;
    const int tempo = juce::roundToInt (host ? processor.hostTempo.load() : static_cast<double> (processor.getParam (p_tempo)));
    value (host ? "TEMPO (DAW)" : "TEMPO", juce::String (tempo), 806, 86);
    value ("SWING", juce::String (juce::roundToInt (processor.getParam (p_swing) * 100.0f)), 948, 56);
    value ("VOLUME", juce::String (juce::roundToInt (processor.getParam (p_volume) * 100.0f)), 1056, 52);

    // 中央の表示
    const auto readout = juce::Rectangle<int> (634, 14, 190, 56);
    juce::String title, sub;
    if (noticeTicks > 0) { title = notice; }
    else if (processor.soundProgress() < 0.999f) { title = "Tuning the kit..."; sub = juce::String (juce::roundToInt (processor.soundProgress() * 100.0f)) + " %"; }
    else
    {
        const auto& pr = processor.getProject();
        const int slot = processor.shownTick >= 0 ? processor.shownSlot.load() : processor.getLiveSlot();
        const int gi = pr.groove[static_cast<size_t> (slot)];
        title = gi >= 0 ? juce::String (grooves()[static_cast<size_t> (gi)].name) : juce::String ("My own beat");
        sub = juce::String ("Beat ") + kSlotNames[slot];
        if (pr.perc[static_cast<size_t> (slot)] >= 0) sub << "  +  " << percLayers()[static_cast<size_t> (pr.perc[static_cast<size_t> (slot)])].name;
        if (processor.shownSection >= 0) sub = "Section " + juce::String (processor.shownSection + 1) + ", bar " + juce::String (processor.shownBarInSection + 1) + "  /  " + sub;
    }
    g.setColour (colour::brass);
    g.setFont (look.display (noticeTicks > 0 ? 16.0f : 24.0f, true));
    g.drawFittedText (title, noticeTicks > 0 ? readout : readout.withHeight (34), juce::Justification::centred, noticeTicks > 0 ? 3 : 1, 0.8f);
    g.setColour (colour::muted);
    g.setFont (look.sans (11.0f));
    g.drawFittedText (sub, readout.withTrimmedTop (36), juce::Justification::centred, 1, 0.8f);

    // 板
    for (const auto& area : { kBeat, kSongArea, kMix })
    {
        const auto r = area.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r.translated (2, 4), 8.0f);
        g.setColour (colour::panel);
        g.fillRoundedRectangle (r, 8.0f);
        art::brassFrame (g, r, colour::brass, 8.0f);
        int n = 0;
        for (const auto corner : { r.getTopLeft().translated (7, 7), r.getTopRight().translated (-7, 7),
                                   r.getBottomLeft().translated (7, -7), r.getBottomRight().translated (-7, -7) })
            art::screw (g, corner.x, corner.y, colour::brass, 0.7f + static_cast<float> (++n) * 1.3f);
    }

    const int slot = processor.getLiveSlot();
    const int gi = processor.getProject().groove[static_cast<size_t> (slot)];
    g.setColour (colour::ivory);
    g.setFont (look.display (25.0f, true));
    g.drawText (gi >= 0 ? juce::String (grooves()[static_cast<size_t> (gi)].name) : juce::String ("Untitled beat"), 578, 314, 330, 34, juce::Justification::centredLeft);
    g.setColour (colour::muted);
    g.setFont (look.sans (11.0f));
    g.drawText ("Click a step to play it.  Right-click for flam, drag, ghost.", 292, 356, 470, 24, juce::Justification::centredLeft);

    g.setColour (colour::muted);
    g.setFont (look.sans (10.0f, true).withExtraKerningFactor (0.18f));
    g.drawText ("FILL", 296, 544, 40, 26, juce::Justification::centredLeft);

    g.setColour (colour::ivory);
    g.setFont (look.display (25.0f, true));
    g.drawText ("Song", 292, 588, 80, 30, juce::Justification::centredLeft);
    g.setColour (colour::muted);
    g.setFont (look.sans (11.0f));
    const auto& so = processor.getProject().song;
    const double beats = songLengthTicks (processor.getProject()) / kTicks;
    const int seconds = juce::roundToInt (beats * 60.0 / juce::jmax (40, tempo));
    g.drawText (juce::String (so.count) + " sections  /  " + juce::String (so.totalBars()) + " bars  /  " + juce::String (seconds / 60) + ":" + juce::String (seconds % 60).paddedLeft ('0', 2),
                362, 592, 420, 24, juce::Justification::centredLeft);
    const char* heads[] = { "PLAYS", "LENGTH", "FILL AT THE END", "FILL ALSO", "WHO PLAYS", "ENDING", "ACCENTS" };
    const int xs[] = { 292, 380, 468, 634, 756, 886, 1010 };
    g.setFont (look.sans (9.0f, true).withExtraKerningFactor (0.14f));
    for (int i = 0; i < 7; ++i) g.drawText (heads[i], xs[i] + 2, 708, 120, 12, juce::Justification::centredLeft);

    // つまみの名前
    g.setFont (look.sans (9.5f, true).withExtraKerningFactor (0.06f));
    for (const auto& k : knobs)
    {
        const auto b = k.slider->getBounds();
        g.setColour (processor.getLearnTarget() == k.param ? colour::terracotta : colour::ivoryDim);
        const juce::String label = k.param == p_roomSize ? "SIZE" : juce::String (kParams[k.param].label);
        g.drawText (label, b.getX() - 8, b.getBottom() + 3, b.getWidth() + 16, 13, juce::Justification::centred);
        const int cc = processor.getMidiMap().ccFor (k.param);
        if (cc >= 0)
        {
            g.setColour (colour::sage);
            g.drawText ("CC " + juce::String (cc), b.getX() - 6, b.getBottom() + 15, b.getWidth() + 12, 11, juce::Justification::centred);
        }
    }
    g.setColour (colour::muted);
    g.setFont (look.sans (9.0f, true).withExtraKerningFactor (0.18f));
    g.drawText ("MIXER", 296, 793, 100, 12, juce::Justification::centredLeft);
    g.drawText ("ROOM & TAPE", 296 + 7 * 51 + 12, 793, 140, 12, juce::Justification::centredLeft);
    g.drawText ("FEEL", 296 + 13 * 51 + 24, 793, 100, 12, juce::Justification::centredLeft);
}
