#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class SimplePitchEditor : public juce::AudioProcessorEditor
{
public:
    explicit SimplePitchEditor (SimplePitchProcessor&);
    ~SimplePitchEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void setupKnob (juce::Slider&, juce::Label&, const juce::String& name);

    juce::Slider pitchKnob, fineKnob, mixKnob;
    juce::Label  pitchLabel, fineLabel, mixLabel;
    juce::ToggleButton formantButton { "Preserve Formants" };

    std::unique_ptr<SliderAttachment> pitchAtt, fineAtt, mixAtt;
    std::unique_ptr<ButtonAttachment> formantAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimplePitchEditor)
};
