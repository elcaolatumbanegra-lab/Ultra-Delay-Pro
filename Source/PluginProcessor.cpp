#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
UltraDelayGilAudioProcessor::UltraDelayGilAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (auto& h : history) h.store (0.f);
}

juce::AudioProcessorValueTreeState::ParameterLayout UltraDelayGilAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    StringArray noteNames, flavorNames;
    for (auto& n : kNotes)   noteNames.add (n.name);
    for (auto& f : kFlavors) flavorNames.add (f.name);

    layout.add (std::make_unique<AudioParameterBool>   (ParameterID { ID::sync, 1 }, "Sync", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::note, 1 }, "Note", noteNames, 6));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { ID::time, 1 }, "Time",
                    NormalisableRange<float> (2.0f, 2000.0f, 0.001f, 0.4f), 321.429f));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { ID::feedback, 1 }, "Feedback",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 40.0f));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { ID::mix, 1 }, "Mix",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { ID::tone, 1 }, "Tone",
                    NormalisableRange<float> (200.0f, 20000.0f, 1.0f, 0.3f), 8000.0f));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { ID::lowcut, 1 }, "Low Cut",
                    NormalisableRange<float> (20.0f, 1000.0f, 1.0f, 0.4f), 120.0f));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { ID::wobble, 1 }, "Wobble",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { ID::duck, 1 }, "Duck",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { ID::morph, 1 }, "Morph",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::styleA, 1 }, "Style A", flavorNames, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ID::styleB, 1 }, "Style B", flavorNames, 1));

    return layout;
}

//==============================================================================
bool UltraDelayGilAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono()) && in == out;
}

float UltraDelayGilAudioProcessor::computeDelayMs (bool sync, int noteIdx, float timeMs, double bpm)
{
    noteIdx = juce::jlimit (0, (int) kNotes.size() - 1, noteIdx);
    const float ms = sync ? (float) (60000.0 / bpm * kNotes[(size_t) noteIdx].beats) : timeMs;
    return juce::jlimit (2.0f, 7500.0f, ms);
}

//==============================================================================
void UltraDelayGilAudioProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    const size_t size = (size_t) (sr * 8.0) + 16;

    for (int c = 0; c < 2; ++c)
    {
        delayBuf[c].assign (size, 0.f);
        hpState[c] = lp1[c] = lp2[c] = 0.f;
        apLen[c] = juce::jmax (8, (int) (sr * (c == 0 ? 0.0071 : 0.0083)));
        apBuf[c].assign ((size_t) apLen[c], 0.f);
        apPos[c] = 0;
    }
    writePos = 0;

    delaySm.reset (sr, 0.08);
    fbSm.reset   (sr, 0.03);
    mixSm.reset  (sr, 0.03);
    wobSm.reset  (sr, 0.05);
    duckSm.reset (sr, 0.03);
    firstBlock = true;

    lfoPhase = 0.f;
    duckEnv = 0.f;
    hopSamples = juce::jmax (1, (int) (sr * 2.0 / historySize));
    hopCount = 0;
    hopPeak = 0.f;
    for (auto& h : history) h.store (0.f);
    historyHead.store (0);
}

//==============================================================================
float UltraDelayGilAudioProcessor::readHermite (const std::vector<float>& b, int w, float d)
{
    const int size = (int) b.size();
    float idx = (float) w - d;
    while (idx < 0.f) idx += (float) size;

    const int i1 = (int) idx;
    const float f = idx - (float) i1;
    const int i0 = (i1 - 1 + size) % size;
    const int i2 = (i1 + 1) % size;
    const int i3 = (i1 + 2) % size;
    const int j1 = i1 % size;

    const float y0 = b[(size_t) i0], y1 = b[(size_t) j1], y2 = b[(size_t) i2], y3 = b[(size_t) i3];
    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + c0;
}

