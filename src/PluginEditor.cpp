#include "PluginEditor.h"

namespace
{
    // Vertex shader - just passes through position and UV
    const char* vertexShader = R"(
        #version 330 core
        layout(location = 0) in vec2 position;
        out vec2 uv;
        void main()
        {
            uv = position * 0.5 + 0.5;
            gl_Position = vec4(position, 0.0, 1.0);
        }
    )";

    // Fragment shader - 2D water tank effect
    const char* fragmentShader = R"(
        #version 330 core
        in vec2 uv;
        out vec4 fragColor;

        uniform float time;
        uniform float momentumX;
        uniform float momentumY;
        uniform vec2 resolution;

        void main()
        {
            vec2 p = uv;

            // Colors
            vec3 bgColor = vec3(0.02, 0.04, 0.08);        // Dark background above water
            vec3 deepColor = vec3(0.03, 0.06, 0.12);      // Deep water
            vec3 midColor = vec3(0.08, 0.15, 0.25);       // Mid water
            vec3 surfaceColor = vec3(0.15, 0.35, 0.55);   // Near surface
            vec3 highlightColor = vec3(0.4, 0.7, 1.0);    // Surface highlights
            vec3 foamColor = vec3(0.6, 0.8, 1.0);         // Foam/bright highlights

            // Base water level (0.0 = bottom, 1.0 = top) - around 55% full
            float baseWaterLevel = 0.45;

            // Water level affected by momentum (slosh!)
            float mx = momentumX;
            float my = momentumY;

            // Tilt based on horizontal momentum - water tilts opposite to movement
            float tilt = mx * 0.08 * (p.x - 0.5);

            // Vertical slosh from vertical momentum
            float verticalSlosh = my * 0.03;

            // Surface wave calculation
            float wave = 0.0;

            // Large waves from momentum
            wave += sin(p.x * 3.0 + time * 2.0 + mx * 3.0) * 0.02 * (1.0 + abs(mx) * 0.5);
            wave += sin(p.x * 5.0 - time * 2.5 + mx * 2.0) * 0.015;

            // Medium ripples
            wave += sin(p.x * 8.0 + time * 3.0) * 0.008;
            wave += sin(p.x * 12.0 - time * 3.5 + mx * 4.0) * 0.005;

            // Small high-frequency waves
            wave += sin(p.x * 20.0 + time * 4.0) * 0.003;
            wave += sin(p.x * 30.0 - time * 5.0) * 0.002;

            // Extra turbulence when moving
            float turbulence = (abs(mx) + abs(my)) * 0.02;
            wave += sin(p.x * 15.0 + time * 6.0) * turbulence;
            wave += sin(p.x * 25.0 - time * 4.5) * turbulence * 0.5;

            // Final water level at this x position
            float waterLevel = baseWaterLevel + tilt + verticalSlosh + wave;

            // Distance from surface (positive = in water, negative = above)
            float surfaceDist = waterLevel - (1.0 - p.y);  // Flip because y=0 is bottom in UV but we want 0 at top

            // Determine if we're in water or air
            if (surfaceDist < 0.0)
            {
                // Above water - dark background with subtle gradient
                float aboveDist = -surfaceDist;
                vec3 color = bgColor;

                // Subtle caustic reflections on the "ceiling" near the surface
                if (aboveDist < 0.1)
                {
                    float caustic = sin(p.x * 20.0 + time * 2.0) * sin(p.x * 15.0 - time * 1.5);
                    caustic = max(0.0, caustic) * (1.0 - aboveDist * 10.0);
                    color += vec3(0.02, 0.04, 0.08) * caustic;
                }

                fragColor = vec4(color, 1.0);
            }
            else
            {
                // In water
                float depth = surfaceDist;

                // Color based on depth
                vec3 color = mix(surfaceColor, midColor, smoothstep(0.0, 0.15, depth));
                color = mix(color, deepColor, smoothstep(0.15, 0.4, depth));

                // Caustics in the water
                float causticScale = 1.0 - smoothstep(0.0, 0.3, depth);
                float caustic1 = sin(p.x * 25.0 + p.y * 10.0 + time * 1.5);
                float caustic2 = sin(p.x * 18.0 - p.y * 12.0 + time * 1.8);
                float caustics = caustic1 * caustic2;
                caustics = max(0.0, caustics) * causticScale * 0.15;
                color += highlightColor * caustics;

                // Subtle wave pattern in the water
                float innerWave = sin(p.x * 10.0 + p.y * 5.0 + time) * 0.02;
                innerWave += sin(p.x * 7.0 - p.y * 8.0 + time * 1.3) * 0.015;
                color += vec3(0.02, 0.04, 0.06) * innerWave;

                // Surface highlight/foam (very close to surface)
                if (depth < 0.02)
                {
                    float surfaceHighlight = 1.0 - depth / 0.02;
                    surfaceHighlight = pow(surfaceHighlight, 2.0);

                    // Foam/sparkle
                    float foam = sin(p.x * 50.0 + time * 3.0) * sin(p.x * 35.0 - time * 4.0);
                    foam = max(0.0, foam);

                    color = mix(color, foamColor, surfaceHighlight * 0.4);
                    color += foamColor * foam * surfaceHighlight * 0.3;
                }

                // Slight vignette
                float vignette = 1.0 - length(p - vec2(0.5, 0.6)) * 0.3;
                color *= vignette;

                fragColor = vec4(color, 1.0);
            }
        }
    )";
}

