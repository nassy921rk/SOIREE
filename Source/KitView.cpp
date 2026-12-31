#include "PluginEditor.h"

using namespace soi;

int KitView::pieceFor (int inst)
{
    switch (inst)
    {
        case i_kick: case i_cajonLo: case i_surdoO: case i_surdoM: return kick;
        case i_brushTap: case i_brushSlap: case i_swirl: case i_snare: case i_rim: case i_cajonHi: return snare;
        case i_hatC: case i_hatF: case i_hatO: return hat;
        case i_ride: case i_rideBell: case i_rideBrush: return ride;
        case i_crash: return crash;
        case i_splash: return splash;
        case i_tomHi: return tomHi;
        case i_tomMid: return tomMid;
        case i_tomLow: return floorTom;
        case i_congaO: case i_congaM: case i_congaS: case i_tumba: case i_cuicaHi: case i_cuicaLo: return conga;
        case i_bongoHi: case i_bongoLo: return bongo;
        case i_shaker: case i_shakerBk: case i_cabasa: case i_maracas: case i_snap: case i_clap: return shaker;
        case i_tamb: case i_pandLow: case i_pandSlap: case i_pandJing: case i_tamborim: return tamb;
        default: return bells;
    }
}

int KitView::instFor (int piece)
{
    const int list[kNumPieces] = { i_kick, i_brushTap, i_hatC, i_ride, i_crash, i_splash, i_tomHi, i_tomMid, i_tomLow,
                                   i_congaO, i_bongoHi, i_shaker, i_tamb, i_triO };
    return list[piece];
}

// 絵の中の置き場所(幅 900 × 高さ 204 の上で)
juce::Rectangle<float> KitView::boundsOf (int piece) const
{
    static const float r[kNumPieces][4] =
    {
        { 302, 76, 124, 124 },   // kick
        { 204, 108, 92, 72 },    // snare
        { 92, 74, 98, 62 },      // hat
        { 484, 36, 150, 66 },    // ride
        { 168, 14, 128, 52 },    // crash
        { 436, 4, 76, 36 },      // splash
        { 286, 32, 74, 52 },     // tomHi
        { 366, 32, 76, 52 },     // tomMid
        { 434, 106, 92, 90 },    // floorTom
        { 658, 74, 52, 122 },    // conga
        { 718, 104, 92, 54 },    // bongo
        { 16, 120, 62, 62 },     // shaker
        { 806, 46, 64, 58 },     // tamb
        { 724, 22, 58, 68 },     // bells
    };
    const float sx = static_cast<float> (getWidth()) / 900.0f, sy = static_cast<float> (getHeight()) / 204.0f;
    return { r[piece][0] * sx, r[piece][1] * sy, r[piece][2] * sx, r[piece][3] * sy };
}

void KitView::tick()
{
    bool moving = false;
    for (int i = 0; i < kNumPieces; ++i) { if (energy[i] > 0.01f) moving = true; energy[i] *= 0.80f; }
    if (brushEnergy > 0.01f) moving = true;
    brushEnergy *= 0.84f;
    for (int i = 0; i < kNumInst; ++i)
    {
        const float hit = processor.takeHit (i);
        if (hit <= 0) continue;
        const int p = pieceFor (i);
        energy[p] = juce::jmax (energy[p], juce::jlimit (0.15f, 1.0f, hit * 1.2f));
        if (i == i_swirl) brushEnergy = juce::jmax (brushEnergy, juce::jlimit (0.3f, 1.0f, hit * 1.4f));
        moving = true;
    }
    brushAngle += 0.55f * brushEnergy;
    phase += 1.9f;
    if (moving) repaint();
}

void KitView::glow (juce::Graphics& g, juce::Rectangle<float> r, float amount)
{
    if (amount <= 0.01f) return;
    const auto area = r.expanded (16, 12);
    juce::ColourGradient grad (juce::Colour (0xffffca6a).withAlpha (0.55f * amount), area.getCentreX(), area.getCentreY(),
                               juce::Colour (0x00ffca6a), area.getRight(), area.getCentreY(), true);
    g.setGradientFill (grad);
    g.fillEllipse (area);
}

