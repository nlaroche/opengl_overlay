#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include <random>

struct Particle
{
    float x, y;
    float vx, vy;
    float lifetime;
    float maxLifetime;
    float size;
    float alpha;
    bool isSplash;
};

struct DripPoint
{
    float x;              // X position along bottom edge
    float accumulation;   // How much water has accumulated (0-1)
    float rate;           // How fast this point accumulates
    float threshold;      // When to release a drop
    float wobble;         // Visual wobble phase
};

class ParticleSystem
{
public:
    ParticleSystem();

    void setEmitterBounds(juce::Rectangle<int> bounds);
    void setGroundLevel(int y) { groundLevel = y; }
    void update(float deltaTime);

    const std::vector<Particle>& getParticles() const { return particles; }
    const std::vector<DripPoint>& getDripPoints() const { return dripPoints; }
    juce::Rectangle<int> getEmitterBounds() const { return emitterBounds; }

    // Configuration
    float gravity = 500.0f;
    float particleLifetime = 4.0f;
    float initialVelocityY = 50.0f;
    float velocityRandomness = 30.0f;
    float particleSize = 10.0f;

    // Splash settings
    int splashCount = 5;
    float splashVelocity = 180.0f;
    float splashSize = 4.0f;

    // Drip settings
    int numDripPoints = 8;
    float baseAccumulationRate = 0.3f;

private:
    std::vector<Particle> particles;
    std::vector<Particle> pendingSplashes;
    std::vector<DripPoint> dripPoints;
    juce::Rectangle<int> emitterBounds;
    int groundLevel = 9999;

    std::mt19937 rng;
    std::uniform_real_distribution<float> dist01{0.0f, 1.0f};

    float randomFloat(float min, float max);
    void spawnSplash(const Particle& parent);
    void emitFromDripPoint(DripPoint& dp);
    void initializeDripPoints();
};
