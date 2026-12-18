#include "PluginEditor.h"

namespace
{
    const juce::Colour bg     { 0xff1b1d22 };
    const juce::Colour accent { 0xff4fc3f7 };
    const juce::Colour text   { 0xffe6e6e6 };
}

SimplePitchEditor::SimplePitchEditor (SimplePitchProcessor& p)
    : AudioProcessorEditor (&p)
{
    setupKnob (pitchKnob, pitchLabel, "PITCH");
    setupKnob (fineKnob,  fineLabel,  "FINE");
    setupKnob (mixKnob,   mixLabel,   "MIX");

    pitchKnob.setTextValueSuffix (" st");
    fineKnob.setTextValueSuffix (" ct");
    mixKnob.setTextValueSuffix (" %");

    formantButton.setColour (juce::ToggleButton::textColourId, text);
    formantButton.setColour (juce::ToggleButton::tickColourId, accent);
    addAndMakeVisible (formantButton);

    pitchAtt   = std::make_unique<SliderAttachment> (p.apvts, "semitones", pitchKnob);
    fineAtt    = std::make_unique<SliderAttachment> (p.apvts, "cents",     fineKnob);
    mixAtt     = std::make_unique<SliderAttachment> (p.apvts, "mix",       mixKnob);
    formantAtt = std::make_unique<ButtonAttachment> (p.apvts, "formant",   formantButton);

    setSize (420, 230);
}

void SimplePitchEditor::setupKnob (juce::Slider& s, juce::Label& l, const juce::String& name)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    s.setColour (juce::Slider::rotarySliderFillColourId, accent);
    s.setColour (juce::Slider::thumbColourId, accent);
    s.setColour (juce::Slider::textBoxTextColourId, text);
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.setDoubleClickReturnValue (true, name == "MIX" ? 100.0 : 0.0);
    addAndMakeVisible (s);

    l.setText (name, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setColour (juce::Label::textColourId, text.withAlpha (0.7f));
    addAndMakeVisible (l);
}

void SimplePitchEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (text);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("SIMPLE PITCH", 16, 8, 200, 26, juce::Justification::centredLeft);
}

void SimplePitchEditor::resized()
{
    auto area = getLocalBounds().reduced (12);
    area.removeFromTop (30);

    formantButton.setBounds (area.removeFromBottom (28).withSizeKeepingCentre (170, 28));

    const int w = area.getWidth() / 3;
    juce::Slider* knobs[] = { &pitchKnob, &fineKnob, &mixKnob };
    juce::Label*  labels[] = { &pitchLabel, &fineLabel, &mixLabel };

    for (int i = 0; i < 3; ++i)
    {
        auto col = area.removeFromLeft (w);
        labels[i]->setBounds (col.removeFromTop (18));
        knobs[i]->setBounds (col.reduced (6));
    }
}
