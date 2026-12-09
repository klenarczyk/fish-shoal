#include "SpatialGridCPU.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace
{
    inline int ClampInt(int value, int min, int max)
    {
        return (value < min) ? min : ((value > max) ? max : value);
    }

    inline int ComputeCellIndex(float x, float y, float z, const GridParametersCPU& params)
    {
        int cellX = static_cast<int>(std::floor((x - params.minX) / params.cellSize));
        int cellY = static_cast<int>(std::floor((y - params.minY) / params.cellSize));
        int cellZ = static_cast<int>(std::floor((z - params.minZ) / params.cellSize));

        cellX = ClampInt(cellX, 0, params.gridSize - 1);
        cellY = ClampInt(cellY, 0, params.gridSize - 1);
        cellZ = ClampInt(cellZ, 0, params.gridSize - 1);

        return cellX + params.gridSize * (cellY + params.gridSize * cellZ);
    }
}

void SpatialGridCPU::Build(
    const HostFishData& fish,
    HostFishData& sortedFish,
    float worldSize, float cellSize)
{
    if (cellSize <= 0.0f)
        throw std::invalid_argument("Spatial grid cell size must be positive.");

    m_gridParams.minX = -worldSize * 0.5f;
    m_gridParams.minY = -worldSize * 0.5f;
    m_gridParams.minZ = -worldSize * 0.5f;

    m_gridParams.cellSize = cellSize;
    m_gridParams.gridSize = std::max(1, static_cast<int>(std::ceil(worldSize / cellSize)));
    
    m_gridParams.totalCells = m_gridParams.gridSize * m_gridParams.gridSize * m_gridParams.gridSize;

    size_t fishCount = fish.size();
    size_t totalCells = static_cast<size_t>(m_gridParams.totalCells);

    m_fishCellIndices.resize(fishCount);
    m_sortedCellIndices.resize(fishCount);

    m_cellCounts.assign(totalCells, 0);
    m_cellOffsets.resize(totalCells);
    m_cellStart.assign(totalCells, -1);
    m_cellEnd.assign(totalCells, -1);

    if (sortedFish.size() != fishCount)
        sortedFish.resize(fishCount);

    if (fishCount == 0) return;

    // 1. Calculate cell indices for each fish
    for (int i = 0; i < fishCount; i++)
    {
        int cellIdx = ComputeCellIndex(fish.posX[i], fish.posY[i], fish.posZ[i], m_gridParams);
        m_fishCellIndices[i] = cellIdx;
        m_cellCounts[cellIdx]++;
    }

    // 2. [cellStart, cellEnd) bounds
    int offset = 0;
    for (int c = 0; c < totalCells; c++)
    {
        int count = m_cellCounts[c];

        if (count > 0)
        {
            m_cellStart[c] = offset;
            m_cellEnd[c] = offset + count;
        }

        m_cellOffsets[c] = offset;
        offset += count;
    }

    // 3. Scatter fish
    for (int i = 0; i < fishCount; i++)
    {
        int cell = m_fishCellIndices[i];
        int dstIdx = m_cellOffsets[cell]++;

        m_sortedCellIndices[dstIdx] = cell;

        sortedFish.posX[dstIdx] = fish.posX[i];
        sortedFish.posY[dstIdx] = fish.posY[i];
        sortedFish.posZ[dstIdx] = fish.posZ[i];

        sortedFish.velX[dstIdx] = fish.velX[i];
        sortedFish.velY[dstIdx] = fish.velY[i];
        sortedFish.velZ[dstIdx] = fish.velZ[i];

        sortedFish.type[dstIdx] = fish.type[i];
    }
}