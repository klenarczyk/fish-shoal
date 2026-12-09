#include "BoidsCPU.h"

#include <algorithm>
#include "chrono"
#include <cmath>

namespace
{
    constexpr float kMaxAccel = 10.0f;

    struct Vec3
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
    };

    inline Vec3 operator+(const Vec3& a, const Vec3& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
    inline Vec3 operator-(const Vec3& a, const Vec3& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
    inline Vec3 operator*(const Vec3& a, float s) { return { a.x * s, a.y * s, a.z * s }; }
    inline Vec3 operator/(const Vec3& a, float s) { return { a.x / s, a.y / s, a.z / s }; }

    inline float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
    inline float LengthSq(const Vec3& a) { return Dot(a, a); }

    inline int ClampInt(int value, int min, int max)
    {
        return (value < min) ? min : ((value > max) ? max : value);
    }

    inline Vec3 ClampLength(const Vec3& v, float maxLen)
    {
        if (maxLen <= 0.0f) return {};

        float sq = LengthSq(v);

        if (sq > maxLen * maxLen && sq > 0.0f)
        {
            return v * (maxLen / std::sqrt(sq));
        }

        return v;
    }

    inline Vec3 LimitSpeed(const Vec3& v, float minSpeed, float maxSpeed)
    {
        float sq = LengthSq(v);

        if (sq <= 1e-12f)
        {
            return { minSpeed, 0.0f, 0.0f };
        }

        if (maxSpeed > 0.0f && sq > maxSpeed * maxSpeed)
        {
            return v * (maxSpeed / std::sqrt(sq));
        }

        if (minSpeed > 0.0f && sq < minSpeed * minSpeed)
        {
            return v * (minSpeed / std::sqrt(sq));
        }

        return v;
    }
}

BoidsCPU::BoidsCPU(std::size_t fishCount)
    : m_fishCount{ fishCount },
    m_fishBuffer{ fishCount },
    m_sortedBuffer{ fishCount }
{}

void BoidsCPU::SetInitialData(const HostFishData& hostData)
{
    m_fishCount = hostData.size();
    m_fishBuffer = hostData;

    if (m_sortedBuffer.size() != m_fishCount)
    {
        m_sortedBuffer.resize(m_fishCount);
    }
}

void BoidsCPU::Update(
    float deltaTime,
    const SimulationParameters& params,
    const MouseRay& mouseRay,
    bool mouseActive)
{
    const int fishCount = static_cast<int>(m_fishCount);
    if (fishCount <= 0 || deltaTime <= 0.0f) return;

    deltaTime *= params.simulationSpeed;

    // Benchmark setup
    using Clock = std::chrono::high_resolution_clock;
    auto elapsedMs = [](Clock::time_point start, Clock::time_point end) -> float
        {
            return std::chrono::duration<float, std::milli>(end - start).count();
        };

    // 1. Rebuild spatial grid
    float maxPerception = 1.0f;
    for (int t = 0; t < FISH_TYPE_COUNT; t++)
    {
        maxPerception = std::max(maxPerception, params.fishTypes[t].perceptionRadius);
    }

    float cellSize = std::max(1.0f, maxPerception);

    // Measure spatial grid build time
    const auto t0 = Clock::now();
    m_spatialGrid.Build(m_fishBuffer, m_sortedBuffer, params.worldSize, cellSize);
    const auto t1 = Clock::now();

    const GridParametersCPU& gridParams = m_spatialGrid.GetGridParameters();
    auto& sortedCellIndices = m_spatialGrid.GetSortedCellIndices();
    auto& cellStart = m_spatialGrid.GetCellStart();
    auto& cellEnd = m_spatialGrid.GetCellEnd();

    Vec3 rayOrigin{ mouseRay.originX, mouseRay.originY, mouseRay.originZ };
    Vec3 rayDir{ mouseRay.dirX, mouseRay.dirY, mouseRay.dirZ };

    // 2. Evaluate forces
    for (int idx = 0; idx < fishCount; idx++)
    {
        Vec3 pos{ m_sortedBuffer.posX[idx], m_sortedBuffer.posY[idx], m_sortedBuffer.posZ[idx] };
        Vec3 vel{ m_sortedBuffer.velX[idx], m_sortedBuffer.velY[idx], m_sortedBuffer.velZ[idx] };

        int type = ClampInt(m_sortedBuffer.type[idx], 0, FISH_TYPE_COUNT - 1);
        const FishParameters& fishParams = params.fishTypes[type];

        float percR = fishParams.perceptionRadius;
        float percRSq = percR * percR;
        float sepRSq = fishParams.separationRadius * fishParams.separationRadius;

        int cellIdx = sortedCellIndices[idx];
        int cx = cellIdx % gridParams.gridSize;
        int rem = cellIdx / gridParams.gridSize;
        int cy = rem % gridParams.gridSize;
        int cz = rem / gridParams.gridSize;

        Vec3 sepSum{ 0.0f, 0.0f, 0.0f };
        int sepCount = 0;

        Vec3 aliVelSum{ 0.0f, 0.0f, 0.0f };
        Vec3 cohPosSum{ 0.0f, 0.0f, 0.0f };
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

                        Vec3 otherPos{ m_sortedBuffer.posX[k], m_sortedBuffer.posY[k], m_sortedBuffer.posZ[k] };
                        Vec3 diff = otherPos - pos;
                        float distSq = LengthSq(diff);

                        if (distSq < percRSq && distSq > 1e-12f)
                        {
                            // Separation applies across all species
                            if (distSq < sepRSq)
                            {
                                float dist = std::sqrt(distSq);
                                if (dist < fishParams.separationRadius)
                                {
                                    float strength = (fishParams.separationRadius - dist) / fishParams.separationRadius;
                                    Vec3 away = (pos - otherPos) / dist;

                                    sepSum = sepSum + away * strength;
                                    sepCount++;
                                }
                            }

                            // Alignment and cohesion apply only to the same species
                            if (m_sortedBuffer.type[k] == type)
                            {
                                Vec3 otherVel{ m_sortedBuffer.velX[k], m_sortedBuffer.velY[k], m_sortedBuffer.velZ[k] };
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

        Vec3 separation{ 0.0f, 0.0f, 0.0f };
        if (sepCount > 0)
        {
            separation = sepSum / static_cast<float>(sepCount);
        }

        Vec3 alignment{ 0.0f, 0.0f, 0.0f };
        Vec3 cohesion{ 0.0f, 0.0f, 0.0f };
        if (sameTypeCount > 0)
        {
            float invCount = 1.0f / static_cast<float>(sameTypeCount);
            alignment = aliVelSum * invCount - vel;
            cohesion = cohPosSum * invCount - pos;
        }

        // - Soft Boundary Force -

        Vec3 boundary{ 0.0f, 0.0f, 0.0f };
        float halfSize = params.worldSize * 0.5f;
        float margin = params.boundaryMargin;
        
        if (pos.x < -halfSize + margin) boundary.x += (-halfSize + margin) - pos.x;
        if (pos.x > halfSize - margin) boundary.x += (halfSize - margin) - pos.x;

        if (pos.y < -halfSize + margin) boundary.y += (-halfSize + margin) - pos.y;
        if (pos.y > halfSize - margin) boundary.y += (halfSize - margin) - pos.y;

        if (pos.z < -halfSize + margin) boundary.z += (-halfSize + margin) - pos.z;
        if (pos.z > halfSize - margin) boundary.z += (halfSize - margin) - pos.z;

        // - Mouse Ray Repulsion -

        Vec3 mouseForce{ 0.0f, 0.0f, 0.0f };
        if (mouseActive)
        {
            Vec3 originToFish = pos - rayOrigin;
            float t = Dot(originToFish, rayDir);

            if (t > 0.0f) // Ignore fish behind the camera
            {
                Vec3 closestPoint = rayOrigin + rayDir * t;
                Vec3 awayFromRay = pos - closestPoint;
                float distSq = LengthSq(awayFromRay);
                float mRadius = params.mouseRadius;

                if (distSq < mRadius * mRadius && distSq > 1e-12f)
                {
                    float dist = std::sqrt(distSq);
                    float falloff = (mRadius - dist) / mRadius;
                    mouseForce = (awayFromRay / dist) * falloff;
                }
            }
        }

        // - Final Acceleration -

        Vec3 accel =
            separation * fishParams.separationWeight +
            alignment * fishParams.alignmentWeight +
            cohesion * fishParams.cohesionWeight +
            boundary * params.boundaryWeight +
            mouseForce * params.mouseWeight;

        float maxAccel = kMaxAccel * fishParams.forceMultiplier;
        accel = ClampLength(accel, maxAccel);

        Vec3 newVel = vel + accel * deltaTime;
        newVel = LimitSpeed(newVel * fishParams.speedMultiplier, fishParams.minSpeed, fishParams.maxSpeed);

        Vec3 newPos = pos + newVel * deltaTime;

        m_fishBuffer.posX[idx] = newPos.x;
        m_fishBuffer.posY[idx] = newPos.y;
        m_fishBuffer.posZ[idx] = newPos.z;

        m_fishBuffer.velX[idx] = newVel.x;
        m_fishBuffer.velY[idx] = newVel.y;
        m_fishBuffer.velZ[idx] = newVel.z;

        m_fishBuffer.type[idx] = type;
    }

    auto t2 = Clock::now();

    m_timings.initialHostToDeviceMs = 0.0f;
    m_timings.gridBuildMs = elapsedMs(t0, t1);
    m_timings.boidsStepMs = elapsedMs(t1, t2);
}