#include "SpatialGridGPU.cuh"

#include "Common/CudaUtils.cuh"

#include <thrust/device_ptr.h>
#include <thrust/sort.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace
{
    constexpr int kBlockSize = 256;

    __device__ inline int ClampInt(int value, int min, int max)
    {
        return (value < min) ? min : ((value > max) ? max : value);
    }

    __device__ inline int ComputeCellIndex(float x, float y, float z, const GridParameters& params)
    {
        int cellX = static_cast<int>(floorf((x - params.minX) / params.cellSize));
        int cellY = static_cast<int>(floorf((y - params.minY) / params.cellSize));
        int cellZ = static_cast<int>(floorf((z - params.minZ) / params.cellSize));

        cellX = ClampInt(cellX, 0, params.gridSize - 1);
        cellY = ClampInt(cellY, 0, params.gridSize - 1);
        cellZ = ClampInt(cellZ, 0, params.gridSize - 1);

        return cellX + params.gridSize * (cellY + params.gridSize * cellZ);
    }

    // 1. Calculate cell indices for each fish
    __global__ void ComputeCellAndFishIndicesKernel(
        const float* posX, const float* posY, const float* posZ,
        int fishCount, GridParameters params,
        int* cellIndices, int* fishIndices)
    {
        int idx = blockIdx.x * blockDim.x + threadIdx.x;
        if (idx >= fishCount) return;

        cellIndices[idx] = ComputeCellIndex(posX[idx], posY[idx], posZ[idx], params);
        fishIndices[idx] = idx;
    }

    // 3. Reorder fish data and set [cellStart, cellEnd)
    __global__ void ReorderAndFindBoundsKernel(
        const FishDataView src, FishDataView dst,
        const int* sortedCellIndices,
        const int* sortedFishIndices,
        int* cellStart, int* cellEnd,
        int fishCount)
    {
        int idx = blockIdx.x * blockDim.x + threadIdx.x;
        if (idx >= fishCount) return;

        int cell = sortedCellIndices[idx];
        int originalIdx = sortedFishIndices[idx];

        dst.posX[idx] = src.posX[originalIdx];
        dst.posY[idx] = src.posY[originalIdx];
        dst.posZ[idx] = src.posZ[originalIdx];

        dst.velX[idx] = src.velX[originalIdx];
        dst.velY[idx] = src.velY[originalIdx];
        dst.velZ[idx] = src.velZ[originalIdx];

        dst.type[idx] = src.type[originalIdx];

        // Detect cell boundaries
        if (idx == 0)
        {
            cellStart[cell] = 0;
        }
        else
        {
            int prevCell = sortedCellIndices[idx - 1];
            if (cell != prevCell)
            {
                cellStart[cell] = idx;
                cellEnd[prevCell] = idx;
            }
        }

        if (idx == fishCount - 1)
        {
            cellEnd[cell] = fishCount;
        }
    }
}

SpatialGridGPU::~SpatialGridGPU()
{
    Free();
}

void SpatialGridGPU::Build(
    const DeviceFishData& fish,
    DeviceFishData& sortedFish,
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

    const int fishCount = static_cast<int>(fish.count);
    EnsureFishCapacity(fish.count);
    EnsureCellCapacity(m_gridParams.totalCells);

    if (sortedFish.count != fish.count)
        sortedFish.Allocate(fish.count);

    // 0. Mark all cells as empty (-1)
    const size_t cellBytes = static_cast<size_t>(m_gridParams.totalCells) * sizeof(int);
    CUDA_CHECK(cudaMemset(m_cellStart, 0xFF, cellBytes));

    if (fishCount <= 0) return;

    const int numBlocks = (fishCount + kBlockSize - 1) / kBlockSize;

    // 1. Calculate cell indices for each fish
    ComputeCellAndFishIndicesKernel<<<numBlocks, kBlockSize>>>(
        fish.posX, fish.posY, fish.posZ, 
        fishCount, m_gridParams,
        m_sortedCellIndices, m_sortedFishIndices
    );
    CUDA_CHECK(cudaGetLastError());

    // 2. Sort fish indices by their cell index
    thrust::device_ptr<int> keysBegin(m_sortedCellIndices);
    thrust::device_ptr<int> keysEnd(m_sortedCellIndices + fishCount);
    thrust::device_ptr<int> valsBegin(m_sortedFishIndices);

    thrust::sort_by_key(keysBegin, keysEnd, valsBegin);

    // 3. Reorder fish data
    ReorderAndFindBoundsKernel<<<numBlocks, kBlockSize>>>(
        fish.GetView(),
        sortedFish.GetView(),
        m_sortedCellIndices,
        m_sortedFishIndices,
        m_cellStart, m_cellEnd,
        fishCount
    );
    CUDA_CHECK(cudaGetLastError());
}

void SpatialGridGPU::Free()
{
    if (m_sortedCellIndices) cudaFree(m_sortedCellIndices);
    if (m_sortedFishIndices) cudaFree(m_sortedFishIndices);
    if (m_cellStart) cudaFree(m_cellStart);
    if (m_cellEnd) cudaFree(m_cellEnd);

    m_sortedCellIndices = nullptr;
    m_sortedFishIndices = nullptr;
    m_cellStart = nullptr;
    m_cellEnd = nullptr;

    m_fishCapacity = 0;
    m_cellCapacity = 0;
}

void SpatialGridGPU::EnsureFishCapacity(size_t fishCount)
{
    if (fishCount <= m_fishCapacity) return;

    if (m_sortedCellIndices) cudaFree(m_sortedCellIndices);
    if (m_sortedFishIndices) cudaFree(m_sortedFishIndices);

    m_fishCapacity = fishCount;
    const size_t bytes = m_fishCapacity * sizeof(int);

    CUDA_CHECK(cudaMalloc(&m_sortedCellIndices, bytes));
    CUDA_CHECK(cudaMalloc(&m_sortedFishIndices, bytes));
}

void SpatialGridGPU::EnsureCellCapacity(size_t cellCount)
{
    if (cellCount <= m_cellCapacity) return;

    if (m_cellStart) cudaFree(m_cellStart);
    if (m_cellEnd) cudaFree(m_cellEnd);

    m_cellCapacity = cellCount;
    const size_t cellBytes = m_cellCapacity * sizeof(int);

    CUDA_CHECK(cudaMalloc(&m_cellStart, cellBytes));
    CUDA_CHECK(cudaMalloc(&m_cellEnd, cellBytes));
}