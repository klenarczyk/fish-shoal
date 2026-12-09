#pragma once

#include "Common/DeviceFishData.cuh"
#include "Core/MouseRay.h"
#include "Simulation/ISimulation.h"
#include "SpatialGridGPU.cuh"

#include <cuda_runtime.h>

class BoidsGPU : public ISimulation
{
public:
    explicit BoidsGPU(size_t fishCount);
    ~BoidsGPU() override;

    BoidsGPU(const BoidsGPU&) = delete;
    BoidsGPU& operator=(const BoidsGPU&) = delete;

    void SetInitialData(const HostFishData& hostData) override;

    void Update(
        float deltaTime,
        const SimulationParameters& params,
        const MouseRay& mouseRay,
        bool mouseActive
    ) override;

    const DeviceFishData& GetCurrentDeviceFish() const { return m_fishBuffer; }
    DeviceFishData& GetCurrentDeviceFish() { return m_fishBuffer; }

    void DownloadCurrentToHost(HostFishData& hostData) const
    {
        m_fishBuffer.DownloadToHost(hostData);
    }

    const HostFishData& GetFish() const override;

    // Populates OpenGL VBO directly from GPU memory via CUDA
    void PrepareRenderData(cudaGraphicsResource* vboResource) const;

private:
    size_t m_fishCount = 0;

    DeviceFishData m_fishBuffer;
    DeviceFishData m_sortedBuffer;

    SpatialGridGPU m_spatialGrid;
    mutable HostFishData m_hostFish;

    // Benchmarks
    cudaEvent_t m_evStart = nullptr;
    cudaEvent_t m_evAfterGrid = nullptr;
    cudaEvent_t m_evAfterBoids = nullptr;
    cudaEvent_t m_evAfterRenderPrep = nullptr;
};