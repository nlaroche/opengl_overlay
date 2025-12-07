#include "PluginEditor.h"

DripEditor::DripEditor(DripProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    // Set plugin window size
    setSize(400, 300);

    // Create the overlay
    overlay = std::make_unique<ParticleOverlay>();

    // Start timer to track position (30 Hz is enough for position updates)
    startTimerHz(30);

    // Initial bounds update
    updateOverlayBounds();
}

DripEditor::~DripEditor()
{
    stopTimer();
    overlay.reset();
}

void DripEditor::paint(juce::Graphics& g)
{
    // Dark background for plugin
    g.fillAll(juce::Colour(30, 30, 40));

    // Title
    g.setColour(juce::Colours::white);
    g.setFont(24.0f);
    g.drawText("Drip Plugin", getLocalBounds().removeFromTop(50),
               juce::Justification::centred, true);

    // Instructions
    g.setFont(14.0f);
    g.setColour(juce::Colours::lightgrey);
    g.drawMultiLineText(
        "Particles should drip from the bottom edge\n"
        "of this window and fall below it.\n\n"
        "Try moving/resizing this window!",
        20, 100, getWidth() - 40);

    // Show current position for debugging
    g.setColour(juce::Colours::grey);
    g.setFont(12.0f);
    auto bounds = getScreenBounds();
    g.drawText("Screen pos: " + juce::String(bounds.getX()) + ", " + juce::String(bounds.getY()),
               getLocalBounds().removeFromBottom(30),
               juce::Justification::centred, true);
}

void DripEditor::resized()
{
    updateOverlayBounds();
}

void DripEditor::timerCallback()
{
    updateOverlayBounds();
}

void DripEditor::updateOverlayBounds()
{
    auto screenBounds = getScreenBounds();

    // Only update if bounds changed
    if (screenBounds != lastScreenBounds)
    {
        lastScreenBounds = screenBounds;

        if (overlay)
        {
            overlay->setPluginBounds(screenBounds);
        }
    }
}
