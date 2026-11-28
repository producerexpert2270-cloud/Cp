#include "PluginEditor.h"
#include <cmath>

static juce::Font makeBoldFont(float size)
{
#if JUCE_MAJOR_VERSION >= 8
    return juce::Font(juce::FontOptions(size).withStyle("Bold"));
#else
    return juce::Font(size, juce::Font::bold);
#endif
}

void RpsKnobLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle,
                                          float rotaryEndAngle, juce::Slider& slider)
{
    const bool isBlackCenter = slider.getProperties().getWithDefault("isBlack", false);
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height));
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float radius = isBlackCenter ? 15.5f : 22.0f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillEllipse(cx - radius, cy - radius + 2.5f, radius * 2.0f, radius * 2.0f);

    if (isBlackCenter)
    {
        juce::ColourGradient grad(juce::Colour(0xff3c4048), cx - 5.0f, cy - 6.0f,
                                  juce::Colour(0xff0f1013), cx + radius, cy + radius, true);
        g.setGradientFill(grad);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        g.setColour(juce::Colour(0xff08090b));
        g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);

        juce::Path pointer;
        pointer.addRoundedRectangle(-1.2f, -radius + 2.0f, 2.4f, radius * 0.62f, 1.0f);
        g.setColour(juce::Colour(0xfff1f3f5));
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
    }
    else
    {
        // Outer dark knurled collar
        g.setColour(juce::Colour(0xff1b1d21));
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        const float innerR = radius - 3.5f;
        juce::ColourGradient silverGrad(juce::Colour(0xffdedad0), cx - 6.0f, cy - 6.0f,
                                        juce::Colour(0xff8c877b), cx + innerR, cy + innerR, true);
        g.setGradientFill(silverGrad);
        g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

        g.setColour(juce::Colour(0xff16171a));
        g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

        juce::Path pointer;
        pointer.addRoundedRectangle(-1.3f, -innerR + 2.0f, 2.6f, innerR * 0.68f, 1.0f);
        g.setColour(juce::Colour(0xff16171a));
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
    }
}

void RpsVuMeterComponent::setGainReductionDb(float targetDb)
{
    const float clamped = std::clamp(targetDb, 0.0f, 20.0f);
    const float speed = (clamped > displayedDb) ? 0.45f : 0.16f;
    displayedDb += (clamped - displayedDb) * speed;
    repaint();
}

void RpsVuMeterComponent::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff17191c));
    g.fillRoundedRectangle(b, 3.0f);
    g.setColour(juce::Colour(0xff0b0c0e));
    g.drawRoundedRectangle(b, 3.0f, 1.0f);

    const auto glass = b.reduced(11.0f, 10.0f).withTrimmedBottom(18.0f);
    juce::ColourGradient glassBg(juce::Colour(0xff383d44), glass.getCentreX(), glass.getY() + 14.0f,
                                 juce::Colour(0xff16181c), glass.getCentreX(), glass.getBottom(), true);
    g.setGradientFill(glassBg);
    g.fillRoundedRectangle(glass, 2.0f);

    const float cx = glass.getCentreX();
    const float cy = glass.getBottom() + 34.0f;
    constexpr float minAngle = -0.733f; // -42 deg
    constexpr float maxAngle = 0.733f;  // +42 deg

    g.setColour(juce::Colour(0xffd4d7dc));
    g.setFont(makeBoldFont(10.0f));
    for (int i = 0; i <= 5; ++i)
    {
        const float frac = static_cast<float>(i) / 5.0f;
        const float a = minAngle + frac * (maxAngle - minAngle) - juce::MathConstants<float>::halfPi;
        const float x1 = cx + 74.0f * std::cos(a);
        const float y1 = cy + 74.0f * std::sin(a);
        const float x2 = cx + 86.0f * std::cos(a);
        const float y2 = cy + 86.0f * std::sin(a);
        g.drawLine(x1, y1, x2, y2, 1.2f);

        const float tx = cx + 97.0f * std::cos(a);
        const float ty = cy + 97.0f * std::sin(a);
        g.drawText(juce::String(i * 4), static_cast<int>(tx) - 10, static_cast<int>(ty) - 6, 20, 12,
                   juce::Justification::centred);
    }

    g.drawText("dB", static_cast<int>(glass.getX()), static_cast<int>(glass.getY()) + 46,
               static_cast<int>(glass.getWidth()), 12, juce::Justification::centred);
    g.drawText("COMPRESSION", static_cast<int>(glass.getX()), static_cast<int>(glass.getY()) + 58,
               static_cast<int>(glass.getWidth()), 12, juce::Justification::centred);

    // Needle
    const float needleAngle = minAngle + (displayedDb / 20.0f) * (maxAngle - minAngle)
                              - juce::MathConstants<float>::halfPi;
    g.saveState();
    g.reduceClipRegion(glass.toNearestInt());
    g.setColour(juce::Colour(0xffeef0f3));
    g.drawLine(cx, cy, cx + 92.0f * std::cos(needleAngle), cy + 92.0f * std::sin(needleAngle), 1.7f);
    g.restoreState();

    // Calibration screw
    g.setColour(juce::Colour(0xff101114));
    g.fillEllipse(cx - 6.0f, glass.getBottom() + 6.0f, 12.0f, 12.0f);
}

