#pragma once

#include "PluginProcessor.h"

class TapeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class EchoRubanEditor : public juce::AudioProcessorEditor,
                        private juce::Timer
{
public:
    explicit EchoRubanEditor (EchoRubanProcessor&);
    ~EchoRubanEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider& s);

    EchoRubanProcessor& proc;
    TapeLookAndFeel lnf;

    juce::Slider timeS, fbS, driveS, toneS, mixS, wowS, grainS, chaosS;
    juce::ToggleButton pingB { "PING-PONG" }, freezeB { "GEL" }, revB { "REVERSE" }, glitchB { "GLITCH" };

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> timeA, fbA, driveA, toneA, mixA, wowA, grainA, chaosA;
    std::unique_ptr<BA> pingA, freezeA, revA, glitchA;

    float reelAngle = 0.0f;
    float reelSpeed = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EchoRubanEditor)
};
