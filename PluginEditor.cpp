#include "PluginEditor.h"
#include <cmath>

namespace
{
    juce::String T (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    juce::Font boldFont (float size)
    {
        return juce::Font (juce::FontOptions (size, juce::Font::bold));
    }

    juce::Font plainFont (float size)
    {
        return juce::Font (juce::FontOptions (size));
    }

    const juce::Colour cream   { 0xffd8cdb0 };
    const juce::Colour ink     { 0xff3b2417 };
    const juce::Colour edge    { 0xff8b7d5a };
}

//==============================================================================
void TapeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float startA, float endA, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const float half = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 1.0f;
    const auto c = bounds.getCentre();
    const bool big = half > 60.0f;

    // Graduations
    g.setColour (juce::Colour (0xff4a3a2a));
    const int nTicks = 11;
    for (int i = 0; i < nTicks; ++i)
    {
        const float a = startA + (endA - startA) * (float) i / (float) (nTicks - 1);
        const float r1 = half * 0.86f, r2 = half;
        g.drawLine (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a),
                    c.x + r2 * std::sin (a), c.y - r2 * std::cos (a), big ? 2.4f : 1.8f);
    }

    // Corps en bakelite
    const float rb = half * 0.76f;
    g.setColour (juce::Colour (0xff1f120a));
    g.fillEllipse (c.x - rb - 1.5f, c.y - rb - 1.5f, 2.0f * (rb + 1.5f), 2.0f * (rb + 1.5f));
    g.setColour (juce::Colour (0xff3b2417));
    g.fillEllipse (c.x - rb, c.y - rb, 2.0f * rb, 2.0f * rb);

    // Moletage sur le gros bouton
    if (big)
    {
        g.setColour (juce::Colour (0xff5a3a22));
        for (int i = 0; i < 40; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 40.0f;
            g.drawLine (c.x + rb * 0.90f * std::sin (a), c.y - rb * 0.90f * std::cos (a),
                        c.x + rb * 0.98f * std::sin (a), c.y - rb * 0.98f * std::cos (a), 1.2f);
        }
    }

    const float ri = rb * 0.78f;
    g.setColour (juce::Colour (0xff4f301c));
    g.fillEllipse (c.x - ri, c.y - ri, 2.0f * ri, 2.0f * ri);
    g.setColour (juce::Colour (0xff2a180d));
    g.drawEllipse (c.x - ri, c.y - ri, 2.0f * ri, 2.0f * ri, 1.0f);

    // Index
    const float a = startA + sliderPos * (endA - startA);
    juce::Path p;
    p.startNewSubPath (c.x + ri * 0.20f * std::sin (a), c.y - ri * 0.20f * std::cos (a));
    p.lineTo (c.x + ri * 0.95f * std::sin (a), c.y - ri * 0.95f * std::cos (a));
    g.setColour (juce::Colour (0xfff1e6c8));
    g.strokePath (p, juce::PathStrokeType (big ? 5.0f : 3.2f, juce::PathStrokeType::curved,
                                           juce::PathStrokeType::rounded));
}

void TapeLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                                        bool highlighted, bool down)
{
    const auto r = b.getLocalBounds().toFloat();
    const float d = 24.0f;
    const auto led = juce::Rectangle<float> (d, d).withCentre ({ r.getCentreX(), r.getY() + d * 0.5f + 3.0f });
    const bool on = b.getToggleState();

    g.setColour (ink);
    g.fillEllipse (led.expanded (3.0f));

    juce::Colour fill = on ? juce::Colour (0xffe74c3c) : juce::Colour (0xff8b7d5a);
    if (! on && (highlighted || down))
        fill = fill.brighter (0.2f);
    g.setColour (fill);
    g.fillEllipse (led);

    if (on)
    {
        g.setColour (juce::Colour (0x66ffffff));
        g.fillEllipse (led.reduced (d * 0.3f).translated (-d * 0.08f, -d * 0.1f));
    }

    g.setColour (ink);
    g.setFont (boldFont (11.0f));
    g.drawText (b.getButtonText(), r.withTrimmedTop (led.getBottom() + 6.0f - r.getY()),
                juce::Justification::centredTop, false);
}

