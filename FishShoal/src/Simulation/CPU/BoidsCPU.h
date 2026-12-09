#pragma once

#include "Core/HostFishData.h"
#include "Core/MouseRay.h"
#include "Simulation/ISimulation.h"
#include "SpatialGridCPU.h"

class BoidsCPU : public ISimulation
{
public:
    explicit BoidsCPU(size_t fishCount);
    ~BoidsCPU() override = default;

    BoidsCPU(const BoidsCPU&) = delete;
    BoidsCPU& operator=(const BoidsCPU&) = delete;

    void SetInitialData(const HostFishData& hostData) override;

    void Update(
        float deltaTime,
        const SimulationParameters& params,
        const MouseRay& mouseRay,
        bool mouseActive
    ) override;

    const HostFishData& GetFish() const override { return m_fishBuffer; }

private:
    size_t m_fishCount = 0;

    HostFishData m_fishBuffer;
    HostFishData m_sortedBuffer;

    SpatialGridCPU m_spatialGrid;
};