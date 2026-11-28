#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

class RpsVintageCompAudioProcessor : public juce::AudioProcessor
{
public:
    RpsVintageCompAudioProcessor();
    ~RpsVintageCompAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> currentGainReductionDb { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    float nextAnalogNoise();

    double currentSampleRate = 44100.0;
    float envDb = -96.0f;
    float autoReleaseSlow = 0.4f;
    float fadeGain = 1.0f;
    int lastFadeMode = 0;

    std::array<float, 2> scPrevX { 0.0f, 0.0f };
    std::array<float, 2> scPrevY { 0.0f, 0.0f };
    uint32_t noiseSeed = 1234567u;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RpsVintageCompAudioProcessor)
};
