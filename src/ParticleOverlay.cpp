#include "ParticleOverlay.h"
#include <cmath>

#if JUCE_WINDOWS
#include <Windows.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#endif

ParticleOverlay::ParticleOverlay()
{
    setOpaque(true);
    setVisible(true);

    // Get the total display area
    monitorBounds = juce::Desktop::getInstance().getDisplays().getTotalBounds(true);

    // Add to desktop - cover the full monitor area
    addToDesktop(juce::ComponentPeer::windowIsTemporary);
    setBounds(monitorBounds);

    // Attach OpenGL
    openGLContext.setRenderer(this);
    openGLContext.setContinuousRepainting(false);
    openGLContext.attachTo(*this);

    // Start animation
    startTimerHz(60);
    lastFrameTime = juce::Time::getMillisecondCounterHiRes() / 1000.0;

    // Set ground level to bottom of screen
    particleSystem.setGroundLevel(monitorBounds.getBottom() - 5);

    // Setup Windows transparency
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
            // Set extended window styles FIRST
            LONG exStyle = GetWindowLong(hwnd, GWL_EXSTYLE);
            // WS_EX_LAYERED: enables per-pixel alpha
            // WS_EX_TRANSPARENT: makes window click-through
            // WS_EX_TOPMOST: always on top
            // WS_EX_TOOLWINDOW: no taskbar button
            // WS_EX_NOACTIVATE: don't activate when clicked
            exStyle |= WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
            exStyle &= ~WS_EX_APPWINDOW;
            SetWindowLong(hwnd, GWL_EXSTYLE, exStyle);

            // Apply the style changes
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);

            // Now enable DWM transparency (black = transparent)
            MARGINS margins = { -1, -1, -1, -1 };
            DwmExtendFrameIntoClientArea(hwnd, &margins);
        }
    }
#endif
}

juce::Rectangle<int> ParticleOverlay::getMonitorBounds()
{
    return juce::Desktop::getInstance().getDisplays().getTotalBounds(true);
}

void ParticleOverlay::setPluginBounds(juce::Rectangle<int> screenBounds)
{
    pluginScreenBounds = screenBounds;
    particleSystem.setEmitterBounds(screenBounds);
}

