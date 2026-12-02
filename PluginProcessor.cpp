#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    constexpr float maxDelaySec = 3.0f;

    // Saturation type lampe : asymetrique (harmoniques paires) + compression douce
    inline float tube (float x, float drive)
    {
        const float g = 1.0f + 9.0f * drive;
        const float b = 0.25f * drive;
        return (std::tanh (g * x + b) - std::tanh (b)) / std::sqrt (g);
    }

    inline float hermite (float xm1, float x0, float x1, float x2, float t)
    {
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;
    }
}

EchoRubanProcessor::EchoRubanProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    timeP   = apvts.getRawParameterValue ("time");
    fbP     = apvts.getRawParameterValue ("feedback");
    driveP  = apvts.getRawParameterValue ("drive");
    toneP   = apvts.getRawParameterValue ("tone");
    mixP    = apvts.getRawParameterValue ("mix");
    wowP    = apvts.getRawParameterValue ("wow");
    grainP  = apvts.getRawParameterValue ("grain");
    chaosP  = apvts.getRawParameterValue ("chaos");
    pingP   = apvts.getRawParameterValue ("pingpong");
    freezeP = apvts.getRawParameterValue ("freeze");
    revP    = apvts.getRawParameterValue ("reverse");
    glitchP = apvts.getRawParameterValue ("glitch");
}

juce::AudioProcessorValueTreeState::ParameterLayout EchoRubanProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    // La duree est un parametre normal du plugin : Cubase peut donc l'enregistrer
    // en automation (mode Write) et la rejouer ensuite (mode Read).
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "time", 1 }, "Duree",
        NormalisableRange<float> (20.0f, 1500.0f, 0.1f, 0.4f), 400.0f,
        AudioParameterFloatAttributes().withLabel ("ms")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "feedback", 1 }, "Feedback",
        NormalisableRange<float> (0.0f, 1.1f, 0.001f), 0.4f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "drive", 1 }, "Lampe",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.3f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "tone", 1 }, "Ton",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.6f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "mix", 1 }, "Mix",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "wow", 1 }, "Wow",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.2f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "grain", 1 }, "Grain",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.1f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "chaos", 1 }, "Chaos",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.3f));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "pingpong", 1 }, "Ping-pong", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "freeze", 1 }, "Gel", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "reverse", 1 }, "Reverse", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "glitch", 1 }, "Glitch", false));

    return layout;
}

void EchoRubanProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate;
    bufSize = (int) (maxDelaySec * sampleRate) + 16;
    for (auto& b : buf)
        b.assign ((size_t) bufSize, 0.0f);
    writePos = 0;

    slewCoef = 1.0f - std::exp (-1.0f / (0.06f * (float) fs));
    delaySm = timeP->load() * 0.001f * (float) fs;

    const double ramp = 0.05;
    fbSm.reset (fs, ramp);    fbSm.setCurrentAndTargetValue (fbP->load());
    driveSm.reset (fs, ramp); driveSm.setCurrentAndTargetValue (driveP->load());
    toneSm.reset (fs, ramp);  toneSm.setCurrentAndTargetValue (toneP->load());
    mixSm.reset (fs, ramp);   mixSm.setCurrentAndTargetValue (mixP->load());
    wowSm.reset (fs, ramp);   wowSm.setCurrentAndTargetValue (wowP->load());
    grainSm.reset (fs, ramp); grainSm.setCurrentAndTargetValue (grainP->load());

    lp1.fill (0.0f); lp2.fill (0.0f); hpX.fill (0.0f); hpY.fill (0.0f);

    for (int c = 0; c < 2; ++c)
    {
        grains[c][0] = Grain { 1, 1, 0 };
        grains[c][1] = Grain { 1000, 2000, 0 };
    }

    glitch = Glitch {};
    glitch.countdown = (int) (0.25 * fs);
    freezeAmt = freezeP->load() > 0.5f ? 1.0f : 0.0f;
    revAmt = revP->load() > 0.5f ? 1.0f : 0.0f;
    ppAmt = pingP->load() > 0.5f ? 1.0f : 0.0f;
}

bool EchoRubanProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
           && out == layouts.getMainInputChannelSet();
}

