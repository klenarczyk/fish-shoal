#include "BoidsGPU.cuh"

#include "Common/CudaUtils.cuh"
#include "Common/RenderInterop.cuh"

#include <algorithm>

namespace
{
    constexpr int kBlockSize = 256;
    constexpr float kMaxAccel = 10.0f;

    __device__ inline int ClampInt(int value, int min, int max)
    {
        return (value < min) ? min : ((value > max) ? max : value);
    }

    __global__ void UpdateBoidsKernel(
        const FishDataView sorted,
        FishDataView output,
        int fishCount,
        float deltaTime,
        SimulationParameters simParams,
        GridParameters gridParams,
        const int* sortedCellIndices,
        const int* cellStart, const int* cellEnd,
        Vec3f rayOrigin, Vec3f rayDir,
        bool mouseActive)
    {
        int idx = blockIdx.x * blockDim.x + threadIdx.x;
        if (idx >= fishCount) return;

        deltaTime *= simParams.simulationSpeed;

        Vec3f pos{ sorted.posX[idx], sorted.posY[idx], sorted.posZ[idx] };
        Vec3f vel{ sorted.velX[idx], sorted.velY[idx], sorted.velZ[idx] };

        int type = ClampInt(sorted.type[idx], 0, FISH_TYPE_COUNT - 1);
        FishParameters fishParams = simParams.fishTypes[type];

        float percR = fishParams.perceptionRadius;
        float percRSq = percR * percR;
        float sepRSq = fishParams.separationRadius * fishParams.separationRadius;

        // Decode grid coords
        int cellIdx = sortedCellIndices[idx];
        int cx = cellIdx % gridParams.gridSize;
        int rem = cellIdx / gridParams.gridSize;
        int cy = rem % gridParams.gridSize;
        int cz = rem / gridParams.gridSize;

        Vec3f sepSum{ 0.0f, 0.0f, 0.0f };
        int sepCount = 0;

        Vec3f aliVelSum{ 0.0f, 0.0f, 0.0f };
        Vec3f cohPosSum{ 0.0f, 0.0f, 0.0f };
        int sameTypeCount = 0;
        
        // Each fish needs to check a 3x3x3 cube (since gridSize == maxPerceptionRange)
        for (int dz = -1; dz <= 1; dz++)
        {
            int ncz = cz + dz;
            if (ncz < 0 || ncz >= gridParams.gridSize) continue;

            for (int dy = -1; dy <= 1; dy++)
            {
                int ncy = cy + dy;
                if (ncy < 0 || ncy >= gridParams.gridSize) continue;

                for (int dx = -1; dx <= 1; dx++)
                {
                    int ncx = cx + dx;
                    if (ncx < 0 || ncx >= gridParams.gridSize) continue;

                    int nCell = ncx + gridParams.gridSize * (ncy + gridParams.gridSize * ncz);
                    int start = cellStart[nCell];
                    if (start < 0) continue; // Empty cell

                    int end = cellEnd[nCell];

                    for (int k = start; k < end; k++)
                    {
                        if (idx == k) continue;

                        Vec3f otherPos{ sorted.posX[k], sorted.posY[k], sorted.posZ[k] };
                        Vec3f diff = otherPos - pos;

                        float distSq = LengthSq(diff);
                        if (distSq < percRSq && distSq > 1e-12f)
                        {
                            // Separation applies across all species
                            if (distSq < sepRSq)
                            {
                                float dist = sqrtf(distSq);

                                if (dist < fishParams.separationRadius)
                                {
                                    float strength = (fishParams.separationRadius - dist) / fishParams.separationRadius;
                                    Vec3f away = (pos - otherPos) / dist;

                                    sepSum = sepSum + away * strength;
                                    sepCount++;
                                }
                            }

                            // Alignment and cohesion apply only to the same species
                            if (sorted.type[k] == type)
                            {
                                Vec3f otherVel{ sorted.velX[k], sorted.velY[k], sorted.velZ[k] };
                                aliVelSum = aliVelSum + otherVel;
                                cohPosSum = cohPosSum + otherPos;
                                sameTypeCount++;
                            }
                        }
                    }
                }
            }
        }

        // - Steering Forces -

        Vec3f separation{ 0.0f, 0.0f, 0.0f };
        if (sepCount > 0)
        {
            separation = (sepSum / static_cast<float>(sepCount));
        }

        Vec3f alignment{ 0.0f, 0.0f, 0.0f };
        Vec3f cohesion{ 0.0f, 0.0f, 0.0f };
        if (sameTypeCount > 0)
        {
            float invCount = 1.0f / static_cast<float>(sameTypeCount);
            alignment = aliVelSum * invCount - vel;
            cohesion = cohPosSum * invCount - pos;
        }

        // - Soft Boundary Force -

        Vec3f boundary{ 0.0f, 0.0f, 0.0f };
        float halfSize = simParams.worldSize * 0.5f;
        float margin = simParams.boundaryMargin;

        if (pos.x < -halfSize + margin) boundary.x += (-halfSize + margin) - pos.x;
        if (pos.x > halfSize - margin) boundary.x += (halfSize - margin) - pos.x;

        if (pos.y < -halfSize + margin) boundary.y += (-halfSize + margin) - pos.y;
        if (pos.y > halfSize - margin) boundary.y += (halfSize - margin) - pos.y;

        if (pos.z < -halfSize + margin) boundary.z += (-halfSize + margin) - pos.z;
        if (pos.z > halfSize - margin) boundary.z += (halfSize - margin) - pos.z;

        // - Mouse Ray Repulsion -

        Vec3f mouseForce{ 0.0f, 0.0f, 0.0f };
        if (mouseActive)
        {
            Vec3f originToFish = pos - rayOrigin;
            float t = Dot(originToFish, rayDir);

            if (t > 0.0f) // Ignore fish behind the camera
            {
                Vec3f closestPoint = rayOrigin + rayDir * t;
                Vec3f awayFromRay = pos - closestPoint;
                float distSq = LengthSq(awayFromRay);
                float mRadius = simParams.mouseRadius;

                if (distSq < mRadius * mRadius && distSq > 1e-12f)
                {
                    float dist = sqrtf(distSq);
                    float falloff = (mRadius - dist) / mRadius;
                    mouseForce = (awayFromRay / dist) * falloff;
                }
            }
        }

        // - Final Acceleration -

        Vec3f accel =
            separation * fishParams.separationWeight +
            alignment * fishParams.alignmentWeight +
            cohesion * fishParams.cohesionWeight +
            boundary * simParams.boundaryWeight +
            mouseForce * simParams.mouseWeight;

        float maxAccel = kMaxAccel * fishParams.forceMultiplier;
        accel = ClampLength(accel, maxAccel);

        Vec3f newVel = vel + accel * deltaTime;
        newVel = LimitSpeed(newVel * fishParams.speedMultiplier, fishParams.minSpeed, fishParams.maxSpeed);

        Vec3f newPos = pos + newVel * deltaTime;

        output.posX[idx] = newPos.x;
        output.posY[idx] = newPos.y;
        output.posZ[idx] = newPos.z;

        output.velX[idx] = newVel.x;
        output.velY[idx] = newVel.y;
        output.velZ[idx] = newVel.z;

        output.type[idx] = type;
    }
}

