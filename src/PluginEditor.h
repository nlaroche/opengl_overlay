#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_opengl/juce_opengl.h>
#include "PluginProcessor.h"
#include "ParticleOverlay.h"

class DripEditor : public juce::AudioProcessorEditor,
                   public juce::OpenGLRenderer,
                   public juce::Timer
{
public:
    explicit DripEditor(DripProcessor&);
    ~DripEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    // OpenGLRenderer
    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;

    void timerCallback() override;

private:
    DripProcessor& processorRef;
    std::unique_ptr<ParticleOverlay> overlay;
    juce::OpenGLContext openGLContext;

    juce::Rectangle<int> lastScreenBounds;

    // Water simulation state
    float time = 0.0f;
    float waterMomentumX = 0.0f;  // Horizontal slosh momentum
    float waterMomentumY = 0.0f;  // Vertical slosh momentum
    float lastPosX = 0.0f;
    float lastPosY = 0.0f;
    bool posInitialized = false;

    // Shader
    std::unique_ptr<juce::OpenGLShaderProgram> waterShader;
    GLuint vao = 0, vbo = 0;

    void updateOverlayBounds();
    void updateWaterPhysics(float deltaTime);
    bool createShaders();

    double lastFrameTime = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DripEditor)
};
