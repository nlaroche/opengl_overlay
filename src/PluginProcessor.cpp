#include "PluginProcessor.h"
#include "PluginEditor.h"

DripProcessor::DripProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

DripProcessor::~DripProcessor()
{
}

const juce::String DripProcessor::getName() const
{
    return JucePlugin_Name;
}

bool DripProcessor::acceptsMidi() const
{
    return false;
}

bool DripProcessor::producesMidi() const
{
    return false;
}

bool DripProcessor::isMidiEffect() const
{
    return false;
}

double DripProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int DripProcessor::getNumPrograms()
{
    return 1;
}

int DripProcessor::getCurrentProgram()
{
    return 0;
}

void DripProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String DripProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void DripProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void DripProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(sampleRate, samplesPerBlock);
}

void DripProcessor::releaseResources()
{
}

bool DripProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void DripProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    // Pass-through audio (no processing for prototype)
    // Input is already in buffer, just leave it as-is
}

bool DripProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* DripProcessor::createEditor()
{
    return new DripEditor(*this);
}

void DripProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::ignoreUnused(destData);
}

void DripProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    juce::ignoreUnused(data, sizeInBytes);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginInstance()
{
    return new DripProcessor();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DripProcessor();
}