//==============================================================================
EchoRubanEditor::EchoRubanEditor (EchoRubanProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    setSize (520, 640);

    for (auto* s : { &timeS, &fbS, &driveS, &toneS, &mixS, &wowS, &grainS, &chaosS })
        setupKnob (*s);

    for (auto* b : { &pingB, &freezeB, &revB, &glitchB })
    {
        b->setLookAndFeel (&lnf);
        addAndMakeVisible (*b);
    }

    auto& v = proc.apvts;
    timeA  = std::make_unique<SA> (v, "time", timeS);
    fbA    = std::make_unique<SA> (v, "feedback", fbS);
    driveA = std::make_unique<SA> (v, "drive", driveS);
    toneA  = std::make_unique<SA> (v, "tone", toneS);
    mixA   = std::make_unique<SA> (v, "mix", mixS);
    wowA   = std::make_unique<SA> (v, "wow", wowS);
    grainA = std::make_unique<SA> (v, "grain", grainS);
    chaosA = std::make_unique<SA> (v, "chaos", chaosS);

    pingA   = std::make_unique<BA> (v, "pingpong", pingB);
    freezeA = std::make_unique<BA> (v, "freeze", freezeB);
    revA    = std::make_unique<BA> (v, "reverse", revB);
    glitchA = std::make_unique<BA> (v, "glitch", glitchB);

    // Double-clic = valeur par defaut
    timeS.setDoubleClickReturnValue (true, 400.0);
    fbS.setDoubleClickReturnValue (true, 0.4);
    driveS.setDoubleClickReturnValue (true, 0.3);
    toneS.setDoubleClickReturnValue (true, 0.6);
    mixS.setDoubleClickReturnValue (true, 0.35);
    wowS.setDoubleClickReturnValue (true, 0.2);
    grainS.setDoubleClickReturnValue (true, 0.1);
    chaosS.setDoubleClickReturnValue (true, 0.3);

    startTimerHz (30);
}

EchoRubanEditor::~EchoRubanEditor()
{
    stopTimer();
    for (auto* s : { &timeS, &fbS, &driveS, &toneS, &mixS, &wowS, &grainS, &chaosS })
        s->setLookAndFeel (nullptr);
    for (auto* b : { &pingB, &freezeB, &revB, &glitchB })
        b->setLookAndFeel (nullptr);
}

void EchoRubanEditor::setupKnob (juce::Slider& s)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                           juce::MathConstants<float>::pi * 2.75f, true);
    s.setMouseDragSensitivity (250);
    s.setLookAndFeel (&lnf);
    addAndMakeVisible (s);
}

void EchoRubanEditor::timerCallback()
{
    const bool frozen = proc.apvts.getRawParameterValue ("freeze")->load() > 0.5f;
    const bool rev = proc.apvts.getRawParameterValue ("reverse")->load() > 0.5f;
    const float target = frozen ? 0.0f : (rev ? -1.0f : 1.0f);
    reelSpeed += (target - reelSpeed) * 0.1f;
    reelAngle += reelSpeed * 0.12f;
    repaint (0, 0, getWidth(), 220);
}

void EchoRubanEditor::resized()
{
    timeS.setBounds (170, 228, 180, 180);

    fbS.setBounds (38, 220, 84, 84);
    driveS.setBounds (38, 330, 84, 84);
    toneS.setBounds (398, 220, 84, 84);
    mixS.setBounds (398, 330, 84, 84);

    wowS.setBounds (88, 458, 84, 84);
    grainS.setBounds (218, 458, 84, 84);
    chaosS.setBounds (348, 458, 84, 84);

    const int centres[4] = { 83, 201, 319, 437 };
    juce::ToggleButton* btns[4] = { &pingB, &freezeB, &revB, &glitchB };
    for (int i = 0; i < 4; ++i)
        btns[i]->setBounds (centres[i] - 55, 574, 110, 54);
}