BoidsGPU::BoidsGPU(std::size_t fishCount)
    : m_fishCount{ fishCount },
    m_fishBuffer{ fishCount },
    m_sortedBuffer{ fishCount },
    m_hostFish{ fishCount }
{
    CUDA_CHECK(cudaEventCreate(&m_evStart));
    CUDA_CHECK(cudaEventCreate(&m_evAfterGrid));
    CUDA_CHECK(cudaEventCreate(&m_evAfterBoids));
    CUDA_CHECK(cudaEventCreate(&m_evAfterRenderPrep));
}

BoidsGPU::~BoidsGPU()
{
    if (m_evStart) cudaEventDestroy(m_evStart);
    if (m_evAfterGrid) cudaEventDestroy(m_evAfterGrid);
    if (m_evAfterBoids) cudaEventDestroy(m_evAfterBoids);
    if (m_evAfterRenderPrep) cudaEventDestroy(m_evAfterRenderPrep);
}

void BoidsGPU::SetInitialData(const HostFishData& hostData)
{
    if (hostData.size() != m_fishCount)
    {
        m_fishCount = hostData.size();

        m_fishBuffer.Allocate(m_fishCount);
        m_sortedBuffer.Allocate(m_fishCount);

        m_hostFish.resize(m_fishCount);
    }

    // Measure CPU-GPU data copy
    CUDA_CHECK(cudaEventRecord(m_evStart));
    m_fishBuffer.UploadFromHost(hostData);
    CUDA_CHECK(cudaEventRecord(m_evAfterGrid));

    CUDA_CHECK(cudaEventSynchronize(m_evAfterGrid));
    CUDA_CHECK(cudaEventElapsedTime(&m_timings.initialHostToDeviceMs, m_evStart, m_evAfterGrid));
    
    m_hostFish = hostData;
}