DripEditor::DripEditor(DripProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    setSize(400, 300);
    setOpaque(true);

    // Setup OpenGL
    openGLContext.setRenderer(this);
    openGLContext.setContinuousRepainting(false);
    openGLContext.attachTo(*this);

    // Create the particle overlay
    overlay = std::make_unique<ParticleOverlay>();

    // Start timer (60 FPS)
    startTimerHz(60);
    lastFrameTime = juce::Time::getMillisecondCounterHiRes() / 1000.0;

    updateOverlayBounds();
}

DripEditor::~DripEditor()
{
    stopTimer();
    openGLContext.detach();
    overlay.reset();
}

void DripEditor::paint(juce::Graphics& g)
{
    // OpenGL handles the water, but we draw text on top
    juce::ignoreUnused(g);
}

void DripEditor::resized()
{
    updateOverlayBounds();
}

void DripEditor::timerCallback()
{
    double currentTime = juce::Time::getMillisecondCounterHiRes() / 1000.0;
    float deltaTime = (float)(currentTime - lastFrameTime);
    lastFrameTime = currentTime;

    deltaTime = juce::jmin(deltaTime, 0.1f);

    time += deltaTime;
    updateWaterPhysics(deltaTime);
    updateOverlayBounds();

    openGLContext.triggerRepaint();
}

void DripEditor::updateWaterPhysics(float deltaTime)
{
    auto bounds = getScreenBounds();
    float currentX = (float)bounds.getX();
    float currentY = (float)bounds.getY();

    if (!posInitialized)
    {
        lastPosX = currentX;
        lastPosY = currentY;
        posInitialized = true;
        return;
    }

    // Calculate velocity
    float velX = (currentX - lastPosX) / deltaTime;
    float velY = (currentY - lastPosY) / deltaTime;

    // Add velocity to momentum (inverted - water sloshes opposite to movement)
    waterMomentumX -= velX * 0.002f;
    waterMomentumY -= velY * 0.002f;

    // Damping
    waterMomentumX *= 0.95f;
    waterMomentumY *= 0.95f;

    // Clamp momentum
    waterMomentumX = juce::jlimit(-5.0f, 5.0f, waterMomentumX);
    waterMomentumY = juce::jlimit(-5.0f, 5.0f, waterMomentumY);

    lastPosX = currentX;
    lastPosY = currentY;
}

void DripEditor::updateOverlayBounds()
{
    auto screenBounds = getScreenBounds();

    if (screenBounds != lastScreenBounds)
    {
        lastScreenBounds = screenBounds;

        if (overlay)
        {
            overlay->setPluginBounds(screenBounds);
        }
    }
}

bool DripEditor::createShaders()
{
    waterShader = std::make_unique<juce::OpenGLShaderProgram>(openGLContext);

    if (!waterShader->addVertexShader(vertexShader))
    {
        DBG("Vertex shader error: " << waterShader->getLastError());
        return false;
    }

    if (!waterShader->addFragmentShader(fragmentShader))
    {
        DBG("Fragment shader error: " << waterShader->getLastError());
        return false;
    }

    if (!waterShader->link())
    {
        DBG("Shader link error: " << waterShader->getLastError());
        return false;
    }

    return true;
}

void DripEditor::newOpenGLContextCreated()
{
    using namespace juce::gl;

    // Create shaders
    if (!createShaders())
    {
        DBG("Failed to create water shader!");
    }

    // Create fullscreen quad
    float vertices[] = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
        -1.0f,  1.0f,
         1.0f,  1.0f
    };

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
}

void DripEditor::renderOpenGL()
{
    using namespace juce::gl;

    const float scale = (float)openGLContext.getRenderingScale();
    const int width = juce::roundToInt(getWidth() * scale);
    const int height = juce::roundToInt(getHeight() * scale);

    glViewport(0, 0, width, height);
    glClearColor(0.05f, 0.1f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (waterShader && waterShader->getLastError().isEmpty())
    {
        waterShader->use();

        // Set uniforms
        if (auto loc = glGetUniformLocation(waterShader->getProgramID(), "time"))
            glUniform1f(loc, time);
        if (auto loc = glGetUniformLocation(waterShader->getProgramID(), "momentumX"))
            glUniform1f(loc, waterMomentumX);
        if (auto loc = glGetUniformLocation(waterShader->getProgramID(), "momentumY"))
            glUniform1f(loc, waterMomentumY);
        if (auto loc = glGetUniformLocation(waterShader->getProgramID(), "resolution"))
            glUniform2f(loc, (float)width, (float)height);

        // Draw fullscreen quad
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindVertexArray(0);
    }

    // Draw text overlay using JUCE's MessageManager thread
    juce::MessageManager::callAsync([this]()
    {
        repaint();
    });
}

void DripEditor::openGLContextClosing()
{
    using namespace juce::gl;

    waterShader.reset();

    if (vao) glDeleteVertexArrays(1, &vao);
    if (vbo) glDeleteBuffers(1, &vbo);
    vao = vbo = 0;
}
