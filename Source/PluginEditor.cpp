#include "PluginEditor.h"

//==============================================================================
// LookAndFeel
//==============================================================================
GilLookAndFeel::GilLookAndFeel()
{
    using namespace juce;
    setColour (ComboBox::backgroundColourId, Colour (0xff0f170c));
    setColour (ComboBox::outlineColourId, Gil::accentDk);
    setColour (ComboBox::textColourId, Colours::white);
    setColour (ComboBox::arrowColourId, Gil::accent);
    setColour (PopupMenu::backgroundColourId, Colour (0xff0b1008));
    setColour (PopupMenu::textColourId, Colours::white);
    setColour (PopupMenu::highlightedBackgroundColourId, Gil::accent);
    setColour (PopupMenu::highlightedTextColourId, Colours::black);
    setColour (TextButton::buttonColourId, Colour (0xff0f170c));
    setColour (TextButton::textColourOffId, Gil::accent);
    setColour (TextButton::textColourOnId, Gil::accent);
    setColour (Slider::textBoxTextColourId, Colours::white);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, Colours::white);
}

void GilLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                       float startAngle, float endAngle, juce::Slider& s)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;

    juce::Path track;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff1c2a18).withAlpha (alpha));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, angle, true);
    g.setColour (Gil::accent.withAlpha (0.25f * alpha));
    g.strokePath (val, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (Gil::accent.withAlpha (alpha));
    g.strokePath (val, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float br = r - 8.0f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d261a), c.x, c.y - br,
                                             juce::Colour (0xff070a06), c.x, c.y + br, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
    g.setColour (juce::Colour (0xff2a3a24).withAlpha (alpha));
    g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.0f);

    juce::Path p;
    p.addRoundedRectangle (-1.5f, -br + 3.0f, 3.0f, br * 0.45f, 1.5f);
    g.setColour (Gil::accent.withAlpha (alpha));
    g.fillPath (p, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void GilLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos,
                                       float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    const float cy = (float) y + (float) h * 0.5f;
    const float x0 = (float) x + 8.0f, x1 = (float) (x + w) - 8.0f;

    g.setColour (juce::Colour (0xff1c2a18));
    g.fillRoundedRectangle (x0, cy - 2.5f, x1 - x0, 5.0f, 2.5f);
    g.setColour (Gil::accent.withAlpha (0.25f));
    g.fillRoundedRectangle (x0, cy - 5.0f, sliderPos - x0, 10.0f, 5.0f);
    g.setColour (Gil::accent);
    g.fillRoundedRectangle (x0, cy - 2.5f, sliderPos - x0, 5.0f, 2.5f);

    g.setColour (juce::Colours::black);
    g.fillEllipse (sliderPos - 8.0f, cy - 8.0f, 16.0f, 16.0f);
    g.setColour (Gil::accent);
    g.drawEllipse (sliderPos - 8.0f, cy - 8.0f, 16.0f, 16.0f, 2.0f);
}

void GilLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? Gil::accent : juce::Colour (0xff0f170c));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (highlighted ? Gil::accent : Gil::accentDk);
    g.drawRoundedRectangle (r, 6.0f, 1.2f);
    g.setColour (on ? juce::Colours::black : Gil::accent);
    g.setFont (Gil::font (13.0f, juce::Font::bold));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

//==============================================================================
// ScopeDisplay
//==============================================================================
ScopeDisplay::ScopeDisplay (UltraDelayGilAudioProcessor& p) : proc (p)
{
    startTimerHz (30);
}