void BoidsGPU::Update(
    float deltaTime,
    const SimulationParameters& params,
    const MouseRay& mouseRay,
    bool mouseActive)
{
    int fishCount = static_cast<int>(m_fishCount);
    if (fishCount <= 0 || deltaTime <= 0.0f) return;

    // - Rebuild the spatial grid -

    float maxPerception = 1.0f;
    for (int t = 0; t < FISH_TYPE_COUNT; t++)
    {
        maxPerception = std::max(maxPerception, params.fishTypes[t].perceptionRadius);
    }

    float cellSize = std::max(1.0f, maxPerception);

    // Measure spatial grid build
    CUDA_CHECK(cudaEventRecord(m_evStart));
    m_spatialGrid.Build(
        m_fishBuffer,
        m_sortedBuffer,
        params.worldSize,
        cellSize
    );
    CUDA_CHECK(cudaEventRecord(m_evAfterGrid));

    // -

    int numBlocks = (fishCount + kBlockSize - 1) / kBlockSize;

    Vec3f rayOrigin{ mouseRay.originX, mouseRay.originY, mouseRay.originZ };
    Vec3f rayDir{ mouseRay.dirX, mouseRay.dirY, mouseRay.dirZ };

    UpdateBoidsKernel<<<numBlocks, kBlockSize>>>(
        m_sortedBuffer.GetView(),
        m_fishBuffer.GetView(),
        fishCount,
        deltaTime,
        params,
        m_spatialGrid.GetGridParameters(),
        m_spatialGrid.GetSortedCellIndices(),
        m_spatialGrid.GetCellStart(),
        m_spatialGrid.GetCellEnd(),
        rayOrigin, rayDir,
        mouseActive
    );
    CUDA_CHECK(cudaGetLastError());
    CUDA_CHECK(cudaEventRecord(m_evAfterBoids));

    CUDA_CHECK(cudaEventSynchronize(m_evAfterBoids));
    CUDA_CHECK(cudaEventElapsedTime(&m_timings.gridBuildMs, m_evStart, m_evAfterGrid));
    CUDA_CHECK(cudaEventElapsedTime(&m_timings.boidsStepMs, m_evAfterGrid, m_evAfterBoids));
}

const HostFishData& BoidsGPU::GetFish() const
{
    m_fishBuffer.DownloadToHost(m_hostFish);
    return m_hostFish;
}

void BoidsGPU::PrepareRenderData(cudaGraphicsResource* vboResource) const
{
    // Measure render pass
    CUDA_CHECK(cudaEventRecord(m_evAfterBoids));
    LaunchPrepareRenderData(m_fishBuffer, vboResource);
    CUDA_CHECK(cudaEventRecord(m_evAfterRenderPrep));

    CUDA_CHECK(cudaEventSynchronize(m_evAfterRenderPrep));
    CUDA_CHECK(cudaEventElapsedTime(&m_timings.renderPrepMs, m_evAfterBoids, m_evAfterRenderPrep));
    m_timings.perFrameCopyMs = 0.0f; // Zero-copy via CUDA-GL interop
}