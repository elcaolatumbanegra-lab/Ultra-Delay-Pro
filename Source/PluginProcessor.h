#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>

//==============================================================================
// IDs de parámetros
namespace ID
{
    inline constexpr const char* sync     = "sync";
    inline constexpr const char* note     = "note";
    inline constexpr const char* time     = "time";
    inline constexpr const char* feedback = "feedback";
    inline constexpr const char* mix      = "mix";
    inline constexpr const char* tone     = "tone";
    inline constexpr const char* lowcut   = "lowcut";
    inline constexpr const char* wobble   = "wobble";
    inline constexpr const char* duck     = "duck";
    inline constexpr const char* morph    = "morph";
    inline constexpr const char* styleA   = "styleA";
    inline constexpr const char* styleB   = "styleB";
}

//==============================================================================
// Valores de nota (beats = negras)
struct NoteDef { const char* name; float beats; };

inline const std::array<NoteDef, 14> kNotes {{
    { "1/32",  0.125f }, { "1/16T", 1.0f / 6.0f }, { "1/16", 0.25f }, { "1/16D", 0.375f },
    { "1/8T",  1.0f / 3.0f }, { "1/8", 0.5f }, { "1/8D", 0.75f },
    { "1/4T",  2.0f / 3.0f }, { "1/4", 1.0f }, { "1/4D", 1.5f },
    { "1/2T",  4.0f / 3.0f }, { "1/2", 2.0f }, { "1/2D", 3.0f }, { "1/1", 4.0f }
}};

//==============================================================================
// "Estilos" (sabores) que se mezclan con el MORPH entre A y B
struct Flavor
{
    const char* name;
    float pingPong;    // 0..1 realimentación cruzada L<->R
    float drive;       // 0..1 saturación en el feedback
    float wobbleRate;  // 0..1 velocidad del wobble
    float diffusion;   // 0..1 difusión (allpass) -> "ooze"
    float toneShift;   // octavas de desplazamiento del filtro Tone
};

inline const std::array<Flavor, 6> kFlavors {{
    { "Hook Halo",       0.25f, 0.15f, 0.60f, 0.25f,  0.2f },
    { "Infinite Ooze",   0.50f, 0.60f, 0.25f, 0.60f, -0.6f },
    { "Tape Echo",       0.00f, 0.50f, 1.00f, 0.00f, -0.4f },
    { "Dub Chamber",     0.10f, 0.70f, 0.35f, 0.35f, -1.0f },
    { "Ping Pong Glass", 1.00f, 0.00f, 0.80f, 0.10f,  0.5f },
    { "Clean Slap",      0.00f, 0.00f, 0.50f, 0.00f,  0.0f }
}};

//==============================================================================
// Presets de fábrica
struct Preset
{
    const char* name;
    bool  sync;
    int   note;
    float timeMs, feedback, mix, tone, lowcut, wobble, duck;
    int   styleA, styleB;
    float morph;
};

inline const std::array<Preset, 7> kPresets {{
    { "Init",            true,  6, 321.429f, 40.f, 30.f,  8000.f, 120.f,  0.f,  0.f, 0, 1,  0.f },
    { "Hook Halo",       true,  6, 321.429f, 45.f, 35.f,  9000.f, 150.f, 20.f, 10.f, 0, 1,  0.f },
    { "Infinite Ooze",   true,  8, 500.f,    78.f, 40.f,  4500.f, 200.f, 45.f, 25.f, 1, 3, 30.f },
    { "Tape Echo",       false, 5, 380.f,    50.f, 30.f,  3500.f, 200.f, 35.f,  0.f, 2, 3,  0.f },
    { "Dub Chamber",     true,  9, 500.f,    65.f, 40.f,  2500.f, 300.f, 25.f, 30.f, 3, 1, 50.f },
    { "Ping Pong Glass", true,  5, 250.f,    45.f, 35.f, 12000.f, 250.f,  5.f, 15.f, 4, 0,  0.f },
    { "Slapback",        false, 5, 110.f,    15.f, 25.f,  6000.f, 150.f,  0.f,  0.f, 5, 2,  0.f }
}};

//==============================================================================
class UltraDelayGilAudioProcessor : public juce::AudioProcessor
{
public:
    UltraDelayGilAudioProcessor();
    ~UltraDelayGilAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Ultra Delay Gil"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return (int) kPresets.size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static float computeDelayMs (bool sync, int noteIdx, float timeMs, double bpm);

    juce::AudioProcessorValueTreeState apvts;

    // Datos para la pantalla (escritos por el audio thread, leídos por la GUI)
    static constexpr int historySize = 256;      // 256 columnas = 2 segundos
    std::array<std::atomic<float>, historySize> history;
    std::atomic<int>   historyHead { 0 };
    std::atomic<float> lastBpm { 120.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setParamReal (const char* id, float realValue);

    struct FbCoefs { float aHP, aLP, g, drive; };
    float processFeedback (int ch, float x, const FbCoefs& k);
    static float readHermite (const std::vector<float>& buf, int writePos, float delaySamples);

    double sampleRate = 44100.0;
    int currentProgram = 0;

    std::vector<float> delayBuf[2];
    int writePos = 0;

    float hpState[2] {}, lp1[2] {}, lp2[2] {};
    std::vector<float> apBuf[2];
    int apPos[2] {}, apLen[2] {};

    juce::SmoothedValue<float> delaySm, fbSm, mixSm, wobSm, duckSm;
    bool firstBlock = true;

    float lfoPhase = 0.f;
    float duckEnv = 0.f;

    int hopSamples = 512, hopCount = 0;
    float hopPeak = 0.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UltraDelayGilAudioProcessor)
};