RpsVintageCompAudioProcessorEditor::RpsVintageCompAudioProcessorEditor(RpsVintageCompAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(330, 575);
    addAndMakeVisible(vuMeter);

    configureKnob(thresholdKnob, false);
    configureKnob(scFilterKnob, true);
    configureKnob(makeupKnob, false);
    configureKnob(attackKnob, false);
    configureKnob(mixKnob, true);
    configureKnob(releaseKnob, false);
    configureKnob(ratioKnob, false);
    configureKnob(trimKnob, true);
    configureKnob(rateSKnob, false);

    ratioKnob.setRotaryParameters(-0.77f, 0.77f, true);
    attackKnob.setRotaryParameters(-1.88f, 1.88f, true);
    releaseKnob.setRotaryParameters(-1.81f, 1.81f, true);

    thresholdAtt = std::make_unique<SliderAttachment>(p.apvts, "threshold", thresholdKnob);
    scFilterAtt = std::make_unique<SliderAttachment>(p.apvts, "scFilter", scFilterKnob);
    makeupAtt = std::make_unique<SliderAttachment>(p.apvts, "makeup", makeupKnob);
    attackAtt = std::make_unique<SliderAttachment>(p.apvts, "attack", attackKnob);
    mixAtt = std::make_unique<SliderAttachment>(p.apvts, "mix", mixKnob);
    releaseAtt = std::make_unique<SliderAttachment>(p.apvts, "release", releaseKnob);
    ratioAtt = std::make_unique<SliderAttachment>(p.apvts, "ratio", ratioKnob);
    trimAtt = std::make_unique<SliderAttachment>(p.apvts, "trim", trimKnob);
    rateSAtt = std::make_unique<SliderAttachment>(p.apvts, "rateS", rateSKnob);

    inButton.setClickingTogglesState(true);
    analogButton.setClickingTogglesState(true);
    inAtt = std::make_unique<ButtonAttachment>(p.apvts, "inActive", inButton);
    analogAtt = std::make_unique<ButtonAttachment>(p.apvts, "analogActive", analogButton);

    fadeButton.onClick = [this]
    {
        auto* param = audioProcessor.apvts.getParameter("fadeMode");
        const int cur = static_cast<int>(audioProcessor.apvts.getRawParameterValue("fadeMode")->load());
        const int next = (cur + 1) % 3;
        param->setValueNotifyingHost(static_cast<float>(next) / 2.0f);
        updateButtonAppearance();
    };

    addAndMakeVisible(inButton);
    addAndMakeVisible(analogButton);
    addAndMakeVisible(fadeButton);

    updateButtonAppearance();
    startTimerHz(30);
}

