#include "PluginProcessor.h"
#include "PluginEditor.h"

SimplePitchProcessor::SimplePitchProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    semitonesParam = apvts.getRawParameterValue ("semitones");
    centsParam     = apvts.getRawParameterValue ("cents");
    formantParam   = apvts.getRawParameterValue ("formant");
    mixParam       = apvts.getRawParameterValue ("mix");
}

juce::AudioProcessorValueTreeState::ParameterLayout SimplePitchProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "semitones", 1 }, "Pitch",
        NormalisableRange<float> (-24.0f, 24.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("st")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "cents", 1 }, "Fine",
        NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("ct")));

    layout.add (std::make_unique<AudioParameterBool> (
        ParameterID { "formant", 1 }, "Preserve Formants", false));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "mix", 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    return layout;
}

bool SimplePitchProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void SimplePitchProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int channels = juce::jmax (1, getTotalNumOutputChannels());
    maxChunk = juce::jmax (32, samplesPerBlock);

    // Default preset = best quality (~120 ms block at any sample rate)
    stretch.presetDefault (channels, (float) sampleRate);
    stretch.reset();
    lastTranspose = -1000.0f; // force parameter refresh

    // Report latency so FL Studio's plugin delay compensation keeps us in time
    const int latency = stretch.inputLatency() + stretch.outputLatency();
    setLatencySamples (latency);

    inputCopy.setSize (channels, maxChunk, false, true, false);

    dryDelayLength = latency + 1;
    dryDelay.setSize (channels, dryDelayLength, false, true, false);
    dryDelay.clear();
    dryWritePos = 0;

    mixSmoothed.reset (sampleRate, 0.05);
    mixSmoothed.setCurrentAndTargetValue (mixParam->load() * 0.01f);
}

void SimplePitchProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    // Update pitch settings (only when something changed)
    const float transpose = semitonesParam->load() + centsParam->load() * 0.01f;
    const bool  formant   = formantParam->load() > 0.5f;

    if (transpose != lastTranspose || formant != lastFormant)
    {
        // A tonality limit around 8 kHz keeps high-frequency timbre more natural
        stretch.setTransposeSemitones (transpose, 8000.0f / (float) getSampleRate());
        stretch.setFormantFactor (1.0f, formant); // compensatePitch = keep original formants
        stretch.setFormantBase (0.0f);            // auto-detect fundamental
        lastTranspose = transpose;
        lastFormant   = formant;
    }

    mixSmoothed.setTargetValue (mixParam->load() * 0.01f);

    // Hosts (FL Studio included) can send blocks larger than announced, so chunk it
    const int total = buffer.getNumSamples();
    for (int pos = 0; pos < total; pos += maxChunk)
        processChunk (buffer, pos, juce::jmin (maxChunk, total - pos));
}

void SimplePitchProcessor::processChunk (juce::AudioBuffer<float>& buffer, int start, int n)
{
    const int channels = juce::jmin (buffer.getNumChannels(), inputCopy.getNumChannels());

    for (int ch = 0; ch < channels; ++ch)
        inputCopy.copyFrom (ch, 0, buffer, ch, start, n);

    float* inPtrs[2]  = { inputCopy.getWritePointer (0),
                          inputCopy.getWritePointer (juce::jmin (1, channels - 1)) };
    float* outPtrs[2] = { buffer.getWritePointer (0, start),
                          buffer.getWritePointer (juce::jmin (1, channels - 1), start) };

    stretch.process (inPtrs, n, outPtrs, n);

    // Dry/wet mix with the dry path delayed to match the pitch shifter's latency
    for (int i = 0; i < n; ++i)
    {
        const float wet = mixSmoothed.getNextValue();
        const int readPos = (dryWritePos + 1) % dryDelayLength; // oldest sample

        for (int ch = 0; ch < channels; ++ch)
        {
            float* d = dryDelay.getWritePointer (ch);
            const float dry = d[readPos];
            d[dryWritePos] = inputCopy.getSample (ch, i);

            float* o = buffer.getWritePointer (ch, start);
            o[i] = o[i] * wet + dry * (1.0f - wet);
        }

        dryWritePos = readPos;
    }
}

juce::AudioProcessorEditor* SimplePitchProcessor::createEditor()
{
    return new SimplePitchEditor (*this);
}

void SimplePitchProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SimplePitchProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimplePitchProcessor();
}
