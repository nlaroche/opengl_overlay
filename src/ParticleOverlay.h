#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_opengl/juce_opengl.h>
#include "ParticleSystem.h"

class ParticleOverlay : public juce::Component,
                        public juce::OpenGLRenderer,
                        public juce::Timer
{
public:
    ParticleOverlay();
    ~ParticleOverlay() override;

    void setPluginBounds(juce::Rectangle<int> screenBounds);

    // Component overrides
    void paint(juce::Graphics& g) override;

    // OpenGLRenderer overrides
    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;

    // Timer callback
    void timerCallback() override;

private:
    juce::OpenGLContext openGLContext;
    ParticleSystem particleSystem;

    juce::Rectangle<int> pluginScreenBounds;
    juce::Rectangle<int> monitorBounds;

    double lastFrameTime = 0.0;

    void updateOverlayPosition();
    void setupTransparentWindow();
    void renderDripPoints();
    void renderParticles();
    juce::Rectangle<int> getMonitorBounds();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParticleOverlay)
};