void EchoRubanEditor::paint (juce::Graphics& g)
{
    // Panneau
    g.fillAll (cream);
    g.setColour (edge);
    g.drawRect (getLocalBounds(), 2);

    // Fenetre des bobines
    const auto win = juce::Rectangle<float> (24.0f, 20.0f, 472.0f, 112.0f);
    g.setColour (juce::Colour (0xff1b1713));
    g.fillRoundedRectangle (win, 10.0f);

    g.setColour (juce::Colour (0xff6b5640));
    g.drawLine (130.0f, 110.0f, 390.0f, 110.0f, 3.0f);

    const float cy = 76.0f;
    const float centresX[2] = { 130.0f, 390.0f };
    for (int k = 0; k < 2; ++k)
    {
        const float cx = centresX[k];
        g.setColour (juce::Colour (0xff2b241d));
        g.fillEllipse (cx - 42.0f, cy - 42.0f, 84.0f, 84.0f);
        g.setColour (edge);
        g.drawEllipse (cx - 42.0f, cy - 42.0f, 84.0f, 84.0f, 1.0f);
        g.setColour (juce::Colour (0xff5a4a35));
        g.fillEllipse (cx - 32.0f, cy - 32.0f, 64.0f, 64.0f);
        g.setColour (cream);
        g.fillEllipse (cx - 10.0f, cy - 10.0f, 20.0f, 20.0f);

        for (int s = 0; s < 3; ++s)
        {
            const float a = reelAngle + (float) s * juce::MathConstants<float>::twoPi / 3.0f;
            juce::Path sp;
            sp.startNewSubPath (cx, cy);
            sp.lineTo (cx + 25.0f * std::sin (a), cy - 25.0f * std::cos (a));
            g.setColour (cream);
            g.strokePath (sp, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
        }
    }

    g.setColour (juce::Colour (0xffe8d9a8));
    g.setFont (boldFont (20.0f));
    g.drawText (T ("ÉCHO RUBAN"), 160, 52, 200, 26, juce::Justification::centred);
    g.setColour (juce::Colour (0xffb9a878));
    g.setFont (plainFont (12.0f));
    g.drawText (T ("STÉRÉO · LAMPE"), 160, 78, 200, 16, juce::Justification::centred);

    // Afficheur de duree
    const auto disp = juce::Rectangle<float> (160.0f, 146.0f, 200.0f, 68.0f);
    g.setColour (juce::Colour (0xff050505));
    g.fillRoundedRectangle (disp, 6.0f);
    g.setColour (juce::Colour (0xffc9a24b));
    g.drawRoundedRectangle (disp, 6.0f, 1.5f);

    const float ms = proc.apvts.getRawParameterValue ("time")->load();
    const float fb = proc.apvts.getRawParameterValue ("feedback")->load();

    g.setColour (juce::Colour (0xffa85c1a));
    g.setFont (plainFont (10.0f));
    g.drawText (T ("DURÉE DU DELAY"), disp.withTrimmedTop (4.0f).withHeight (14.0f).toNearestInt(),
                juce::Justification::centred);

    g.setColour (juce::Colour (0xffff8a2b));
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 28.0f, juce::Font::bold)));
    const juce::String timeText = ms >= 1000.0f ? juce::String (ms / 1000.0f, 2) + " s"
                                                : juce::String (juce::roundToInt (ms)) + " ms";
    g.drawText (timeText, disp.withTrimmedTop (16.0f).withHeight (32.0f).toNearestInt(),
                juce::Justification::centred);

    g.setColour (juce::Colour (0xffc9a24b));
    g.setFont (plainFont (11.0f));
    g.drawText ("FEEDBACK " + juce::String (juce::roundToInt (fb * 100.0f)) + " %",
                disp.withTrimmedTop (50.0f).withHeight (14.0f).toNearestInt(),
                juce::Justification::centred);

    // Etiquettes des boutons
    g.setColour (ink);
    g.setFont (boldFont (11.0f));
    auto label = [&] (const juce::Component& c, const char* txt)
    {
        g.drawText (T (txt), c.getX() - 30, c.getY() + (int) ((float) c.getHeight() * 0.9f),
                    c.getWidth() + 60, 16, juce::Justification::centred);
    };

    g.setFont (boldFont (13.0f));
    label (timeS, "DURÉE");
    g.setFont (boldFont (11.0f));
    label (fbS, "FEEDBACK");
    label (driveS, "LAMPE");
    label (toneS, "TON");
    label (mixS, "MIX");
    label (wowS, "WOW");
    label (grainS, "GRAIN");
    label (chaosS, "CHAOS");
}
