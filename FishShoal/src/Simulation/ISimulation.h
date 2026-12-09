#pragma once

#include "Core/HostFishData.h"
#include "Core/SimulationParameters.h"
#include "Core/SimulationTimings.h"
#include "Core/MouseRay.h"

enum class SimulationBackend
{
    CPU, GPU
};

class ISimulation
{
public:
	virtual ~ISimulation() = default;

	virtual void SetInitialData(const HostFishData& data) = 0;

	virtual void Update(float deltaTime,
        const SimulationParameters& params,
        const MouseRay& mouseRay,
        bool mouseActive
    ) = 0;

	virtual const HostFishData& GetFish() const = 0;
    const SimulationTimings& GetTimings() const { return m_timings; }

    void SetDataGenerationTime(float ms) { m_timings.dataGenerationMs = ms; }
    void RecordRenderAndCopyMs(float packMs, float uploadMs)
    {
        m_timings.renderPrepMs = packMs;
        m_timings.perFrameCopyMs = uploadMs;
    }

protected:
    mutable SimulationTimings m_timings{};
};