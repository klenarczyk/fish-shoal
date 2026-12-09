#pragma once

#include "Common/DeviceFishData.cuh"

#include <cuda_runtime.h>

struct GridParameters
{
    float minX = 0.0f;
    float minY = 0.0f;
    float minZ = 0.0f;

    float cellSize = 0.0f;
    int gridSize = 0;

    int totalCells = 0;
};

class SpatialGridGPU
{
public:
    SpatialGridGPU() = default;
    ~SpatialGridGPU();

    SpatialGridGPU(const SpatialGridGPU&) = delete;
    SpatialGridGPU& operator=(const SpatialGridGPU&) = delete;

    // Rebuilds cell ranges [cellStart, cellEnd) and sorts the fish
    void Build(
        const DeviceFishData& fish,
        DeviceFishData& sortedFish,
        float worldSize, float cellSize
    );

    void Free();

    const GridParameters& GetGridParameters() const { return m_gridParams; }
    const int* GetSortedCellIndices() const { return m_sortedCellIndices; }
    const int* GetCellStart() const { return m_cellStart; }
    const int* GetCellEnd() const { return m_cellEnd; }

private:
    void EnsureFishCapacity(size_t fishCount);
    void EnsureCellCapacity(size_t cellCount);

private:
    GridParameters m_gridParams;

    size_t m_fishCapacity = 0;
    size_t m_cellCapacity = 0;

    int* m_sortedCellIndices = nullptr; // Per-fish cell keys
    int* m_sortedFishIndices = nullptr; // Permutation mapping sorted slot -> original fish index
    int* m_cellStart = nullptr;         // First sorted index in each cell (-1 if empty)
    int* m_cellEnd = nullptr;           // Exclusive end index in each cell
};