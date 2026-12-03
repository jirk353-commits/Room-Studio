#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class RoomAudioProcessor : public juce::AudioProcessor
{
public:
    RoomAudioProcessor();
    ~RoomAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Rohit Ji Room Studio"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

private:
    using Coeffs = juce::dsp::IIR::Coefficients<float>;
    using Filter = juce::dsp::IIR::Filter<float>;

    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    double sr = 44100.0;
    int chs = 2;

    juce::AudioBuffer<float> dry, closeBuf, r1Buf, r2Buf, verbBuf, chamBuf;
    Filter hp[2], lp1[2], lp2[2], eqL[2], eqM[2], eqH[2];
    juce::dsp::DelayLine<float> delay1, delay2;
    juce::dsp::Reverb roomVerb, chamberVerb;
    juce::dsp::Compressor<float> comp;

    float d1cur = -1.0f, d2cur = -1.0f;
    float pClose = 1.0f, pR1 = 1.0f, pR2 = 1.0f, pDry = 0.0f, pWet = 1.0f;
    float lastHP = -1.0f, lastLP = -1.0f, lastLo = -99.0f, lastMid = -99.0f, lastHi = -99.0f;
    int lastRoom = -1;
    float lastDecay = -1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RoomAudioProcessor)
};
