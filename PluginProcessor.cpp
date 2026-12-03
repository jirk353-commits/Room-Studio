#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // Source ke hisaab se halka sa tone shaping (Drums, Vocal, Guitar, Synth, Piano)
    const float srcHP[5]  = { 40.0f, 90.0f, 80.0f, 30.0f, 40.0f };
    const float srcLo[5]  = { 2.0f, -2.0f, 0.0f, 0.0f, 1.0f };
    const float srcMid[5] = { 0.0f, 1.5f, 1.0f, 0.0f, 0.0f };
    const float srcHi[5]  = { 2.0f, 2.0f, 1.0f, 1.0f, 1.5f };

    struct RoomPreset { float size, damp, ms1, ms2, lp; };
    // Tight Studio, Wood Room, Big Hall, Chamber
    const RoomPreset rooms[4] = {
        { 0.25f, 0.60f,  6.0f, 14.0f, 9000.0f },
        { 0.45f, 0.45f, 11.0f, 24.0f, 7500.0f },
        { 0.80f, 0.30f, 22.0f, 48.0f, 6500.0f },
        { 0.90f, 0.20f, 30.0f, 62.0f, 6000.0f }
    };

    float dbToGain (float db) { return db <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain (db); }
}

juce::AudioProcessorValueTreeState::ParameterLayout RoomAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;

    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "source", 1 }, "Source",
            juce::StringArray { "Drums", "Vocal", "Guitar", "Synth", "Piano" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "room", 1 }, "Room",
            juce::StringArray { "Tight Studio", "Wood Room", "Big Hall", "Chamber" }, 1));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));

    auto f = [&l] (const char* id, const char* name, float lo, float hi, float def)
    {
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
                juce::NormalisableRange<float> (lo, hi, 0.01f), def));
    };

    f ("close",    "Close Mic",  -60.0f, 6.0f,  0.0f);
    f ("room1",    "Room 1",     -60.0f, 6.0f, -9.0f);
    f ("room2",    "Room 2",     -60.0f, 6.0f, -12.0f);
    f ("distance", "Distance",     0.0f, 1.0f,  0.5f);
    f ("send",     "Chamber",      0.0f, 1.0f,  0.2f);
    f ("decay",    "Decay",        0.0f, 1.0f,  0.6f);
    f ("mix",      "Mix",          0.0f, 1.0f,  1.0f);
    f ("eqLow",    "Low",        -12.0f, 12.0f, 0.0f);
    f ("eqMid",    "Mid",        -12.0f, 12.0f, 0.0f);
    f ("eqHigh",   "High",       -12.0f, 12.0f, 0.0f);
    f ("thresh",   "Threshold",  -40.0f, 0.0f, -12.0f);
    f ("ratio",    "Ratio",        1.0f, 10.0f,  3.0f);
    f ("makeup",   "Makeup",       0.0f, 12.0f,  0.0f);
    f ("output",   "Output",     -24.0f, 12.0f,  0.0f);
    return l;
}

RoomAudioProcessor::RoomAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool RoomAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto in  = layouts.getMainInputChannelSet();
    auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return in == out;
}

void RoomAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    chs = juce::jlimit (1, 2, getTotalNumOutputChannels());

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, (juce::uint32) chs };

    for (int c = 0; c < 2; ++c)
    {
        hp[c].reset(); lp1[c].reset(); lp2[c].reset();
        eqL[c].reset(); eqM[c].reset(); eqH[c].reset();
    }

    const int maxDelay = (int) (sampleRate * 0.2) + 4;
    delay1.setMaximumDelayInSamples (maxDelay);
    delay2.setMaximumDelayInSamples (maxDelay);
    delay1.prepare (spec);
    delay2.prepare (spec);
    delay1.reset();
    delay2.reset();

    roomVerb.prepare (spec);
    chamberVerb.prepare (spec);
    roomVerb.reset();
    chamberVerb.reset();
    comp.prepare (spec);
    comp.reset();
    comp.setAttack (15.0f);
    comp.setRelease (150.0f);

    d1cur = d2cur = -1.0f;
    lastHP = lastLP = -1.0f;
    lastLo = lastMid = lastHi = -99.0f;
    lastRoom = -1;
    lastDecay = -1.0f;
    pClose = pR1 = pR2 = -1.0f; // pehle block mein seedha set hoga
    pDry = pWet = -1.0f;
}

void RoomAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    const int nch = juce::jmin (buffer.getNumChannels(), chs);

    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, n);

    if (nch < 1 || n < 1 || p ("bypass") > 0.5f)
        return;

    const int src  = juce::jlimit (0, 4, (int) p ("source"));
    const int rm   = juce::jlimit (0, 3, (int) p ("room"));
    const float dist = p ("distance");

    dry.setSize (nch, n, false, false, true);
    closeBuf.setSize (nch, n, false, false, true);
    r1Buf.setSize (nch, n, false, false, true);
    r2Buf.setSize (nch, n, false, false, true);
    verbBuf.setSize (nch, n, false, false, true);
    chamBuf.setSize (nch, n, false, false, true);

    for (int c = 0; c < nch; ++c)
        dry.copyFrom (c, 0, buffer, c, 0, n);

    // ---------- filters update ----------
    const float hpHz = srcHP[src];
    const float lpHz = juce::jmin ((float) (sr * 0.45), rooms[rm].lp * (1.3f - 0.6f * dist));
    if (hpHz != lastHP)
    {
        for (int c = 0; c < 2; ++c) hp[c].coefficients = Coeffs::makeHighPass (sr, hpHz);
        lastHP = hpHz;
    }
    if (lpHz != lastLP)
    {
        for (int c = 0; c < 2; ++c)
        {
            lp1[c].coefficients = Coeffs::makeLowPass (sr, lpHz);
            lp2[c].coefficients = Coeffs::makeLowPass (sr, lpHz * 0.8f);
        }
        lastLP = lpHz;
    }

    const float lo  = p ("eqLow")  + srcLo[src];
    const float mid = p ("eqMid")  + srcMid[src];
    const float hi  = p ("eqHigh") + srcHi[src];
    if (lo != lastLo || mid != lastMid || hi != lastHi)
    {
        for (int c = 0; c < 2; ++c)
        {
            eqL[c].coefficients = Coeffs::makeLowShelf  (sr, 120.0f, 0.7f, juce::Decibels::decibelsToGain (lo));
            eqM[c].coefficients = Coeffs::makePeakFilter (sr, 1500.0f, 0.8f, juce::Decibels::decibelsToGain (mid));
            eqH[c].coefficients = Coeffs::makeHighShelf (sr, 8000.0f, 0.7f, juce::Decibels::decibelsToGain (hi));
        }
        lastLo = lo; lastMid = mid; lastHi = hi;
    }

    const float decay = p ("decay");
    if (rm != lastRoom || decay != lastDecay)
    {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = rooms[rm].size;
        rp.damping = rooms[rm].damp;
        rp.wetLevel = 0.45f;
        rp.dryLevel = 0.0f;
        rp.width = 1.0f;
        rp.freezeMode = 0.0f;
        roomVerb.setParameters (rp);

        juce::dsp::Reverb::Parameters cp;
        cp.roomSize = 0.5f + 0.49f * decay;
        cp.damping = 0.35f;
        cp.wetLevel = 0.5f;
        cp.dryLevel = 0.0f;
        cp.width = 1.0f;
        cp.freezeMode = 0.0f;
        chamberVerb.setParameters (cp);

        lastRoom = rm;
        lastDecay = decay;
    }

    // ---------- source HP (in place) ----------
    for (int c = 0; c < nch; ++c)
    {
        float* d = buffer.getWritePointer (c);
        for (int i = 0; i < n; ++i)
            d[i] = hp[c].processSample (d[i]);
    }

    // ---------- close mic ----------
    const float gClose = dbToGain (p ("close"));
    for (int c = 0; c < nch; ++c)
        closeBuf.copyFrom (c, 0, buffer, c, 0, n);
    if (pClose < 0.0f) pClose = gClose;
    for (int c = 0; c < nch; ++c)
        closeBuf.applyGainRamp (c, 0, n, pClose, gClose);
    pClose = gClose;

    // ---------- room mics (delay + lowpass) ----------
    const float factor = 0.5f + dist;
    const float d1t = juce::jmin ((float) (sr * 0.19), (float) (rooms[rm].ms1 * factor * 0.001 * sr));
    const float d2t = juce::jmin ((float) (sr * 0.19), (float) (rooms[rm].ms2 * factor * 0.001 * sr));
    if (d1cur < 0.0f) { d1cur = d1t; d2cur = d2t; }
    const float d1s = d1cur, d2s = d2cur;
    d1cur += (d1t - d1cur) * 0.2f;
    d2cur += (d2t - d2cur) * 0.2f;

    for (int c = 0; c < nch; ++c)
    {
        const float* in = buffer.getReadPointer (c);
        float* o1 = r1Buf.getWritePointer (c);
        float* o2 = r2Buf.getWritePointer (c);
        for (int i = 0; i < n; ++i)
        {
            const float t = (float) i / (float) n;
            const float dl1 = d1s + (d1cur - d1s) * t;
            const float dl2 = d2s + (d2cur - d2s) * t;
            delay1.pushSample (c, in[i]);
            delay2.pushSample (c, in[i]);
            o1[i] = lp1[c].processSample (delay1.popSample (c, dl1, true));
            o2[i] = lp2[c].processSample (delay2.popSample (c, dl2, true));
        }
    }

    const float g1 = dbToGain (p ("room1"));
    const float g2 = dbToGain (p ("room2"));
    if (pR1 < 0.0f) { pR1 = g1; pR2 = g2; }
    for (int c = 0; c < nch; ++c)
    {
        r1Buf.applyGainRamp (c, 0, n, pR1, g1);
        r2Buf.applyGainRamp (c, 0, n, pR2, g2);
    }
    pR1 = g1; pR2 = g2;

    // ---------- room reverb tail ----------
    for (int c = 0; c < nch; ++c)
    {
        verbBuf.copyFrom (c, 0, r1Buf, c, 0, n);
        verbBuf.addFrom (c, 0, r2Buf, c, 0, n);
    }
    {
        juce::dsp::AudioBlock<float> blk (verbBuf.getArrayOfWritePointers(), (size_t) nch, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> ctx (blk);
        roomVerb.process (ctx);
    }

    // ---------- chamber ----------
    const float send = p ("send");
    for (int c = 0; c < nch; ++c)
    {
        chamBuf.copyFrom (c, 0, buffer, c, 0, n);
        chamBuf.applyGain (c, 0, n, send);
    }
    {
        juce::dsp::AudioBlock<float> blk (chamBuf.getArrayOfWritePointers(), (size_t) nch, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> ctx (blk);
        chamberVerb.process (ctx);
    }

    // ---------- sab jodo (wet bus = closeBuf) ----------
    for (int c = 0; c < nch; ++c)
    {
        closeBuf.addFrom (c, 0, r1Buf, c, 0, n);
        closeBuf.addFrom (c, 0, r2Buf, c, 0, n);
        closeBuf.addFrom (c, 0, verbBuf, c, 0, n);
        closeBuf.addFrom (c, 0, chamBuf, c, 0, n);
    }

    // ---------- console: EQ ----------
    for (int c = 0; c < nch; ++c)
    {
        float* d = closeBuf.getWritePointer (c);
        for (int i = 0; i < n; ++i)
        {
            float x = d[i];
            x = eqL[c].processSample (x);
            x = eqM[c].processSample (x);
            x = eqH[c].processSample (x);
            d[i] = x;
        }
    }

    // ---------- console: compressor ----------
    comp.setThreshold (p ("thresh"));
    comp.setRatio (p ("ratio"));
    {
        juce::dsp::AudioBlock<float> blk (closeBuf.getArrayOfWritePointers(), (size_t) nch, (size_t) n);
        juce::dsp::ProcessContextReplacing<float> ctx (blk);
        comp.process (ctx);
    }
    const float makeup = juce::Decibels::decibelsToGain (p ("makeup"));

    // ---------- mix + output ----------
    const float mix = p ("mix");
    const float outG = juce::Decibels::decibelsToGain (p ("output"));
    const float gDry = (1.0f - mix) * outG;
    const float gWet = mix * outG * makeup;
    if (pDry < 0.0f) { pDry = gDry; pWet = gWet; }

    for (int c = 0; c < nch; ++c)
    {
        buffer.clear (c, 0, n);
        buffer.addFromWithRamp (c, 0, dry.getReadPointer (c), n, pDry, gDry);
        buffer.addFromWithRamp (c, 0, closeBuf.getReadPointer (c), n, pWet, gWet);
    }
    pDry = gDry; pWet = gWet;
}

juce::AudioProcessorEditor* RoomAudioProcessor::createEditor()
{
    return new RoomAudioProcessorEditor (*this);
}

void RoomAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void RoomAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RoomAudioProcessor();
}