void ParticleOverlay::updateOverlayPosition()
{
    // Keep overlay covering full monitor
    auto newMonitorBounds = getMonitorBounds();
    if (newMonitorBounds != monitorBounds)
    {
        monitorBounds = newMonitorBounds;
        setBounds(monitorBounds);
        particleSystem.setGroundLevel(monitorBounds.getBottom() - 5);
    }

#if JUCE_WINDOWS
    if (auto* peer = getPeer())
    {
        if (auto hwnd = (HWND)peer->getNativeHandle())
        {
            // Ensure click-through stays active
            LONG exStyle = GetWindowLong(hwnd, GWL_EXSTYLE);
            if (!(exStyle & WS_EX_TRANSPARENT))
            {
                exStyle |= WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE;
                SetWindowLong(hwnd, GWL_EXSTYLE, exStyle);
            }

            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
#endif
}

void ParticleOverlay::paint(juce::Graphics& g)
{
    juce::ignoreUnused(g);
}

void ParticleOverlay::timerCallback()
{
    double currentTime = juce::Time::getMillisecondCounterHiRes() / 1000.0;
    float deltaTime = (float)(currentTime - lastFrameTime);
    lastFrameTime = currentTime;

    deltaTime = juce::jmin(deltaTime, 0.1f);

    particleSystem.update(deltaTime);
    updateOverlayPosition();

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

    // Clear to transparent black
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Setup orthographic projection in screen coordinates
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Use screen coordinates directly (origin at top-left of monitor)
    glOrtho(monitorBounds.getX(), monitorBounds.getRight(),
            monitorBounds.getBottom(), monitorBounds.getY(),
            -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    renderDripPoints();
    renderParticles();
}

void ParticleOverlay::renderDripPoints()
{
    using namespace juce::gl;

    const auto& dripPoints = particleSystem.getDripPoints();
    auto bounds = particleSystem.getEmitterBounds();

    if (bounds.isEmpty())
        return;

    float bottomY = (float)bounds.getBottom();

    for (const auto& dp : dripPoints)
    {
        float accumulation = dp.accumulation;

        // Size grows with accumulation
        float baseSize = 6.0f + accumulation * 12.0f;

        // Wobble effect - drop wobbles more as it gets heavier
        float wobbleAmount = accumulation * 3.0f;
        float wobbleX = std::sin(dp.wobble) * wobbleAmount * 0.3f;
        float wobbleY = std::sin(dp.wobble * 1.5f) * wobbleAmount;

        // Drop hangs lower as it accumulates
        float hangY = bottomY + accumulation * 8.0f + wobbleY;

        // Main drop body color
        float alpha = 0.6f + accumulation * 0.3f;
        glColor4f(0.15f, 0.35f, 0.6f, alpha);

        // Draw teardrop shape hanging from edge
        float dropWidth = baseSize * 0.6f;
        float dropHeight = baseSize;

        glBegin(GL_TRIANGLE_FAN);
        // Center of drop
        glVertex2f(dp.x + wobbleX, hangY);

        // Draw elongated teardrop
        const int segments = 12;
        for (int i = 0; i <= segments; ++i)
        {
            float angle = (float)i / (float)segments * 2.0f * 3.14159f;
            float dx = std::cos(angle) * dropWidth;
            float dy = std::sin(angle) * dropHeight;

            // Flatten top (attached to edge), round bottom
            if (dy < 0)
            {
                dy *= 0.3f;  // Flatten top
                dx *= 0.8f;
            }

            glVertex2f(dp.x + wobbleX + dx, hangY + dy);
        }
        glEnd();

        // Highlight
        glColor4f(0.4f, 0.6f, 0.9f, alpha * 0.5f);
        float hlSize = dropWidth * 0.35f;
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(dp.x + wobbleX - dropWidth * 0.2f, hangY + dropHeight * 0.3f);
        for (int i = 0; i <= 8; ++i)
        {
            float angle = (float)i / 8.0f * 2.0f * 3.14159f;
            glVertex2f(dp.x + wobbleX - dropWidth * 0.2f + std::cos(angle) * hlSize,
                       hangY + dropHeight * 0.3f + std::sin(angle) * hlSize * 0.7f);
        }
        glEnd();

        // Connection to edge - thin neck
        glColor4f(0.15f, 0.35f, 0.6f, alpha * 0.8f);
        float neckWidth = 2.0f + accumulation * 2.0f;
        glBegin(GL_QUADS);
        glVertex2f(dp.x - neckWidth, bottomY);
        glVertex2f(dp.x + neckWidth, bottomY);
        glVertex2f(dp.x + wobbleX + dropWidth * 0.3f, hangY - dropHeight * 0.2f);
        glVertex2f(dp.x + wobbleX - dropWidth * 0.3f, hangY - dropHeight * 0.2f);
        glEnd();
    }
}

void ParticleOverlay::renderParticles()
{
    using namespace juce::gl;

    const auto& particles = particleSystem.getParticles();

    for (const auto& p : particles)
    {
        // Calculate speed for elongation effect
        float speed = std::sqrt(p.vx * p.vx + p.vy * p.vy);
        float maxSpeed = 800.0f;
        float speedRatio = juce::jmin(speed / maxSpeed, 1.0f);

        // Base size
        float baseSize = p.size;

        // Width shrinks as speed increases, height stretches
        float width = baseSize * (1.0f - speedRatio * 0.6f);   // Gets narrower
        float height = baseSize * (1.0f + speedRatio * 2.0f);  // Gets longer

        // Calculate angle from velocity
        float angle = std::atan2(p.vy, p.vx);

        // Colors matching the water shader
        float alpha = p.alpha * 0.85f;

        // Main droplet color - matches water surface color
        float r, g, b;
        if (p.isSplash)
        {
            // Splash particles - lighter, more highlight color
            r = 0.3f + speedRatio * 0.2f;
            g = 0.5f + speedRatio * 0.2f;
            b = 0.8f + speedRatio * 0.15f;
        }
        else
        {
            // Main drops - deeper water color
            r = 0.15f + speedRatio * 0.1f;
            g = 0.35f + speedRatio * 0.15f;
            b = 0.6f + speedRatio * 0.2f;
        }

        // Draw elongated droplet oriented along velocity
        glPushMatrix();
        glTranslatef(p.x, p.y, 0.0f);
        glRotatef(angle * 180.0f / 3.14159f - 90.0f, 0.0f, 0.0f, 1.0f);

        // Main body
        glColor4f(r, g, b, alpha);

        const int segments = 16;
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(0.0f, 0.0f);
        for (int i = 0; i <= segments; ++i)
        {
            float a = (float)i / (float)segments * 2.0f * 3.14159f;
            float dx = std::cos(a) * width * 0.5f;
            float dy = std::sin(a) * height * 0.5f;

            // Taper the tail (bottom) for teardrop shape when moving fast
            if (dy < 0 && speedRatio > 0.2f)
            {
                float taper = 1.0f - (speedRatio * 0.5f * (-dy / (height * 0.5f)));
                dx *= taper;
            }

            glVertex2f(dx, dy);
        }
        glEnd();

        // Highlight on the leading edge
        float hlAlpha = alpha * 0.5f * (0.5f + speedRatio * 0.5f);
        glColor4f(0.5f, 0.75f, 1.0f, hlAlpha);

        float hlSize = width * 0.3f;
        float hlOffset = height * 0.25f;

        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(0.0f, hlOffset);
        for (int i = 0; i <= 8; ++i)
        {
            float a = (float)i / 8.0f * 2.0f * 3.14159f;
            glVertex2f(std::cos(a) * hlSize, hlOffset + std::sin(a) * hlSize * 0.7f);
        }
        glEnd();

        glPopMatrix();
    }
}

void ParticleOverlay::openGLContextClosing()
{
}
