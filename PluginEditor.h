#pragma once
#include "PluginProcessor.h"

// Room ka top-view: Source, Close mic aur Room mic (Room mic ko drag karke Distance badlo)
class RoomView : public juce::Component, private juce::Timer
{
public:
    explicit RoomView (juce::AudioProcessorValueTreeState& a) : apvts (a) { startTimerHz (30); }
    ~RoomView() override { stopTimer(); }

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override { setFromMouse (e); }
    void mouseDrag (const juce::MouseEvent& e) override { setFromMouse (e); }

private:
    void timerCallback() override { repaint(); }
    void setFromMouse (const juce::MouseEvent& e);
    float minX() const { return (float) getWidth() * 0.2f + 90.0f; }
    float maxX() const { return (float) getWidth() - 50.0f; }

    juce::AudioProcessorValueTreeState& apvts;
};

class RoomAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit RoomAudioProcessorEditor (RoomAudioProcessor&);
    ~RoomAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider s;
        juce::Label l;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;

        void init (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts,
                   const juce::String& id, const juce::String& name)
        {
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
            s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffff9b2f));
            s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3d45));
            s.setColour (juce::Slider::thumbColourId, juce::Colours::white);
            s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
            s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            parent.addAndMakeVisible (s);
            l.setText (name, juce::dontSendNotification);
            l.setJustificationType (juce::Justification::centred);
            l.setColour (juce::Label::textColourId, juce::Colour (0xffd8d8d8));
            parent.addAndMakeVisible (l);
            att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, id, s);
        }
    };

    RoomAudioProcessor& proc;
    RoomView roomView;
    juce::ComboBox sourceBox, roomBox;
    juce::ToggleButton bypassBtn { "Bypass" };
    Knob knobs[14];

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> srcAtt, roomAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RoomAudioProcessorEditor)
};
