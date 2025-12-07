#include "ParticleSystem.h"
#include <cmath>

ParticleSystem::ParticleSystem()
    : rng(std::random_device{}())
{
    particles.reserve(1000);
    pendingSplashes.reserve(100);
}

void ParticleSystem::setEmitterBounds(juce::Rectangle<int> bounds)
{
    if (bounds.isEmpty())
        return;

    bool needsReinit = emitterBounds.isEmpty() ||
                       bounds.getWidth() != emitterBounds.getWidth();

    // Calculate offset if just moving (not resizing)
    float offsetX = (float)(bounds.getX() - emitterBounds.getX());

    emitterBounds = bounds;

    if (needsReinit)
    {
        initializeDripPoints();
    }
    else if (offsetX != 0.0f)
    {
        // Just shift existing drip points, preserve their state
        for (auto& dp : dripPoints)
            dp.x += offsetX;
    }
}

void ParticleSystem::initializeDripPoints()
{
    dripPoints.clear();

    if (emitterBounds.isEmpty())
        return;

    float width = (float)emitterBounds.getWidth();
    float startX = (float)emitterBounds.getX();

    // Create drip points along bottom edge with some randomness
    for (int i = 0; i < numDripPoints; ++i)
    {
        DripPoint dp;

        // Distribute along width with slight randomness
        float baseX = startX + (width / (numDripPoints + 1)) * (i + 1);
        dp.x = baseX + randomFloat(-width * 0.05f, width * 0.05f);

        // Randomize accumulation parameters
        dp.accumulation = randomFloat(0.0f, 0.5f);  // Start partially filled
        dp.rate = baseAccumulationRate * randomFloat(0.6f, 1.4f);
        dp.threshold = randomFloat(0.85f, 1.0f);
        dp.wobble = randomFloat(0.0f, 6.28f);

        dripPoints.push_back(dp);
    }
}

float ParticleSystem::randomFloat(float min, float max)
{
    return min + dist01(rng) * (max - min);
}

void ParticleSystem::emitFromDripPoint(DripPoint& dp)
{
    Particle p;

    p.x = dp.x;
    p.y = (float)emitterBounds.getBottom();

    // Initial velocity - mostly downward with slight randomness
    p.vx = randomFloat(-velocityRandomness * 0.5f, velocityRandomness * 0.5f);
    p.vy = initialVelocityY + randomFloat(0, velocityRandomness * 0.5f);

    // Larger drops when more accumulated
    float sizeMult = 0.8f + dp.accumulation * 0.4f;
    p.size = particleSize * sizeMult + randomFloat(-1.0f, 2.0f);

    p.maxLifetime = particleLifetime + randomFloat(-0.5f, 0.5f);
    p.lifetime = p.maxLifetime;
    p.alpha = 1.0f;
    p.isSplash = false;

    particles.push_back(p);

    // Reset accumulation (not to zero, some residue remains)
    dp.accumulation = randomFloat(0.0f, 0.2f);
    dp.threshold = randomFloat(0.85f, 1.0f);
}

void ParticleSystem::spawnSplash(const Particle& parent)
{
    for (int i = 0; i < splashCount; ++i)
    {
        Particle p;

        p.x = parent.x + randomFloat(-5.0f, 5.0f);
        p.y = (float)groundLevel;

        // Arc distribution - upward and outward
        float angle = randomFloat(-3.14159f * 0.85f, -3.14159f * 0.15f);
        float speed = splashVelocity * randomFloat(0.4f, 1.1f);

        p.vx = std::cos(angle) * speed + parent.vx * 0.3f;
        p.vy = std::sin(angle) * speed;

        p.maxLifetime = randomFloat(0.3f, 0.7f);
        p.lifetime = p.maxLifetime;
        p.size = splashSize + randomFloat(-1.0f, 1.5f);
        p.alpha = 0.9f;
        p.isSplash = true;

        pendingSplashes.push_back(p);
    }
}

void ParticleSystem::update(float deltaTime)
{
    // Update drip points
    for (auto& dp : dripPoints)
    {
        // Accumulate water
        dp.accumulation += dp.rate * deltaTime;

        // Update wobble animation
        dp.wobble += deltaTime * 3.0f;
        if (dp.wobble > 6.28f) dp.wobble -= 6.28f;

        // Release drop when threshold reached
        if (dp.accumulation >= dp.threshold)
        {
            emitFromDripPoint(dp);
        }
    }

    pendingSplashes.clear();

    // Update existing particles
    for (auto& p : particles)
    {
        p.vy += gravity * deltaTime;
        p.x += p.vx * deltaTime;
        p.y += p.vy * deltaTime;
        p.lifetime -= deltaTime;

        float lifeRatio = p.lifetime / p.maxLifetime;
        p.alpha = lifeRatio;

        // Ground collision
        if (!p.isSplash && p.y >= groundLevel && p.vy > 0)
        {
            spawnSplash(p);
            p.lifetime = 0;
        }

        // Splash bounce
        if (p.isSplash && p.y >= groundLevel && p.vy > 0)
        {
            p.y = (float)groundLevel;
            p.vy = -p.vy * 0.25f;
            p.vx *= 0.6f;
        }
    }

    // Add pending splashes
    for (auto& splash : pendingSplashes)
        particles.push_back(splash);

    // Remove dead particles
    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
                       [](const Particle& p) { return p.lifetime <= 0.0f; }),
        particles.end());
}
