#include "PluginEditor.h"

// ---------------- RoomView ----------------
void RoomView::setFromMouse (const juce::MouseEvent& e)
{
    const float d = juce::jlimit (0.0f, 1.0f, ((float) e.x - minX()) / (maxX() - minX()));
    if (auto* prm = apvts.getParameter ("distance"))
        prm->setValueNotifyingHost (prm->convertTo0to1 (d));
}

void RoomView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (juce::Colour (0xff17181c));
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (juce::Colour (0xff3a3d45));
    g.drawRoundedRectangle (r, 10.0f, 2.0f);

    const float dist = apvts.getRawParameterValue ("distance")->load();
    const int room = (int) apvts.getRawParameterValue ("room")->load();
    const char* names[4] = { "TIGHT STUDIO", "WOOD ROOM", "BIG HALL", "CHAMBER" };

    g.setColour (juce::Colour (0xff6c6f78));
    g.setFont (13.0f);
    g.drawText (names[juce::jlimit (0, 3, room)], getLocalBounds().reduced (14, 8),
                juce::Justification::topRight, false);
    g.drawText ("Room mic ko left/right drag karo", getLocalBounds().reduced (14, 8),
                juce::Justification::bottomRight, false);

    const float cy = r.getCentreY();
    const float sx = (float) getWidth() * 0.2f;

    // sound waves
    for (int i = 1; i <= 5; ++i)
    {
        g.setColour (juce::Colour (0xffff9b2f).withAlpha (0.35f / (float) i));
        const float rad = 22.0f + (float) i * 26.0f;
        g.drawEllipse (sx - rad, cy - rad, rad * 2.0f, rad * 2.0f, 1.5f);
    }

    // source
    g.setColour (juce::Colour (0xffff9b2f));
    g.fillEllipse (sx - 16.0f, cy - 16.0f, 32.0f, 32.0f);
    g.setColour (juce::Colours::black);
    g.setFont (11.0f);
    g.drawText ("SRC", (int) sx - 16, (int) cy - 8, 32, 16, juce::Justification::centred);

    // close mic
    g.setColour (juce::Colours::white);
    g.fillEllipse (sx + 36.0f, cy - 34.0f, 14.0f, 14.0f);
    g.setColour (juce::Colour (0xffd8d8d8));
    g.drawText ("CLOSE", (int) sx + 24, (int) cy - 54, 40, 14, juce::Justification::centred);

    // room mic
    const float rx = minX() + dist * (maxX() - minX());
    g.setColour (juce::Colour (0xff59c6ff));
    g.fillEllipse (rx - 9.0f, cy + 22.0f, 18.0f, 18.0f);
    g.setColour (juce::Colour (0xffd8d8d8));
    g.drawText ("ROOM", (int) rx - 25, (int) cy + 42, 50, 14, juce::Justification::centred);
}

// ---------------- Editor ----------------
RoomAudioProcessorEditor::RoomAudioProcessorEditor (RoomAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), roomView (p.apvts)
{
    setSize (800, 480);

    addAndMakeVisible (roomView);

    sourceBox.addItemList (juce::StringArray { "Drums", "Vocal", "Guitar", "Synth", "Piano" }, 1);
    roomBox.addItemList (juce::StringArray { "Tight Studio", "Wood Room", "Big Hall", "Chamber" }, 1);
    addAndMakeVisible (sourceBox);
    addAndMakeVisible (roomBox);
    addAndMakeVisible (bypassBtn);

    srcAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "source", sourceBox);
    roomAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "room", roomBox);
    bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "bypass", bypassBtn);

    const char* ids[14]   = { "close", "room1", "room2", "distance", "send", "decay", "mix",
                              "eqLow", "eqMid", "eqHigh", "thresh", "ratio", "makeup", "output" };
    const char* names[14] = { "Close", "Room 1", "Room 2", "Distance", "Chamber", "Decay", "Mix",
                              "Low", "Mid", "High", "Thresh", "Ratio", "Makeup", "Output" };
    for (int i = 0; i < 14; ++i)
        knobs[i].init (*this, p.apvts, ids[i], names[i]);
}

void RoomAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0e0f12));

    g.setColour (juce::Colour (0xffff9b2f));
    g.setFont (24.0f);
    g.drawText ("ROHIT JI  ROOM STUDIO", 20, 8, 400, 34, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff8a8d96));
    g.setFont (12.0f);
    g.drawText ("MICS  |  CHAMBER  |  MIX", 20, 222, 300, 14, juce::Justification::centredLeft);
    g.drawText ("CONSOLE  EQ  |  COMPRESSOR  |  OUTPUT", 20, 348, 400, 14, juce::Justification::centredLeft);
}

void RoomAudioProcessorEditor::resized()
{
    sourceBox.setBounds (440, 14, 130, 26);
    roomBox.setBounds (580, 14, 130, 26);
    bypassBtn.setBounds (720, 14, 70, 26);
    roomView.setBounds (15, 52, 770, 164);

    const int cellW = 770 / 7;
    for (int i = 0; i < 14; ++i)
    {
        const int row = i / 7;
        const int col = i % 7;
        const int x = 15 + col * cellW;
        const int y = 238 + row * 126;
        knobs[i].l.setBounds (x, y, cellW, 16);
        knobs[i].s.setBounds (x + 5, y + 16, cellW - 10, 100);
    }
}
