#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class RpsKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;
};

class RpsVuMeterComponent : public juce::Component
{
public:
    void setGainReductionDb(float db);
    void paint(juce::Graphics&) override;

private:
    float displayedDb = 0.0f;
};

class RpsVintageCompAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit RpsVintageCompAudioProcessorEditor(RpsVintageCompAudioProcessor&);
    ~RpsVintageCompAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void configureKnob(juce::Slider& slider, bool isBlackCenter);
    void updateButtonAppearance();

    RpsVintageCompAudioProcessor& audioProcessor;
    RpsKnobLookAndFeel knobLnf;
    RpsVuMeterComponent vuMeter;

    juce::Slider thresholdKnob, scFilterKnob, makeupKnob;
    juce::Slider attackKnob, mixKnob, releaseKnob;
    juce::Slider ratioKnob, trimKnob, rateSKnob;

    juce::TextButton inButton { "IN" };
    juce::TextButton analogButton { "ANALOG" };
    juce::TextButton fadeButton { "FADE\nOFF" };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> thresholdAtt, scFilterAtt, makeupAtt;
    std::unique_ptr<SliderAttachment> attackAtt, mixAtt, releaseAtt;
    std::unique_ptr<SliderAttachment> ratioAtt, trimAtt, rateSAtt;
    std::unique_ptr<ButtonAttachment> inAtt, analogAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RpsVintageCompAudioProcessorEditor)
};