void KitView::cymbal (juce::Graphics& g, int piece)
{
    auto r = boundsOf (piece);
    const float e = energy[piece];
    const float tilt = std::sin (phase) * 0.07f * e + (piece == crash ? -0.07f : piece == ride ? 0.08f : 0.0f);
    const auto c = r.getCentre().withY (r.getY() + r.getHeight() * 0.32f);

    // スタンド
    g.setColour (juce::Colour (0xff8d8a85));
    g.drawLine (c.x, c.y, c.x, static_cast<float> (getHeight()) - 6, 2.4f);
    g.drawLine (c.x, static_cast<float> (getHeight()) - 24, c.x - 16, static_cast<float> (getHeight()) - 4, 1.8f);
    g.drawLine (c.x, static_cast<float> (getHeight()) - 24, c.x + 16, static_cast<float> (getHeight()) - 4, 1.8f);
    glow (g, r.withHeight (r.getHeight() * 0.64f), e);

    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::rotation (tilt, c.x, c.y));
    const float ry = r.getHeight() * 0.19f;
    const juce::Rectangle<float> disc (r.getX(), c.y - ry, r.getWidth(), ry * 2);
    const int layers = piece == hat ? 2 : 1;
    for (int i = layers - 1; i >= 0; --i)
    {
        const auto d = disc.translated (0, static_cast<float> (i) * (7.0f - 4.0f * e));
        juce::ColourGradient grad (juce::Colour (0xffffe6a3), d.getX() + d.getWidth() * 0.3f, d.getY(), juce::Colour (0xff6e4d1c), d.getRight(), d.getBottom(), false);
        grad.addColour (0.45, juce::Colour (0xffc99a43));
        grad.addColour (0.72, juce::Colour (0xffe9c36d));
        g.setGradientFill (grad);
        g.fillEllipse (d);
        g.setColour (juce::Colour (0xff5a3c12).withAlpha (0.45f));
        for (float k : { 0.14f, 0.28f, 0.44f }) g.drawEllipse (d.reduced (d.getWidth() * k * 0.5f, d.getHeight() * k * 0.5f), 0.7f);
    }
    g.setColour (juce::Colour (0xffd9ae55));
    g.fillEllipse (c.x - r.getWidth() * 0.09f, c.y - ry * 0.72f, r.getWidth() * 0.18f, ry * 0.9f);
}

void KitView::drum (juce::Graphics& g, int piece, juce::Colour shell, float depth)
{
    const float e = energy[piece];
    auto r = boundsOf (piece).translated (0, 1.6f * e);
    glow (g, r, e);
    const float ry = r.getWidth() * 0.17f;
    const float top = r.getY(), bottom = r.getY() + juce::jmin (r.getHeight(), depth);
    juce::Path body;
    body.startNewSubPath (r.getX(), top + ry);
    body.lineTo (r.getX(), bottom - ry);
    body.cubicTo (r.getX(), bottom + ry * 0.35f, r.getRight(), bottom + ry * 0.35f, r.getRight(), bottom - ry);
    body.lineTo (r.getRight(), top + ry);
    body.closeSubPath();
    juce::ColourGradient grad (shell.darker (0.9f), r.getX(), 0, shell.darker (1.3f), r.getRight(), 0, false);
    grad.addColour (0.28, shell.brighter (0.35f));
    grad.addColour (0.55, shell);
    g.setGradientFill (grad);
    g.fillPath (body);
    // 留め金
    g.setColour (juce::Colour (0xffd8d3c8));
    for (float k : { 0.12f, 0.36f, 0.64f, 0.88f })
    {
        const float x = r.getX() + r.getWidth() * k;
        g.fillRoundedRectangle (x - 1.5f, top + ry * 2.1f, 3.0f, juce::jmax (4.0f, bottom - top - ry * 3.4f), 1.5f);
    }
    // 打面
    const juce::Rectangle<float> head (r.getX(), top, r.getWidth(), ry * 2);
    juce::ColourGradient skin (juce::Colour (0xfffaf0d8).brighter (0.3f * e), head.getCentreX(), head.getCentreY(),
                               juce::Colour (0xffcbb68d), head.getRight(), head.getCentreY(), true);
    g.setGradientFill (skin);
    g.fillEllipse (head);
    g.setColour (juce::Colour (0xffeeeae0));
    g.drawEllipse (head, 2.6f);
    if (e > 0.05f)
    {
        g.setColour (juce::Colour (0xff9a6a2a).withAlpha (0.5f * e));
        g.drawEllipse (head.reduced (head.getWidth() * 0.5f * e * 0.7f, head.getHeight() * 0.5f * e * 0.7f), 1.4f);
    }
}

