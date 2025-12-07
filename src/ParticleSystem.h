#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include <random>

struct Particle
{
    float x, y;           // Position in screen coordinates
    float vx, vy;         // Velocity
    float lifetime;       // Remaining lifetime (0-1)
    float maxLifetime;    // Total lifetime for fade calculation
    float size;           // Particle size
    float alpha;          // Current alpha (for fade)
};

class ParticleSystem
{
public:
    ParticleSystem();

    void setEmitterBounds(juce::Rectangle<int> bounds);
    void update(float deltaTime);
    void emit(int count = 1);

    const std::vector<Particle>& getParticles() const { return particles; }

    // Configuration
    float gravity = 400.0f;           // Pixels per second squared
    float emitRate = 30.0f;           // Particles per second
    float particleLifetime = 2.0f;    // Seconds
    float initialVelocityY = 50.0f;   // Initial downward velocity
    float velocityRandomness = 30.0f; // Random velocity variation
    float particleSize = 8.0f;        // Base particle size

private:
    std::vector<Particle> particles;
    juce::Rectangle<int> emitterBounds;
    float emitAccumulator = 0.0f;

    std::mt19937 rng;
    std::uniform_real_distribution<float> dist01{0.0f, 1.0f};

    float randomFloat(float min, float max);
};
