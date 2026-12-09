#pragma once

#include "Core/HostFishData.h"
#include "Core/MouseRay.h"
#include "Core/SimulationParameters.h"
#include "Core/SimulationTimings.h"
#include "ISimulation.h"

#include <cuda_runtime.h>

#include <memory>

class Simulation
{
public:
	Simulation(size_t fishCount, const SimulationParameters& params, bool useCuda);

	Simulation(const Simulation&) = delete;
	Simulation& operator=(const Simulation&) = delete;

	void Update(float deltaTime);

	void SetMouseRay(const MouseRay& ray, bool active)
	{
		m_mouseRay = ray;
		m_mouseActive = active;
	}

	void PrepareRenderData(cudaGraphicsResource* vboResource); // GPU: Populates the registered VBO directly from GPU memory

	const HostFishData& GetFishData() const { return m_boids->GetFish(); }
	const SimulationParameters& GetParameters() const { return m_params; }
	SimulationParameters& GetParameters() { return m_params; }
	SimulationBackend GetBackend() const { return m_backend; }
	const SimulationTimings& GetTimings() const { return m_boids->GetTimings(); }

	void SetDataGenerationTime(float ms) { m_boids->SetDataGenerationTime(ms); }
	void RecordRenderAndCopyMs(float lastPackMs, float lastUploadMs)
	{
		m_boids->RecordRenderAndCopyMs(lastPackMs, lastUploadMs);
	}

private:
	SimulationParameters m_params;
	SimulationBackend m_backend = SimulationBackend::CPU;

	MouseRay m_mouseRay;
	bool m_mouseActive = false;

	std::unique_ptr<ISimulation> m_boids;
};