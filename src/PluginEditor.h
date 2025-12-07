#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ParticleOverlay.h"

class DripEditor : public juce::AudioProcessorEditor,
                   public juce::Timer
{
public:
    explicit DripEditor(DripProcessor&);
    ~DripEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    void timerCallback() override;

private:
    DripProcessor& processorRef;
    std::unique_ptr<ParticleOverlay> overlay;

    juce::Rectangle<int> lastScreenBounds;

    void updateOverlayBounds();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DripEditor)
};
