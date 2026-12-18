#pragma once
#include "PluginProcessor.h"

namespace Gil
{
    inline const juce::Colour accent   { 0xff6bff2d };
    inline const juce::Colour accentDk { 0xff2f7a14 };
    inline const juce::Colour bgTop    { 0xff080b07 };
    inline const juce::Colour bgBot    { 0xff10200b };
    inline const juce::Colour panel    { 0xff0d130b };
    inline const juce::Colour textDim  { 0xff9fb394 };

    inline juce::Font font (float h, int style = juce::Font::plain)
    {
        return juce::Font (juce::FontOptions (h, style));
    }
}

//==============================================================================
class GilLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GilLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
};

//==============================================================================
// Pantalla de onda: arrastrar = tiempo + feedback, rueda = mix, doble clic = reset
class ScopeDisplay : public juce::Component, private juce::Timer
{
public:
    explicit ScopeDisplay (UltraDelayGilAudioProcessor& p);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void timerCallback() override { repaint(); }
    void updateFromMouse (const juce::MouseEvent&);
    void gesture (bool begin);
    bool isSync() const { return proc.apvts.getRawParameterValue (ID::sync)->load() > 0.5f; }

    UltraDelayGilAudioProcessor& proc;
    static constexpr float windowMs = 2000.0f;
};

//==============================================================================
class GuideOverlay : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
};

//==============================================================================
class UltraDelayGilAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit UltraDelayGilAudioProcessorEditor (UltraDelayGilAudioProcessor&);
    ~UltraDelayGilAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<SliderAtt> att;
    };

    void initKnob (Knob&, const juce::String& name, const char* paramId,
                   std::function<juce::String (double)> fmt);
    void timerCallback() override;

    UltraDelayGilAudioProcessor& proc;
    GilLookAndFeel laf;

    ScopeDisplay scope;
    GuideOverlay guide;

    juce::TextButton guideButton { "GUIDE" }, prevButton { "<" }, nextButton { ">" };
    juce::ComboBox presetBox;

    juce::ComboBox styleABox, styleBBox, noteBox;
    juce::Slider morphSlider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::ToggleButton syncButton { "SYNC" };
    juce::Label noteLabel;

    Knob timeKnob, feedbackKnob, mixKnob, toneKnob, lowcutKnob, wobbleKnob, duckKnob;

    std::unique_ptr<ComboAtt>  styleAAtt, styleBAtt, noteAtt;
    std::unique_ptr<SliderAtt> morphAtt;
    std::unique_ptr<ButtonAtt> syncAtt;

    juce::Rectangle<int> infoArea, morphArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UltraDelayGilAudioProcessorEditor)
};
