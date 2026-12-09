#pragma once

#include "HostFishData.h"
#include "SimulationParameters.h"

#include <random>

inline void SpawnFish(HostFishData& fish, float worldSize, unsigned int seed = 42)
{
    std::mt19937 rng{ seed };

    std::uniform_real_distribution<float> position{ -worldSize * 0.45f, worldSize * 0.45f };
    std::uniform_real_distribution<float> velocity{ -1.0f, 1.0f };

    auto randomVelocity = [&]() -> float
    {
        float v = velocity(rng);

        while (v > -0.5f && v < 0.5f)
            v = velocity(rng);

        return v;
    };

    for (size_t i = 0; i < fish.size(); i++)
    {
        fish.posX[i] = position(rng);
        fish.posY[i] = position(rng);
        fish.posZ[i] = position(rng);

        fish.velX[i] = randomVelocity();
        fish.velY[i] = randomVelocity();
        fish.velZ[i] = randomVelocity();

        fish.type[i] = static_cast<int>(i % FISH_TYPE_COUNT);
    }
}