float EchoRubanProcessor::reverseRead (int c)
{
    float out = 0.0f;
    for (int g = 0; g < 2; ++g)
    {
        auto& G = grains[c][g];
        if (G.phase >= G.len)
        {
            G.phase = 0;
            G.len = juce::jmax (512, (int) delaySm);
            G.start = writePos;
        }
        const float s = std::sin (juce::MathConstants<float>::pi * (float) G.phase / (float) G.len);
        int idx = G.start - G.phase;
        if (idx < 0)
            idx += bufSize;
        out += buf[(size_t) c][(size_t) idx] * s * s;
        ++G.phase;
    }
    return out;
}

void EchoRubanProcessor::stepGlitch (bool on, float chaos, float fsF)
{
    if (! on || chaos < 0.001f)
    {
        glitch.mult = 1.0f;
        glitch.freeze = false;
        glitch.fbBoost = 0.0f;
        glitch.remaining = 0;
        glitch.countdown = (int) (0.25f * fsF);
        return;
    }

    if (glitch.remaining > 0)
    {
        if (--glitch.remaining == 0)
        {
            glitch.mult = 1.0f;
            glitch.freeze = false;
            glitch.fbBoost = 0.0f;
            const float ms = (900.0f - 750.0f * chaos) * (0.5f + rng.nextFloat());
            glitch.countdown = juce::jmax (1, (int) (ms * 0.001f * fsF));
        }
    }
    else if (--glitch.countdown <= 0)
    {
        const int type = rng.nextInt (4);
        const float durMs = 80.0f + rng.nextFloat() * 320.0f;
        glitch.remaining = juce::jmax (1, (int) (durMs * 0.001f * fsF));

        switch (type)
        {
            case 0:
            {
                static const float picks[4] = { 0.5f, 0.75f, 1.5f, 2.0f };
                const float pick = picks[rng.nextInt (4)];
                glitch.mult = 1.0f + (pick - 1.0f) * (0.4f + 0.6f * chaos);
                break;
            }
            case 1:  glitch.mult = 2.5f + 2.0f * chaos; break;   // plongee type arret de bande
            case 2:  glitch.freeze = true; break;                 // micro-gel
            default: glitch.fbBoost = 0.25f + 0.25f * chaos; break; // rafale de feedback
        }
    }
}

void EchoRubanProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    if (bufSize == 0 || numCh == 0)
        return;

    const float timeMs = timeP->load();
    fbSm.setTargetValue (fbP->load());
    driveSm.setTargetValue (driveP->load());
    toneSm.setTargetValue (toneP->load());
    mixSm.setTargetValue (mixP->load());
    wowSm.setTargetValue (wowP->load());
    grainSm.setTargetValue (grainP->load());

    const bool pingOn = pingP->load() > 0.5f;
    const bool freezeOn = freezeP->load() > 0.5f;
    const bool revOn = revP->load() > 0.5f;
    const bool glitchOn = glitchP->load() > 0.5f;
    const float chaos = chaosP->load();

    const float fsF = (float) fs;
    const float twoPi = juce::MathConstants<float>::twoPi;
    const float halfPi = juce::MathConstants<float>::halfPi;

    float* l = buffer.getWritePointer (0);
    float* r = numCh > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float inL = l[i];
        const float inR = r != nullptr ? r[i] : inL;

        const float fbUser = fbSm.getNextValue();
        const float drive = driveSm.getNextValue();
        const float toneN = toneSm.getNextValue();
        const float mix = mixSm.getNextValue();
        const float wowD = wowSm.getNextValue();
        const float grainA = grainSm.getNextValue();

        stepGlitch (glitchOn, chaos, fsF);

        // Duree : le glissement du temps de delay cree le pitch typique d'une bande
        float target = timeMs * 0.001f * fsF * glitch.mult;
        target = juce::jlimit (32.0f, (float) (bufSize - 16), target);
        delaySm += (target - delaySm) * slewCoef;

        // Wow (lent) et flutter (rapide), phases decalees entre G et D
        wowPh1 += 0.7f / fsF;  if (wowPh1 >= 1.0f) wowPh1 -= 1.0f;
        wowPh2 += 6.3f / fsF;  if (wowPh2 >= 1.0f) wowPh2 -= 1.0f;
        float p1b = wowPh1 + 0.25f; if (p1b >= 1.0f) p1b -= 1.0f;
        float p2b = wowPh2 + 0.37f; if (p2b >= 1.0f) p2b -= 1.0f;
        const float mod[2] = {
            wowD * fsF * (0.0025f * std::sin (twoPi * wowPh1) + 0.0004f * std::sin (twoPi * wowPh2)),
            wowD * fsF * (0.0025f * std::sin (twoPi * p1b) + 0.0004f * std::sin (twoPi * p2b))
        };

        // Ton : filtre passe-bas a 2 poles dans la boucle (les repetitions s'assombrissent)
        const float fc = 600.0f * std::pow (2.0f, toneN * 4.5f);
        const float toneA = 1.0f - std::exp (-twoPi * fc / fsF);

        const bool freezeNow = freezeOn || glitch.freeze;
        freezeAmt += ((freezeNow ? 1.0f : 0.0f) - freezeAmt) * 0.002f;
        revAmt    += ((revOn ? 1.0f : 0.0f) - revAmt) * 0.002f;
        ppAmt     += ((pingOn ? 1.0f : 0.0f) - ppAmt) * 0.002f;

        float fbEff = juce::jmin (fbUser + glitch.fbBoost, 1.05f);
        fbEff += (1.0f - fbEff) * freezeAmt;
        const float inGain = 1.0f - freezeAmt;

        float loopOut[2];
        for (int c = 0; c < 2; ++c)
        {
            const float d = juce::jlimit (2.0f, (float) (bufSize - 4), delaySm + mod[c]);
            float rp = (float) writePos - d;
            if (rp < 0.0f)
                rp += (float) bufSize;
            const int i0 = (int) rp % bufSize;
            const float frac = rp - std::floor (rp);
            const auto& b = buf[(size_t) c];
            const int im1 = i0 > 0 ? i0 - 1 : bufSize - 1;
            const int i1 = (i0 + 1) % bufSize;
            const int i2 = (i0 + 2) % bufSize;
            const float fwd = hermite (b[(size_t) im1], b[(size_t) i0], b[(size_t) i1], b[(size_t) i2], frac);
            const float rev = reverseRead (c);
            const float raw = fwd + revAmt * (rev - fwd);

            lp1[(size_t) c] += toneA * (raw - lp1[(size_t) c]);
            lp2[(size_t) c] += toneA * (lp1[(size_t) c] - lp2[(size_t) c]);
            const float shaped = tube (lp2[(size_t) c], drive);

            // Bloqueur de DC (la saturation asymetrique en cree)
            const float hp = shaped - hpX[(size_t) c] + 0.995f * hpY[(size_t) c];
            hpX[(size_t) c] = shaped;
            hpY[(size_t) c] = hp;

            // En mode gel, la boucle est transparente pour que le son tienne sans s'eteindre
            loopOut[c] = hp + freezeAmt * (raw - hp);
        }

        // Ecriture dans la bande (normal ou ping-pong)
        const float mono = 0.5f * (inL + inR);
        const float n0 = inL * inGain + fbEff * loopOut[0];
        const float n1 = inR * inGain + fbEff * loopOut[1];
        const float p0 = mono * inGain + fbEff * loopOut[1];
        const float p1 = fbEff * loopOut[0];
        float w0 = n0 + ppAmt * (p0 - n0);
        float w1 = n1 + ppAmt * (p1 - n1);
        if (! std::isfinite (w0)) w0 = 0.0f;
        if (! std::isfinite (w1)) w1 = 0.0f;
        buf[0][(size_t) writePos] = w0;
        buf[1][(size_t) writePos] = w1;

        // Sortie : dry/wet a puissance constante + souffle de bande (grain)
        const float dryG = std::cos (mix * halfPi);
        const float wetG = std::sin (mix * halfPi);
        const float hissL = (rng.nextFloat() * 2.0f - 1.0f) * grainA * 0.012f;
        const float hissR = (rng.nextFloat() * 2.0f - 1.0f) * grainA * 0.012f;
        const float wetL = loopOut[0] + hissL;
        const float wetR = loopOut[1] + hissR;

        if (r != nullptr)
        {
            l[i] = inL * dryG + wetL * wetG;
            r[i] = inR * dryG + wetR * wetG;
        }
        else
        {
            l[i] = inL * dryG + 0.5f * (wetL + wetR) * wetG;
        }

        if (++writePos >= bufSize)
            writePos = 0;
    }
}

juce::AudioProcessorEditor* EchoRubanProcessor::createEditor()
{
    return new EchoRubanEditor (*this);
}

void EchoRubanProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void EchoRubanProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EchoRubanProcessor();
}