float UltraDelayGilAudioProcessor::processFeedback (int ch, float x, const FbCoefs& k)
{
    // Low cut (paso alto 1 polo)
    hpState[ch] += k.aHP * (x - hpState[ch]);
    x -= hpState[ch];

    // Tone (paso bajo 2 polos en cascada)
    lp1[ch] += k.aLP * (x - lp1[ch]);
    lp2[ch] += k.aLP * (lp1[ch] - lp2[ch]);
    x = lp2[ch];

    // Difusión (allpass) -> "ooze"
    if (k.g > 0.001f)
    {
        const float d = apBuf[ch][(size_t) apPos[ch]];
        const float v = x - k.g * d;
        x = k.g * v + d;
        apBuf[ch][(size_t) apPos[ch]] = v;
        if (++apPos[ch] >= apLen[ch]) apPos[ch] = 0;
    }

    // Saturación suave (también mantiene estable el feedback alto)
    const float dr = 1.0f + k.drive * 3.0f;
    return std::tanh (x * dr) / dr;
}

//==============================================================================
void UltraDelayGilAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    if (numCh < 1 || delayBuf[0].empty()) return;

    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, numSamples);

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    // Tempo del host
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                bpm = *b;
    if (bpm < 20.0) bpm = 120.0;
    lastBpm.store ((float) bpm);

    const float sr = (float) sampleRate;
    const bool  sync = get (ID::sync) > 0.5f;
    const int   noteIdx = (int) std::lround (get (ID::note));
    const float delayMs = computeDelayMs (sync, noteIdx, get (ID::time), bpm);

    const float tgtDelay = delayMs * 0.001f * sr;
    const float tgtFb    = get (ID::feedback) * 0.01f * 0.995f;
    const float tgtMix   = get (ID::mix) * 0.01f;
    const float tgtWob   = get (ID::wobble) * 0.01f;
    const float tgtDuck  = get (ID::duck) * 0.01f;

    if (firstBlock)
    {
        delaySm.setCurrentAndTargetValue (tgtDelay);
        fbSm.setCurrentAndTargetValue (tgtFb);
        mixSm.setCurrentAndTargetValue (tgtMix);
        wobSm.setCurrentAndTargetValue (tgtWob);
        duckSm.setCurrentAndTargetValue (tgtDuck);
        firstBlock = false;
    }
    else
    {
        delaySm.setTargetValue (tgtDelay);
        fbSm.setTargetValue (tgtFb);
        mixSm.setTargetValue (tgtMix);
        wobSm.setTargetValue (tgtWob);
        duckSm.setTargetValue (tgtDuck);
    }

    // Morph entre estilo A y estilo B
    const auto& A = kFlavors[(size_t) juce::jlimit (0, (int) kFlavors.size() - 1, (int) std::lround (get (ID::styleA)))];
    const auto& B = kFlavors[(size_t) juce::jlimit (0, (int) kFlavors.size() - 1, (int) std::lround (get (ID::styleB)))];
    const float m = get (ID::morph) * 0.01f;
    auto lerp = [m] (float a, float b) { return a + (b - a) * m; };

    const float pingPong  = lerp (A.pingPong, B.pingPong);
    const float drive     = lerp (A.drive, B.drive);
    const float wobRateHz = 0.5f + lerp (A.wobbleRate, B.wobbleRate) * 3.0f;
    const float diffusion = lerp (A.diffusion, B.diffusion);
    const float toneShift = lerp (A.toneShift, B.toneShift);

    const float toneHz = juce::jlimit (100.0f, sr * 0.45f, get (ID::tone) * std::pow (2.0f, toneShift));
    const float lowHz  = juce::jlimit (10.0f, sr * 0.45f, get (ID::lowcut));

    FbCoefs k;
    k.aLP   = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * toneHz / sr);
    k.aHP   = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * lowHz  / sr);
    k.g     = diffusion * 0.6f;
    k.drive = drive;

    const float duckAtk = 1.0f - std::exp (-1.0f / (0.005f * sr));
    const float duckRel = 1.0f - std::exp (-1.0f / (0.200f * sr));
    const int   bufSize = (int) delayBuf[0].size();

    float* L = buffer.getWritePointer (0);
    float* R = numCh > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float dl   = delaySm.getNextValue();
        const float fb   = fbSm.getNextValue();
        const float mix  = mixSm.getNextValue();
        const float wob  = wobSm.getNextValue();
        const float duck = duckSm.getNextValue();

        lfoPhase += wobRateHz / sr;
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        const float depth = wob * 0.006f * sr;   // hasta 6 ms
        const float modL = depth * std::sin (juce::MathConstants<float>::twoPi * lfoPhase);
        const float modR = depth * std::sin (juce::MathConstants<float>::twoPi * (lfoPhase + 0.25f));

        const float inL = L[i];
        const float inR = R != nullptr ? R[i] : inL;

        const float wetL = readHermite (delayBuf[0], writePos, juce::jmax (2.0f, dl + modL));
        const float wetR = readHermite (delayBuf[1], writePos, juce::jmax (2.0f, dl + modR));

        // Realimentación con cruce (ping-pong)
        float fbL = wetL * (1.0f - pingPong) + wetR * pingPong;
        float fbR = wetR * (1.0f - pingPong) + wetL * pingPong;
        fbL = processFeedback (0, fbL, k);
        fbR = processFeedback (1, fbR, k);

        delayBuf[0][(size_t) writePos] = inL + fbL * fb;
        delayBuf[1][(size_t) writePos] = inR + fbR * fb;
        if (++writePos >= bufSize) writePos = 0;

        // Duck: baja las repeticiones mientras entra señal
        const float level = 0.5f * (std::abs (inL) + std::abs (inR));
        duckEnv += (level > duckEnv ? duckAtk : duckRel) * (level - duckEnv);
        const float duckGain = 1.0f - duck * juce::jmin (1.0f, duckEnv * 3.0f);

        const float outL = inL * (1.0f - mix) + wetL * duckGain * mix;
        const float outR = inR * (1.0f - mix) + wetR * duckGain * mix;
        L[i] = outL;
        if (R != nullptr) R[i] = outR;

        // Historial para la pantalla
        hopPeak = juce::jmax (hopPeak, std::abs (outL), std::abs (outR));
        if (++hopCount >= hopSamples)
        {
            const int h = historyHead.load();
            history[(size_t) h].store (hopPeak);
            historyHead.store ((h + 1) % historySize);
            hopCount = 0;
            hopPeak = 0.f;
        }
    }
}

//==============================================================================
void UltraDelayGilAudioProcessor::setParamReal (const char* id, float v)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (v));
}

void UltraDelayGilAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= (int) kPresets.size()) return;
    currentProgram = index;
    const auto& p = kPresets[(size_t) index];

    setParamReal (ID::sync,     p.sync ? 1.f : 0.f);
    setParamReal (ID::note,     (float) p.note);
    setParamReal (ID::time,     p.timeMs);
    setParamReal (ID::feedback, p.feedback);
    setParamReal (ID::mix,      p.mix);
    setParamReal (ID::tone,     p.tone);
    setParamReal (ID::lowcut,   p.lowcut);
    setParamReal (ID::wobble,   p.wobble);
    setParamReal (ID::duck,     p.duck);
    setParamReal (ID::styleA,   (float) p.styleA);
    setParamReal (ID::styleB,   (float) p.styleB);
    setParamReal (ID::morph,    p.morph);
}

const juce::String UltraDelayGilAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= (int) kPresets.size()) return {};
    return kPresets[(size_t) index].name;
}

void UltraDelayGilAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void UltraDelayGilAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* UltraDelayGilAudioProcessor::createEditor()
{
    return new UltraDelayGilAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new UltraDelayGilAudioProcessor();
}