void ScopeDisplay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const float w = b.getWidth(), h = b.getHeight(), cy = h * 0.5f;

    g.setColour (juce::Colour (0xff060905));
    g.fillRoundedRectangle (b, 8.0f);

    // Datos
    const double bpm = proc.lastBpm.load();
    const float delayMs = UltraDelayGilAudioProcessor::computeDelayMs (
        isSync(),
        (int) std::lround (proc.apvts.getRawParameterValue (ID::note)->load()),
        proc.apvts.getRawParameterValue (ID::time)->load(), bpm);
    const float fb01 = proc.apvts.getRawParameterValue (ID::feedback)->load() * 0.01f;

    // Línea central
    g.setColour (Gil::accent.withAlpha (0.25f));
    g.drawHorizontalLine ((int) cy, 0.0f, w);

    // Onda (historial de picos, lo más nuevo a la derecha)
    const int N = UltraDelayGilAudioProcessor::historySize;
    const int head = proc.historyHead.load();
    float maxV = 0.f;
    for (int i = 0; i < N; ++i)
    {
        const float v = proc.history[(size_t) ((head + i) % N)].load();
        maxV = juce::jmax (maxV, v);
        const float amp = juce::jmin (1.0f, std::pow (v, 0.6f)) * h * 0.42f;
        const float x = (float) i / (float) (N - 1) * w;
        g.setColour (Gil::accent.withAlpha (0.18f));
        g.drawLine (x, cy - amp, x, cy + amp, 4.0f);
        g.setColour (Gil::accent.withAlpha (0.85f));
        g.drawLine (x, cy - amp, x, cy + amp, 1.6f);
    }

    // Repeticiones (taps) y números
    for (int n = 1; n <= 8; ++n)
    {
        const float x = (float) n * delayMs / windowMs * w;
        if (x > w - 2.0f) break;
        const float a = std::pow (fb01, (float) (n - 1));
        g.setColour (Gil::accent.withAlpha (0.10f + 0.30f * a));
        g.drawVerticalLine ((int) x, 10.0f, h - 10.0f);
        if (n <= 3)
        {
            g.setColour (Gil::textDim);
            g.setFont (Gil::font (11.0f));
            g.drawText (juce::String (n), (int) x - 10, (int) h - 18, 20, 14, juce::Justification::centred);
        }
    }

    // Punto de control (tiempo = X, feedback = Y)
    const float hx = juce::jlimit (8.0f, w - 8.0f, delayMs / windowMs * w);
    const float hy = (h - 10.0f) - fb01 * (h - 20.0f);
    g.setColour (Gil::accent.withAlpha (0.2f));
    g.fillEllipse (hx - 14.0f, hy - 14.0f, 28.0f, 28.0f);
    g.setColour (Gil::accent.withAlpha (0.45f));
    g.drawVerticalLine ((int) hx, hy, h - 10.0f);
    g.setColour (juce::Colours::black);
    g.fillEllipse (hx - 7.0f, hy - 7.0f, 14.0f, 14.0f);
    g.setColour (Gil::accent);
    g.drawEllipse (hx - 7.0f, hy - 7.0f, 14.0f, 14.0f, 2.0f);
    g.fillEllipse (hx - 3.0f, hy - 3.0f, 6.0f, 6.0f);

    // Textos
    g.setFont (Gil::font (11.0f));
    if (maxV < 0.001f)
    {
        g.setColour (Gil::textDim);
        g.drawText ("DEMO  -  PLAY AUDIO TO SEE YOUR SOUND", getLocalBounds().removeFromTop (22),
                    juce::Justification::centred);
    }
    g.setColour (Gil::textDim.withAlpha (0.7f));
    g.drawText ("drag: time + feedback    scroll: mix    double-click: reset",
                getLocalBounds().reduced (10, 6), juce::Justification::bottomRight);

    g.setColour (Gil::accentDk);
    g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);
}

void ScopeDisplay::gesture (bool begin)
{
    for (auto* id : { isSync() ? ID::note : ID::time, ID::feedback })
        if (auto* p = proc.apvts.getParameter (id))
        {
            if (begin) p->beginChangeGesture(); else p->endChangeGesture();
        }
}

