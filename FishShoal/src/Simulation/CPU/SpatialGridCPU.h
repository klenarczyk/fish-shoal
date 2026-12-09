#pragma once

#include "Core/HostFishData.h"

#include <cstddef>
#include <vector>

struct GridParametersCPU
{
    float minX = 0.0f;
    float minY = 0.0f;
    float minZ = 0.0f;

    float cellSize = 0.0f;
    int gridSize = 0;

    int totalCells = 0;
};

class SpatialGridCPU
{
public:
    SpatialGridCPU() = default;

    // Rebuilds cell ranges [cellStart, cellEnd) and sorts the fish
    void Build(
        const HostFishData& fish,
        HostFishData& sortedFish,
        float worldSize, float cellSize
    );

    const GridParametersCPU& GetGridParameters() const { return m_gridParams; }
    const std::vector<int>& GetSortedCellIndices() const { return m_sortedCellIndices; }
    const std::vector<int>& GetCellStart() const { return m_cellStart; }
    const std::vector<int>& GetCellEnd() const { return m_cellEnd; }

private:
    GridParametersCPU m_gridParams;

    std::vector<int> m_fishCellIndices;
    std::vector<int> m_sortedCellIndices;

    std::vector<int> m_cellCounts;
    std::vector<int> m_cellOffsets;
    std::vector<int> m_cellStart;   // First sorted index in each cell (-1 if empty)
    std::vector<int> m_cellEnd;     // Exclusive end index in each cell
};