RpsVintageCompAudioProcessorEditor::~RpsVintageCompAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void RpsVintageCompAudioProcessorEditor::configureKnob(juce::Slider& slider, bool isBlackCenter)
{
    slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.getProperties().set("isBlack", isBlackCenter);
    slider.setLookAndFeel(&knobLnf);
    addAndMakeVisible(slider);
}

void RpsVintageCompAudioProcessorEditor::updateButtonAppearance()
{
    const bool inOn = audioProcessor.apvts.getRawParameterValue("inActive")->load() >= 0.5f;
    const bool analogOn = audioProcessor.apvts.getRawParameterValue("analogActive")->load() >= 0.5f;
    const int fadeMode = static_cast<int>(audioProcessor.apvts.getRawParameterValue("fadeMode")->load());

    inButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xfff4be89));
    inButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff5a5e65));
    inButton.setColour(juce::TextButton::textColourOnId, juce::Colour(0xff1c1510));
    inButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff17191c));

    analogButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffeca154));
    analogButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff5a5e65));
    analogButton.setColour(juce::TextButton::textColourOnId, juce::Colour(0xff1a120b));
    analogButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff17191c));

    fadeButton.setButtonText(fadeMode == 0 ? "FADE\nOFF" : (fadeMode == 1 ? "FADE\nOUT" : "FADE\nIN"));
    fadeButton.setColour(juce::TextButton::buttonColourId,
                         fadeMode == 0 ? juce::Colour(0xff5a5e65) : juce::Colour(0xfff08a4b));
    fadeButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff17191c));
    juce::ignoreUnused(inOn, analogOn);
}

void RpsVintageCompAudioProcessorEditor::timerCallback()
{
    vuMeter.setGainReductionDb(audioProcessor.currentGainReductionDb.load(std::memory_order_relaxed));
    updateButtonAppearance();
}

void RpsVintageCompAudioProcessorEditor::paint(juce::Graphics& g)
{
    juce::ColourGradient bg(juce::Colour(0xff2b2d31), 0.0f, 0.0f,
                            juce::Colour(0xff1a1c1f), 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(bg);
    g.fillAll();

    g.setColour(juce::Colour(0xffc7cbd2));
    g.setFont(makeBoldFont(11.5f));
    g.drawText("RPS VINTAGE COMP", 0, 146, getWidth(), 16, juce::Justification::centred);

    g.setFont(makeBoldFont(10.5f));
    g.drawText("THRESHOLD", 16, 244, 92, 14, juce::Justification::centred);
    g.drawText("SC FILTER", 119, 256, 92, 14, juce::Justification::centred);
    g.drawText("MAKE-UP", 222, 244, 92, 14, juce::Justification::centred);

    g.drawText("ATTACK", 16, 338, 92, 14, juce::Justification::centred);
    g.drawText("MIX", 119, 350, 92, 14, juce::Justification::centred);
    g.drawText("RELEASE", 222, 338, 92, 14, juce::Justification::centred);

    g.drawText("RATIO", 16, 432, 92, 14, juce::Justification::centred);
    g.drawText("TRIM", 119, 444, 92, 14, juce::Justification::centred);
    g.drawText("RATE-S", 222, 432, 92, 14, juce::Justification::centred);
}

void RpsVintageCompAudioProcessorEditor::resized()
{
    vuMeter.setBounds(46, 14, 238, 122);

    thresholdKnob.setBounds(24, 174, 76, 70);
    scFilterKnob.setBounds(132, 198, 66, 58);
    makeupKnob.setBounds(230, 174, 76, 70);

    attackKnob.setBounds(24, 268, 76, 70);
    mixKnob.setBounds(132, 292, 66, 58);
    releaseKnob.setBounds(230, 268, 76, 70);

    ratioKnob.setBounds(24, 362, 76, 70);
    trimKnob.setBounds(132, 386, 66, 58);
    rateSKnob.setBounds(230, 362, 76, 70);

    inButton.setBounds(34, 488, 58, 56);
    analogButton.setBounds(136, 488, 58, 56);
    fadeButton.setBounds(238, 488, 58, 56);
}
