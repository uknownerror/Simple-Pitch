#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <signalsmith-stretch/signalsmith-stretch.h>

class SimplePitchProcessor : public juce::AudioProcessor
{
public:
    SimplePitchProcessor();
    ~SimplePitchProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Simple Pitch"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override    { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void processChunk (juce::AudioBuffer<float>& buffer, int start, int numSamples);

    signalsmith::stretch::SignalsmithStretch<float> stretch;

    juce::AudioBuffer<float> inputCopy;   // stretch needs separate in/out buffers
    juce::AudioBuffer<float> dryDelay;    // latency-aligned dry signal for the mix knob
    int dryDelayLength = 0;
    int dryWritePos = 0;
    int maxChunk = 512;

    juce::SmoothedValue<float> mixSmoothed;

    std::atomic<float>* semitonesParam = nullptr;
    std::atomic<float>* centsParam     = nullptr;
    std::atomic<float>* formantParam   = nullptr;
    std::atomic<float>* mixParam       = nullptr;

    float lastTranspose = -1000.0f;
    bool  lastFormant   = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimplePitchProcessor)
};
