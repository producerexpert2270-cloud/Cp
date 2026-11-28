#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

RpsVintageCompAudioProcessor::RpsVintageCompAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
RpsVintageCompAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "threshold", 1 }, "THRESHOLD",
        juce::NormalisableRange<float>(-15.0f, 15.0f, 0.1f), -3.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "scFilter", 1 }, "SC FILTER",
        juce::NormalisableRange<float>(0.0f, 500.0f, 1.0f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "makeup", 1 }, "MAKE-UP",
        juce::NormalisableRange<float>(-5.0f, 15.0f, 0.1f), 2.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "attack", 1 }, "ATTACK",
        juce::StringArray { ".1", ".3", "1", "3", "10", "30" }, 2));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "mix", 1 }, "MIX",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 100.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "release", 1 }, "RELEASE",
        juce::StringArray { ".1", ".3", ".6", "1.2", "Auto" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "ratio", 1 }, "RATIO",
        juce::StringArray { "2", "4", "10" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "trim", 1 }, "TRIM",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "rateS", 1 }, "RATE-S",
        juce::NormalisableRange<float>(1.0f, 60.0f, 0.1f), 10.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "inActive", 1 }, "IN", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "analogActive", 1 }, "ANALOG", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "fadeMode", 1 }, "FADE",
        juce::StringArray { "OFF", "OUT", "IN" }, 0));

    return { params.begin(), params.end() };
}

void RpsVintageCompAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = std::max(8000.0, sampleRate);
    envDb = -96.0f;
    autoReleaseSlow = 0.4f;
    scPrevX.fill(0.0f);
    scPrevY.fill(0.0f);
}

void RpsVintageCompAudioProcessor::releaseResources() {}

bool RpsVintageCompAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == mainOut;
}

float RpsVintageCompAudioProcessor::nextAnalogNoise()
{
    noiseSeed = noiseSeed * 1664525u + 1013904223u;
    return (static_cast<float>(noiseSeed) / static_cast<float>(0xFFFFFFFFu)) * 2.0f - 1.0f;
}

void RpsVintageCompAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(2, buffer.getNumChannels());
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    const float thresholdDbfs = apvts.getRawParameterValue("threshold")->load() - 18.0f;
    const float scHz = apvts.getRawParameterValue("scFilter")->load();
    const float makeupLin = std::pow(10.0f, apvts.getRawParameterValue("makeup")->load() / 20.0f);
    const float mixWet = apvts.getRawParameterValue("mix")->load() / 100.0f;
    const float trimLin = std::pow(10.0f, apvts.getRawParameterValue("trim")->load() / 20.0f);
    const float rateS = std::max(1.0f, apvts.getRawParameterValue("rateS")->load());

    const int attackIdx = static_cast<int>(apvts.getRawParameterValue("attack")->load());
    constexpr float attackTable[6] = { 0.1f, 0.3f, 1.0f, 3.0f, 10.0f, 30.0f };
    const float attackSec = std::max(0.0001f, attackTable[std::clamp(attackIdx, 0, 5)] * 0.001f);

    const int releaseIdx = static_cast<int>(apvts.getRawParameterValue("release")->load());
    constexpr float releaseTable[4] = { 0.1f, 0.3f, 0.6f, 1.2f };
    const bool isAutoRelease = (releaseIdx >= 4);
    const float manualReleaseSec = isAutoRelease ? 0.35f : releaseTable[std::clamp(releaseIdx, 0, 3)];

    const int ratioIdx = static_cast<int>(apvts.getRawParameterValue("ratio")->load());
    constexpr float ratioTable[3] = { 2.0f, 4.0f, 10.0f };
    const float ratio = ratioTable[std::clamp(ratioIdx, 0, 2)];

    const bool isBypass = (apvts.getRawParameterValue("inActive")->load() < 0.5f);
    const bool isAnalog = (apvts.getRawParameterValue("analogActive")->load() >= 0.5f);
    const int fadeMode = static_cast<int>(apvts.getRawParameterValue("fadeMode")->load());

    if (fadeMode == 0)
        fadeGain = 1.0f;
    else if (fadeMode == 2 && lastFadeMode != 2)
        fadeGain = 0.0f;
    else if (fadeMode == 1 && lastFadeMode != 1 && fadeGain <= 0.01f)
        fadeGain = 1.0f;
    lastFadeMode = fadeMode;

    const float sr = static_cast<float>(currentSampleRate);
    const float attCoeff = std::exp(-1.0f / (attackSec * sr));

    float hpAlpha = 0.0f;
    if (scHz > 5.0f)
    {
        const float rc = 1.0f / (2.0f * juce::MathConstants<float>::pi * scHz);
        const float dt = 1.0f / sr;
        hpAlpha = rc / (rc + dt);
    }

    float maxGrDb = 0.0f;
    const float fadeStep = 1.0f / (rateS * sr);

    for (int i = 0; i < numSamples; ++i)
    {
        if (fadeMode == 1)
            fadeGain = std::max(0.0f, fadeGain - fadeStep);
        else if (fadeMode == 2)
            fadeGain = std::min(1.0f, fadeGain + fadeStep);

        float scPeak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float x = buffer.getSample(ch, i);
            float scSample = x;
            if (scHz > 5.0f)
            {
                const float y = hpAlpha * (scPrevY[ch] + x - scPrevX[ch]);
                scPrevX[ch] = x;
                scPrevY[ch] = y;
                scSample = y;
            }
            scPeak = std::max(scPeak, std::abs(scSample));
        }

        const float scDb = 20.0f * std::log10(std::max(scPeak, 1.0e-6f));

        float effReleaseSec = manualReleaseSec;
        if (isAutoRelease)
        {
            const float over = std::max(0.0f, scDb - thresholdDbfs);
            const float targetSlow = std::min(1.4f, 0.18f + over * 0.045f);
            autoReleaseSlow = autoReleaseSlow * 0.999f + targetSlow * 0.001f;
            effReleaseSec = autoReleaseSlow;
        }
        const float relCoeff = std::exp(-1.0f / (effReleaseSec * sr));

        if (scDb > envDb)
            envDb = attCoeff * envDb + (1.0f - attCoeff) * scDb;
        else
            envDb = relCoeff * envDb + (1.0f - relCoeff) * scDb;

        constexpr float knee = 4.0f;
        constexpr float halfKnee = knee * 0.5f;
        const float diff = envDb - thresholdDbfs;
        float grDb = 0.0f;

        if (diff >= halfKnee)
            grDb = diff * (1.0f - 1.0f / ratio);
        else if (diff > -halfKnee)
        {
            const float k = diff + halfKnee;
            grDb = ((1.0f - 1.0f / ratio) * k * k) / (2.0f * knee);
        }

        maxGrDb = std::max(maxGrDb, grDb);
        const float compLin = std::pow(10.0f, -grDb / 20.0f);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = buffer.getSample(ch, i);
            if (isBypass)
            {
                buffer.setSample(ch, i, dry * fadeGain);
            }
            else
            {
                float wet = dry * compLin * makeupLin;
                if (isAnalog)
                {
                    constexpr float drive = 1.25f;
                    wet = (std::tanh(wet * drive + 0.025f) - std::tanh(0.025f)) / drive;
                    wet += nextAnalogNoise() * 0.000045f;
                }
                float out = (dry * (1.0f - mixWet) + wet * mixWet) * trimLin * fadeGain;
                if (out > 0.98f || out < -0.98f)
                    out = std::tanh(out);
                buffer.setSample(ch, i, out);
            }
        }
    }

    currentGainReductionDb.store(isBypass ? 0.0f : maxGrDb, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* RpsVintageCompAudioProcessor::createEditor()
{
    return new RpsVintageCompAudioProcessorEditor(*this);
}

void RpsVintageCompAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void RpsVintageCompAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RpsVintageCompAudioProcessor();
}