void ScopeDisplay::updateFromMouse (const juce::MouseEvent& e)
{
    const float w = (float) getWidth(), h = (float) getHeight();
    const float x = juce::jlimit (0.0f, w, (float) e.x);
    const float y = (float) e.y;

    const float ms = juce::jmax (2.0f, x / w * windowMs);
    const float fb = juce::jlimit (0.0f, 100.0f, ((h - 10.0f - y) / (h - 20.0f)) * 100.0f);

    if (auto* p = proc.apvts.getParameter (ID::feedback))
        p->setValueNotifyingHost (p->convertTo0to1 (fb));

    if (isSync())
    {
        const double bpm = proc.lastBpm.load();
        int best = 0;
        float bestDiff = 1.0e9f;
        for (int i = 0; i < (int) kNotes.size(); ++i)
        {
            const float nms = (float) (60000.0 / bpm * kNotes[(size_t) i].beats);
            const float d = std::abs (nms - ms);
            if (d < bestDiff) { bestDiff = d; best = i; }
        }
        if (auto* p = proc.apvts.getParameter (ID::note))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) best));
    }
    else if (auto* p = proc.apvts.getParameter (ID::time))
    {
        p->setValueNotifyingHost (p->convertTo0to1 (ms));
    }
}

void ScopeDisplay::mouseDown (const juce::MouseEvent& e)  { gesture (true);  updateFromMouse (e); }
void ScopeDisplay::mouseDrag (const juce::MouseEvent& e)  { updateFromMouse (e); }
void ScopeDisplay::mouseUp (const juce::MouseEvent&)      { gesture (false); }

void ScopeDisplay::mouseDoubleClick (const juce::MouseEvent&)
{
    for (auto* id : { ID::time, ID::note, ID::feedback, ID::mix })
        if (auto* p = proc.apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->getDefaultValue());
            p->endChangeGesture();
        }
}

void ScopeDisplay::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (auto* p = proc.apvts.getParameter (ID::mix))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p->getValue() + wheel.deltaY * 0.2f));
        p->endChangeGesture();
    }
}

//==============================================================================
// GuideOverlay
//==============================================================================
void GuideOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.93f));
    auto r = getLocalBounds().reduced (60, 40);

    g.setColour (Gil::accent);
    g.setFont (Gil::font (26.0f, juce::Font::bold));
    g.drawText ("GU\xC3\x8DA R\xC3\x81PIDA", r.removeFromTop (44), juce::Justification::centredLeft);

    g.setColour (juce::Colours::white);
    g.setFont (Gil::font (15.0f));
    g.drawFittedText (juce::String::fromUTF8 (
        "ARRASTRAR en la pantalla:  tiempo (horizontal) y feedback (vertical)\n"
        "RUEDA del rat\xC3\xB3n en la pantalla:  Mix\n"
        "DOBLE CLIC en la pantalla:  restablece tiempo, feedback y mix\n\n"
        "SYNC / NOTE:  sincroniza el delay al tempo del DAW (1/8D = corchea con puntillo)\n"
        "TIME:  tiempo en ms (solo cuando SYNC est\xC3\xA1 apagado)\n"
        "FEEDBACK:  cantidad de repeticiones\n"
        "MIX:  balance entre se\xC3\xB1" "al seca y repeticiones\n"
        "TONE:  filtro paso bajo de las repeticiones (m\xC3\xA1s oscuro hacia la izquierda)\n"
        "LOW CUT:  filtro paso alto de las repeticiones (limpia graves)\n"
        "WOBBLE:  modulaci\xC3\xB3n tipo cinta / chorus en el tiempo del delay\n"
        "DUCK:  baja las repeticiones mientras suena la se\xC3\xB1" "al original\n"
        "MORPH:  mezcla gradual entre el estilo A (izquierda) y el estilo B (derecha)\n\n"
        "Haz clic en cualquier lugar para cerrar"),
        r, juce::Justification::topLeft, 20);
}

