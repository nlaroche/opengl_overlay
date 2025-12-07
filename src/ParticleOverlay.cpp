#include "ParticleOverlay.h"

#if JUCE_WINDOWS
#include <Windows.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#endif

ParticleOverlay::ParticleOverlay()
{
    setOpaque(true);  // We handle all drawing
    setVisible(true);

    // Add to desktop as a popup window
    addToDesktop(juce::ComponentPeer::windowIsTemporary);

    // Attach OpenGL
    openGLContext.setRenderer(this);
    openGLContext.setContinuousRepainting(false);
    openGLContext.attachTo(*this);

    // Start animation
    startTimerHz(60);
    lastFrameTime = juce::Time::getMillisecondCounterHiRes() / 1000.0;

    // Setup Windows transparency after window is created
    setupTransparentWindow();
}

ParticleOverlay::~ParticleOverlay()
{
    stopTimer();
    openGLContext.detach();
}

void ParticleOverlay::setupTransparentWindow()
{
#if JUCE_WINDOWS
    if (auto* peer = getPeer())
    {
        if (auto hwnd = (HWND)peer->getNativeHandle())
        {
            // Enable DWM transparency - this makes black pixels transparent!
            MARGINS margins = { -1, -1, -1, -1 };
            DwmExtendFrameIntoClientArea(hwnd, &margins);

            // Make click-through and topmost
            LONG exStyle = GetWindowLong(hwnd, GWL_EXSTYLE);
            exStyle |= WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW;
            exStyle &= ~WS_EX_APPWINDOW;  // Don't show in taskbar
            SetWindowLong(hwnd, GWL_EXSTYLE, exStyle);

            // Force topmost
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
#endif
}

void ParticleOverlay::setPluginBounds(juce::Rectangle<int> screenBounds)
{
    pluginScreenBounds = screenBounds;
    particleSystem.setEmitterBounds(screenBounds);
    updateWindowBounds();
}

void ParticleOverlay::updateWindowBounds()
{
    if (pluginScreenBounds.isEmpty())
        return;

    // Cover area below the plugin
    overlayBounds = juce::Rectangle<int>(
        pluginScreenBounds.getX() - 50,  // Slight horizontal padding for particle spread
        pluginScreenBounds.getBottom(),
        pluginScreenBounds.getWidth() + 100,
        overflowHeight
    );

    setBounds(overlayBounds);

#if JUCE_WINDOWS
    // Re-apply topmost after bounds change
    if (auto* peer = getPeer())
    {
        if (auto hwnd = (HWND)peer->getNativeHandle())
        {
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
#endif
}

void ParticleOverlay::paint(juce::Graphics& g)
{
    // OpenGL handles everything
    juce::ignoreUnused(g);
}

void ParticleOverlay::timerCallback()
{
    double currentTime = juce::Time::getMillisecondCounterHiRes() / 1000.0;
    float deltaTime = (float)(currentTime - lastFrameTime);
    lastFrameTime = currentTime;

    deltaTime = juce::jmin(deltaTime, 0.1f);

    particleSystem.update(deltaTime);

    openGLContext.triggerRepaint();
}

void ParticleOverlay::newOpenGLContextCreated()
{
    using namespace juce::gl;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void ParticleOverlay::renderOpenGL()
{
    using namespace juce::gl;

    const float scale = (float)openGLContext.getRenderingScale();
    const int width = juce::roundToInt(getWidth() * scale);
    const int height = juce::roundToInt(getHeight() * scale);

    glViewport(0, 0, width, height);

    // Clear to black with 0 alpha - DWM makes this transparent!
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Setup orthographic projection matching our overlay bounds
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Flip Y: OpenGL 0 is bottom, screen 0 is top
    glOrtho(0, getWidth(), getHeight(), 0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    renderParticles();
}

void ParticleOverlay::renderParticles()
{
    using namespace juce::gl;

    const auto& particles = particleSystem.getParticles();
    auto screenPos = getScreenPosition();

    for (const auto& p : particles)
    {
        // Convert from screen coords to local coords
        float localX = p.x - screenPos.x;
        float localY = p.y - screenPos.y;

        // Skip particles outside our bounds
        if (localY < -p.size || localY > getHeight() + p.size)
            continue;
        if (localX < -p.size || localX > getWidth() + p.size)
            continue;

        // Water droplet - cyan/blue with alpha
        float r = 0.3f;
        float g = 0.6f;
        float b = 1.0f;
        float a = p.alpha * 0.9f;

        glColor4f(r, g, b, a);

        // Draw teardrop shape using triangle fan
        float halfW = p.size * 0.5f;
        float halfH = p.size * 0.7f;

        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(localX, localY);  // Center

        const int segments = 12;
        for (int i = 0; i <= segments; ++i)
        {
            float angle = (float)i / (float)segments * 2.0f * 3.14159f;
            float dx = std::cos(angle) * halfW;
            float dy = std::sin(angle) * halfH;
            glVertex2f(localX + dx, localY + dy);
        }
        glEnd();

        // Add a brighter highlight
        glColor4f(0.7f, 0.85f, 1.0f, a * 0.6f);
        float hlSize = p.size * 0.25f;
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(localX - halfW * 0.3f, localY - halfH * 0.3f);
        for (int i = 0; i <= 8; ++i)
        {
            float angle = (float)i / 8.0f * 2.0f * 3.14159f;
            glVertex2f(localX - halfW * 0.3f + std::cos(angle) * hlSize,
                       localY - halfH * 0.3f + std::sin(angle) * hlSize);
        }
        glEnd();
    }
}

void ParticleOverlay::openGLContextClosing()
{
}