void KitView::paint (juce::Graphics& g)
{
    const float h = static_cast<float> (getHeight()), sx = static_cast<float> (getWidth()) / 900.0f;

    // 敷物と、天井の灯り
    g.setColour (juce::Colour (0xff5b2320));
    g.fillEllipse (60 * sx, h - 34, 590 * sx, 40);
    g.setColour (juce::Colour (0xffc99a52).withAlpha (0.5f));
    g.drawEllipse (76 * sx, h - 30, 558 * sx, 32, 1.2f);
    juce::ColourGradient lamp (juce::Colour (0x30ffd690), 360 * sx, -30, juce::Colour (0x00ffd690), 360 * sx, h, false);
    juce::Path beam;
    beam.addQuadrilateral (300 * sx, 0, 420 * sx, 0, 640 * sx, h, 80 * sx, h);
    g.setGradientFill (lamp);
    g.fillPath (beam);

    // バーの棚に並んだ瓶と、壁のランプ
    {
        const float shelf = 80.0f;
        g.setColour (juce::Colour (0xff120904));
        g.fillRect (6 * sx, shelf, 140 * sx, 5.0f);
        g.setColour (juce::Colour (0xffd4a752).withAlpha (0.6f));
        g.fillRect (6 * sx, shelf, 140 * sx, 1.0f);
        const juce::uint32 glass[] = { 0xff5d7a45, 0xff8c4a1e, 0xff35584e, 0xffa0662a, 0xff6d2a28, 0xff4b6b3a };
        const float tall[] = { 48, 38, 56, 34, 46, 52 };
        for (int i = 0; i < 6; ++i)
        {
            const float x = (14.0f + static_cast<float> (i) * 22.0f) * sx, bh = tall[i];
            const juce::Colour c (glass[i]);
            g.setGradientFill ({ c.brighter (0.4f), x, 0, c.darker (0.9f), x + 15 * sx, 0, false });
            g.fillRoundedRectangle (x, shelf - bh * 0.66f, 15 * sx, bh * 0.66f, 4.0f);
            g.fillRect (x + 5 * sx, shelf - bh, 5 * sx, bh * 0.4f);
            g.setColour (juce::Colour (0xffe9d9b0).withAlpha (0.75f));
            g.fillRect (x + 2 * sx, shelf - bh * 0.4f, 11 * sx, 9.0f);
            g.setColour (juce::Colours::white.withAlpha (0.35f));
            g.fillRect (x + 3 * sx, shelf - bh * 0.62f, 1.5f, bh * 0.18f);
        }
        const juce::Point<float> lampAt (874 * sx, 140.0f);
        g.setGradientFill ({ juce::Colour (0x70ffcf7a), lampAt.x, lampAt.y, juce::Colour (0x00ffcf7a), lampAt.x - 26 * sx, lampAt.y, true });
        g.fillEllipse (lampAt.x - 26 * sx, lampAt.y - 32, 52 * sx, 64);
        juce::Path shade;
        shade.addQuadrilateral (lampAt.x - 8, lampAt.y - 14, lampAt.x + 8, lampAt.y - 14, lampAt.x + 15, lampAt.y + 6, lampAt.x - 15, lampAt.y + 6);
        g.setColour (juce::Colour (0xffe9c888));
        g.fillPath (shade);
        g.setColour (juce::Colour (0xffd4a752));
        g.fillRect (lampAt.x - 1.0f, lampAt.y + 6, 2.0f, 36.0f);
        g.fillEllipse (lampAt.x - 6, lampAt.y + 40, 12, 5);
    }

    const juce::Colour mahogany (0xff8a3b22), black (0xff33241c), honey (0xffa8672c);

    cymbal (g, crash);
    cymbal (g, splash);
    drum (g, tomHi, mahogany, 50);
    drum (g, tomMid, mahogany, 50);
    cymbal (g, ride);
    cymbal (g, hat);
    drum (g, floorTom, mahogany, 76);

    // バスドラム(正面)
    {
        const float e = energy[kick];
        auto r = boundsOf (kick).expanded (2.5f * e);
        glow (g, r, e);
        g.setColour (juce::Colour (0xff6d2b17));
        g.fillEllipse (r);
        g.setColour (juce::Colour (0xffded8ca));
        g.drawEllipse (r.reduced (3), 3.0f);
        juce::ColourGradient skin (juce::Colour (0xfff6ead0).brighter (0.4f * e), r.getCentreX(), r.getCentreY() - 16,
                                   juce::Colour (0xffc4ac80), r.getRight(), r.getBottom(), true);
        g.setGradientFill (skin);
        g.fillEllipse (r.reduced (9));
        g.setColour (juce::Colour (0xff4a2414));
        g.setFont (look.display (27.0f, true));
        g.drawText (juce::String::fromUTF8 ("Soir\xc3\xa9" "e"), r, juce::Justification::centred);
        g.setFont (look.sans (8.0f, true).withExtraKerningFactor (0.24f));
        g.drawText ("JAZZ CLUB", r.translated (0, 22), juce::Justification::centred);
    }

    drum (g, snare, juce::Colour (0xffb9b3a6), 44);

    // ブラシ(こすると円を描く)
    {
        const auto r = boundsOf (snare);
        const auto c = juce::Point<float> (r.getCentreX() - 8, r.getY() + r.getWidth() * 0.17f);
        const juce::Point<float> tip (c.x + std::cos (brushAngle) * 17.0f * brushEnergy, c.y + std::sin (brushAngle) * 6.0f * brushEnergy);
        const juce::Point<float> handle (r.getX() - 30, r.getY() - 14);
        g.setColour (juce::Colour (0xff2b2019));
        g.drawLine ({ handle, handle + (tip - handle) * 0.45f }, 3.4f);
        g.setColour (juce::Colour (0xffe8e4da).withAlpha (0.85f));
        for (int i = -4; i <= 4; ++i)
            g.drawLine ({ handle + (tip - handle) * 0.45f, tip.translated (static_cast<float> (i) * 2.6f, static_cast<float> (std::abs (i)) * -0.7f + 2.0f) }, 0.7f);
    }

    drum (g, conga, honey, 112);
    drum (g, bongo, honey, 40);
    {
        // ボンゴの2つめの打面
        auto r = boundsOf (bongo);
        g.setColour (juce::Colour (0xffcbb68d));
        g.fillEllipse (r.getCentreX() + 2, r.getY() + 3, r.getWidth() * 0.45f, r.getWidth() * 0.15f);
    }

    // シェイカー
    {
        const float e = energy[shaker];
        auto r = boundsOf (shaker).translated (std::sin (phase) * 5.0f * e, 0);
        glow (g, r, e);
        juce::Graphics::ScopedSaveState state (g);
        g.addTransform (juce::AffineTransform::rotation (-0.5f, r.getCentreX(), r.getCentreY()));
        const auto body = r.reduced (4, 20);
        g.setGradientFill ({ black.brighter (0.8f), body.getX(), body.getY(), black, body.getX(), body.getBottom(), false });
        g.fillRoundedRectangle (body, 10);
        g.setColour (juce::Colour (0xffd2a650));
        g.fillRect (body.getX() + 8, body.getY(), 4.0f, body.getHeight());
        g.fillRect (body.getRight() - 12, body.getY(), 4.0f, body.getHeight());
    }
    // タンバリン
    {
        const float e = energy[tamb];
        auto r = boundsOf (tamb).translated (0, std::sin (phase) * 4.0f * e);
        glow (g, r, e);
        g.setColour (honey.darker (0.2f));
        g.drawEllipse (r.reduced (6), 8.0f);
        g.setColour (juce::Colour (0xffe4dcc6));
        g.fillEllipse (r.reduced (10));
        g.setColour (juce::Colour (0xffd9d4c8));
        for (int i = 0; i < 6; ++i)
        {
            const float a = static_cast<float> (i) * 1.047f + 0.4f;
            const auto p = r.getCentre().getPointOnCircumference (r.getWidth() * 0.5f - 6, r.getHeight() * 0.5f - 6, a);
            g.fillEllipse (p.x - 4.5f, p.y - 4.5f, 9, 9);
        }
    }
    // トライアングル
    {
        const float e = energy[bells];
        auto r = boundsOf (bells);
        glow (g, r, e);
        juce::Path t;
        const float sway = std::sin (phase * 0.7f) * 3.0f * e;
        t.startNewSubPath (r.getRight() - 10, r.getBottom() - 8);
        t.lineTo (r.getX() + 6, r.getBottom() - 8);
        t.lineTo (r.getCentreX() + sway, r.getY() + 14);
        t.lineTo (r.getRight() - 4, r.getBottom() - 16);
        g.setColour (juce::Colour (0xffe6e2d8));
        g.strokePath (t, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xff8d8a85));
        g.drawLine (r.getCentreX(), r.getY(), r.getCentreX() + sway, r.getY() + 14, 1.0f);
    }
}

void KitView::mouseDown (const juce::MouseEvent& e)
{
    // 手前にあるものを先に調べる
    const int order[kNumPieces] = { tamb, bells, bongo, conga, shaker, snare, kick, floorTom, hat, ride, tomHi, tomMid, splash, crash };
    for (int piece : order)
    {
        auto r = boundsOf (piece);
        if (piece == hat || piece == ride || piece == crash || piece == splash) r = r.withHeight (r.getHeight() * 0.7f);
        if (! r.contains (e.position)) continue;
        const int inst = instFor (piece);
        if (processor.getLearnTarget() >= 0) processor.setLearnTarget (kLearnInstBase + inst);
        else processor.audition (inst);
        return;
    }
}
