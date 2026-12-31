// ドラムセットの絵。鳴った太鼓やシンバルが光って揺れます。クリックすると音が鳴ります。
#pragma once
#include "PluginProcessor.h"

class SoireeLook;

class KitView final : public juce::Component, public juce::SettableTooltipClient
{
public:
    KitView (SoireeProcessor& p, SoireeLook& l) : processor (p), look (l) {}
    void tick();                 // 画面のタイマーから呼ぶ
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    enum Piece { kick = 0, snare, hat, ride, crash, splash, tomHi, tomMid, floorTom, conga, bongo, shaker, tamb, bells, kNumPieces };
    static int pieceFor (int inst);
    static int instFor (int piece);
    juce::Rectangle<float> boundsOf (int piece) const;
    void cymbal (juce::Graphics&, int piece);
    void drum (juce::Graphics&, int piece, juce::Colour shell, float depth);
    void glow (juce::Graphics&, juce::Rectangle<float>, float amount);

    SoireeProcessor& processor;
    SoireeLook& look;
    float energy[kNumPieces] {};
    float brushAngle = 0, brushEnergy = 0, phase = 0;
};
