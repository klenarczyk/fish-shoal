#pragma once

#include <algorithm>
#include <cmath>

enum class FishType
{
    DEFAULT, DRIFTER, DART,
    Count,
};

constexpr int FISH_TYPE_COUNT = static_cast<int>(FishType::Count);

constexpr const char* GetFishTypeName(FishType type) noexcept
{
    switch (type)
    {
        case FishType::DEFAULT: return "Default (Cyan)";
        case FishType::DRIFTER: return "Drifter (Orange)";
        case FishType::DART:    return "Dart (Green)";

        default: return "Unknown Fish";
    }
}

// -

struct FishParameters
{
    float separationWeight = 250.0f;
    float alignmentWeight = 7.0f;
    float cohesionWeight = 0.15f;

    float perceptionRadius = 18.0f;
    float separationRadius = 9.0f;

    float minSpeed = 3.5f;
    float maxSpeed = 8.0f;

    float speedMultiplier = 1.0f;
    float forceMultiplier = 1.0f;
};

struct SimulationParameters
{
    FishParameters fishTypes[FISH_TYPE_COUNT]{};

    float simulationSpeed = 1.0f;
    float worldSize = 400.0f;

    float boundaryMargin = 20.0f;
    float boundaryWeight = 20.0f;

    float mouseRadius = 50.0f;
    float mouseWeight = 75.0f;
};

// -

inline SimulationParameters CreateDefaultParameters(size_t fishCount)
{
    SimulationParameters params;

    // Slow, relaxed
    auto& drifter = params.fishTypes[static_cast<int>(FishType::DRIFTER)];

    drifter.separationWeight = 400.0f;
    drifter.alignmentWeight = 5.0f;
    drifter.cohesionWeight = 0.15f;
    drifter.perceptionRadius = 22.0f;
    drifter.separationRadius = 10.0f;
    drifter.minSpeed = 3.0f;
    drifter.maxSpeed = 7.0f;
    drifter.speedMultiplier = 0.9f;
    drifter.forceMultiplier = 0.9f;

    // Fast, highly directional
    auto& dart = params.fishTypes[static_cast<int>(FishType::DART)];

    dart.separationWeight = 120.0f;
    dart.alignmentWeight = 10.0f;
    dart.cohesionWeight = 0.20f;
    dart.perceptionRadius = 15.0f;
    dart.separationRadius = 8.0f;
    dart.minSpeed = 4.0f;
    dart.maxSpeed = 10.0f;
    dart.speedMultiplier = 1.2f;
    dart.forceMultiplier = 1.5f;

    // -

    float maxPerception = 1.0f;
    for (int t = 0; t < FISH_TYPE_COUNT; t++)
    {
        maxPerception = std::max(maxPerception, params.fishTypes[t].perceptionRadius);
    }

    // Scale the world size so there are ~20 fish per cell
    constexpr float kTargetFishPerCell = 20.0f;
    float scaledWorld = maxPerception * std::cbrt(static_cast<float>(fishCount) / kTargetFishPerCell);
    params.worldSize = std::max(300.0f, scaledWorld);

    return params;
}