#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>

class EchoRubanProcessor : public juce::AudioProcessor
{
public:
    EchoRubanProcessor();
    ~EchoRubanProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Echo Ruban"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float reverseRead (int channel);
    void stepGlitch (bool on, float chaos, float fsF);

    struct Grain
    {
        int phase = 0;
        int len = 1;
        int start = 0;
    };

    struct Glitch
    {
        int countdown = 0;
        int remaining = 0;
        float mult = 1.0f;
        float fbBoost = 0.0f;
        bool freeze = false;
    };

    std::atomic<float>* timeP = nullptr;
    std::atomic<float>* fbP = nullptr;
    std::atomic<float>* driveP = nullptr;
    std::atomic<float>* toneP = nullptr;
    std::atomic<float>* mixP = nullptr;
    std::atomic<float>* wowP = nullptr;
    std::atomic<float>* grainP = nullptr;
    std::atomic<float>* chaosP = nullptr;
    std::atomic<float>* pingP = nullptr;
    std::atomic<float>* freezeP = nullptr;
    std::atomic<float>* revP = nullptr;
    std::atomic<float>* glitchP = nullptr;

    double fs = 44100.0;
    int bufSize = 0;
    int writePos = 0;
    std::array<std::vector<float>, 2> buf;

    float delaySm = 17640.0f;
    float slewCoef = 0.001f;
    float wowPh1 = 0.0f;
    float wowPh2 = 0.0f;
    float freezeAmt = 0.0f;
    float revAmt = 0.0f;
    float ppAmt = 0.0f;

    std::array<float, 2> lp1 {}, lp2 {}, hpX {}, hpY {};
    Grain grains[2][2];
    Glitch glitch;
    juce::Random rng;

    juce::SmoothedValue<float> fbSm, driveSm, toneSm, mixSm, wowSm, grainSm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EchoRubanProcessor)
};
