#include "ParticleSystem.h"

ParticleSystem::ParticleSystem()
    : rng(std::random_device{}())
{
    particles.reserve(500);
}

void ParticleSystem::setEmitterBounds(juce::Rectangle<int> bounds)
{
    emitterBounds = bounds;
}

float ParticleSystem::randomFloat(float min, float max)
{
    return min + dist01(rng) * (max - min);
}

void ParticleSystem::emit(int count)
{
    if (emitterBounds.isEmpty())
        return;

    for (int i = 0; i < count; ++i)
    {
        Particle p;

        // Spawn along bottom edge of plugin bounds
        p.x = randomFloat((float)emitterBounds.getX(),
                          (float)emitterBounds.getRight());
        p.y = (float)emitterBounds.getBottom();

        // Initial velocity - mostly downward with some randomness
        p.vx = randomFloat(-velocityRandomness, velocityRandomness);
        p.vy = initialVelocityY + randomFloat(0, velocityRandomness);

        // Lifetime
        p.maxLifetime = particleLifetime + randomFloat(-0.5f, 0.5f);
        p.lifetime = p.maxLifetime;

        // Size with slight variation
        p.size = particleSize + randomFloat(-2.0f, 2.0f);

        p.alpha = 1.0f;

        particles.push_back(p);
    }
}

void ParticleSystem::update(float deltaTime)
{
    // Emit new particles based on rate
    emitAccumulator += deltaTime * emitRate;
    while (emitAccumulator >= 1.0f)
    {
        emit(1);
        emitAccumulator -= 1.0f;
    }

    // Update existing particles
    for (auto& p : particles)
    {
        // Apply gravity
        p.vy += gravity * deltaTime;

        // Update position
        p.x += p.vx * deltaTime;
        p.y += p.vy * deltaTime;

        // Update lifetime
        p.lifetime -= deltaTime;

        // Fade out based on lifetime
        float lifeRatio = p.lifetime / p.maxLifetime;
        p.alpha = lifeRatio;
    }

    // Remove dead particles
    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
                       [](const Particle& p) { return p.lifetime <= 0.0f; }),
        particles.end());
}
