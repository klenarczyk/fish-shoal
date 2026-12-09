#include "Simulation.h"

#include "Core/FishSpawner.h"
#include "CPU/BoidsCPU.h"
#include "GPU/BoidsGPU.cuh"

#include <chrono>
#include <stdexcept>

Simulation::Simulation(size_t fishCount, const SimulationParameters& params, bool useCuda)
    : m_params{ params }
{
    using Clock = std::chrono::high_resolution_clock;

    m_backend = useCuda ? SimulationBackend::GPU : SimulationBackend::CPU;

    switch (m_backend)
    {
        case SimulationBackend::CPU:
            m_boids = std::make_unique<BoidsCPU>(fishCount);
            break;

        case SimulationBackend::GPU:
            m_boids = std::make_unique<BoidsGPU>(fishCount);
            break;

        default:
            throw std::invalid_argument("Unknown simulation backend.");
    }

    HostFishData initialFish{ fishCount };

    // Measure data generation
    auto t0 = Clock::now();
    SpawnFish(initialFish, params.worldSize);
    auto t1 = Clock::now();

    m_boids->SetInitialData(initialFish);
    m_boids->SetDataGenerationTime(
        std::chrono::duration<float, std::milli>((t1 - t0)).count()
    );
}

void Simulation::Update(float deltaTime)
{
    m_boids->Update(deltaTime, m_params, m_mouseRay, m_mouseActive);
}

void Simulation::PrepareRenderData(cudaGraphicsResource* vboResource) 
{
    if (m_backend != SimulationBackend::GPU || !vboResource) return;
    
    if (auto* gpuBoids = dynamic_cast<BoidsGPU*>(m_boids.get()))
    {
        gpuBoids->PrepareRenderData(vboResource);
    }
}