//==============================================================================
// Editor
//==============================================================================
UltraDelayGilAudioProcessorEditor::UltraDelayGilAudioProcessorEditor (UltraDelayGilAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), scope (p)
{
    setLookAndFeel (&laf);
    setSize (860, 580);

    addAndMakeVisible (scope);

    // Header
    for (auto* b : { &guideButton, &prevButton, &nextButton }) addAndMakeVisible (*b);
    addAndMakeVisible (presetBox);
    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedItemIndex (juce::jmax (0, proc.getCurrentProgram()), juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedItemIndex()); };
    prevButton.onClick = [this]
    {
        const int n = proc.getNumPrograms();
        presetBox.setSelectedItemIndex ((presetBox.getSelectedItemIndex() - 1 + n) % n, juce::sendNotification);
    };
    nextButton.onClick = [this]
    {
        const int n = proc.getNumPrograms();
        presetBox.setSelectedItemIndex ((presetBox.getSelectedItemIndex() + 1) % n, juce::sendNotification);
    };
    guideButton.onClick = [this]
    {
        guide.setVisible (! guide.isVisible());
        if (guide.isVisible()) guide.toFront (false);
    };

    // Estilos A / B + Morph
    juce::StringArray flavorNames;
    for (auto& f : kFlavors) flavorNames.add (f.name);
    styleABox.addItemList (flavorNames, 1);
    styleBBox.addItemList (flavorNames, 1);
    addAndMakeVisible (styleABox);
    addAndMakeVisible (styleBBox);
    addAndMakeVisible (morphSlider);
    styleAAtt = std::make_unique<ComboAtt> (proc.apvts, ID::styleA, styleABox);
    styleBAtt = std::make_unique<ComboAtt> (proc.apvts, ID::styleB, styleBBox);
    morphAtt  = std::make_unique<SliderAtt> (proc.apvts, ID::morph, morphSlider);

    // Note + Sync
    juce::StringArray noteNames;
    for (auto& n : kNotes) noteNames.add (n.name);
    noteBox.addItemList (noteNames, 1);
    addAndMakeVisible (noteBox);
    addAndMakeVisible (syncButton);
    addAndMakeVisible (noteLabel);
    noteLabel.setText ("NOTE", juce::dontSendNotification);
    noteLabel.setJustificationType (juce::Justification::centred);
    noteLabel.setFont (Gil::font (13.0f, juce::Font::bold));
    noteAtt = std::make_unique<ComboAtt> (proc.apvts, ID::note, noteBox);
    syncAtt = std::make_unique<ButtonAtt> (proc.apvts, ID::sync, syncButton);

    // Knobs
    auto pct = [] (double v) { return juce::String (juce::roundToInt (v)) + " %"; };
    auto hz  = [] (double v) { return v >= 1000.0 ? juce::String (v / 1000.0, 1) + " kHz"
                                                  : juce::String (juce::roundToInt (v)) + " Hz"; };
    auto ms  = [] (double v) { return v >= 1000.0 ? juce::String (v / 1000.0, 2) + " s"
                                                  : juce::String (v, 1) + " ms"; };

    initKnob (timeKnob,     "TIME",     ID::time,     ms);
    initKnob (feedbackKnob, "FEEDBACK", ID::feedback, pct);
    initKnob (mixKnob,      "MIX",      ID::mix,      pct);
    initKnob (toneKnob,     "TONE",     ID::tone,     hz);
    initKnob (lowcutKnob,   "LOW CUT",  ID::lowcut,   hz);
    initKnob (wobbleKnob,   "WOBBLE",   ID::wobble,   pct);
    initKnob (duckKnob,     "DUCK",     ID::duck,     pct);

    addChildComponent (guide);
    startTimerHz (15);
}

UltraDelayGilAudioProcessorEditor::~UltraDelayGilAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void UltraDelayGilAudioProcessorEditor::initKnob (Knob& k, const juce::String& name, const char* id,
                                                  std::function<juce::String (double)> fmt)
{
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);

    k.att = std::make_unique<SliderAtt> (proc.apvts, id, k.slider);   // (esto fija rango y valor por defecto)
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);
    k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                  juce::MathConstants<float>::pi * 2.75f, true);
    k.slider.textFromValueFunction = std::move (fmt);
    k.slider.updateText();

    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (Gil::font (13.0f, juce::Font::bold));
}

void UltraDelayGilAudioProcessorEditor::timerCallback()
{
    const bool sync = proc.apvts.getRawParameterValue (ID::sync)->load() > 0.5f;
    timeKnob.slider.setEnabled (! sync);
    noteBox.setEnabled (sync);
    repaint (infoArea);
    repaint (morphArea);
}

void UltraDelayGilAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (Gil::bgTop, 0.0f, 0.0f, Gil::bgBot, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // Título
    auto header = getLocalBounds().reduced (20).removeFromTop (48);
    g.setFont (Gil::font (30.0f, juce::Font::bold));
    g.setColour (juce::Colours::white);
    g.drawText ("ULTRA", header.removeFromLeft (100), juce::Justification::centredLeft);
    g.setFont (Gil::font (30.0f));
    g.setColour (juce::Colours::white);
    g.drawText ("DELAY", header.removeFromLeft (110), juce::Justification::centredLeft);
    g.setFont (Gil::font (30.0f, juce::Font::bold));
    g.setColour (Gil::accent);
    g.drawText ("GIL", header.removeFromLeft (80), juce::Justification::centredLeft);

    // Info: tiempo, feedback
    const double bpm = proc.lastBpm.load();
    const bool sync = proc.apvts.getRawParameterValue (ID::sync)->load() > 0.5f;
    const float delayMs = UltraDelayGilAudioProcessor::computeDelayMs (
        sync, (int) std::lround (proc.apvts.getRawParameterValue (ID::note)->load()),
        proc.apvts.getRawParameterValue (ID::time)->load(), bpm);
    const float fb = proc.apvts.getRawParameterValue (ID::feedback)->load();

    auto info = infoArea;
    g.setFont (Gil::font (14.0f, juce::Font::bold));
    g.setColour (Gil::accent);
    g.drawText (juce::String (delayMs, 3) + " ms", info.removeFromLeft (150), juce::Justification::centredLeft);
    g.drawText ("FEEDBACK " + juce::String (juce::roundToInt (fb)) + "%", info.removeFromLeft (180),
                juce::Justification::centredLeft);
    if (sync)
    {
        g.setColour (Gil::textDim);
        g.drawText (juce::String (juce::roundToInt ((float) bpm)) + " BPM", infoArea, juce::Justification::centredRight);
    }

    // Texto MORPH
    const float morph = proc.apvts.getRawParameterValue (ID::morph)->load();
    g.setFont (Gil::font (12.0f, juce::Font::bold));
    g.setColour (juce::Colours::white);
    g.drawText ("MORPH " + juce::String (juce::roundToInt (morph)) + "%",
                morphArea.withHeight (16), juce::Justification::centred);
}

void UltraDelayGilAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (20);

    auto header = r.removeFromTop (48);
    guideButton.setBounds (header.removeFromRight (70).reduced (0, 9));
    header.removeFromRight (10);
    nextButton.setBounds (header.removeFromRight (30).reduced (0, 9));
    presetBox.setBounds (header.removeFromRight (190).reduced (0, 9));
    prevButton.setBounds (header.removeFromRight (30).reduced (0, 9));

    r.removeFromTop (6);
    infoArea = r.removeFromTop (24);
    scope.setBounds (r.removeFromTop (230));
    r.removeFromTop (10);

    auto morphRow = r.removeFromTop (48);
    styleABox.setBounds (morphRow.removeFromLeft (180).reduced (0, 9));
    styleBBox.setBounds (morphRow.removeFromRight (180).reduced (0, 9));
    morphArea = morphRow.reduced (20, 0);
    morphSlider.setBounds (morphArea.withTrimmedTop (14));

    r.removeFromTop (8);

    // Columna NOTE + SYNC
    auto noteCol = r.removeFromLeft (110);
    noteLabel.setBounds (noteCol.removeFromTop (18));
    noteBox.setBounds (noteCol.removeFromTop (34).reduced (8, 4));
    noteCol.removeFromTop (6);
    syncButton.setBounds (noteCol.removeFromTop (30).reduced (14, 2));

    // Knobs
    Knob* knobs[] = { &timeKnob, &feedbackKnob, &mixKnob, &toneKnob, &lowcutKnob, &wobbleKnob, &duckKnob };
    const int kw = r.getWidth() / 7;
    for (auto* k : knobs)
    {
        auto col = r.removeFromLeft (kw);
        k->label.setBounds (col.removeFromTop (18));
        k->slider.setBounds (col);
    }

    guide.setBounds (getLocalBounds());
}
