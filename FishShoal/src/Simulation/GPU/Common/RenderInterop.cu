#include "RenderInterop.cuh"

#include "CudaUtils.cuh"
#include "Rendering/Data/RenderFish.h"

#include <cuda_runtime.h>

#include <stdexcept>

namespace {

    constexpr int kBlockSize = 256;

    // Converts SoA (DeviceFishData) into AoS (RenderFish) directly inside the mapped OpenGL VBO.
    __global__ void PrepareRenderDataKernel(
        const float* posX, const float* posY, const float* posZ,
        const float* velX, const float* velY, const float* velZ,
        const int* type,
        RenderFish* outBuffer, int fishCount)
    {
        int idx = blockIdx.x * blockDim.x + threadIdx.x;
        if (idx >= fishCount) return;

        outBuffer[idx] = RenderFish{
            posX[idx], posY[idx], posZ[idx],
            velX[idx], velY[idx], velZ[idx],
            type[idx]
        };
    }

}

void LaunchPrepareRenderData(
    const DeviceFishData& fish,
    cudaGraphicsResource* vboResource)
{
    if (!vboResource || fish.count == 0) return;

    CUDA_CHECK(cudaGraphicsMapResources(1, &vboResource));

    void* devPtr = nullptr;
    size_t mappedBytes = 0;
    CUDA_CHECK(cudaGraphicsResourceGetMappedPointer(&devPtr, &mappedBytes, vboResource));
    
    size_t requiredBytes = fish.count * sizeof(RenderFish);
    if (mappedBytes < requiredBytes)
    {
        CUDA_CHECK(cudaGraphicsUnmapResources(1, &vboResource));
        throw std::runtime_error("LaunchPrepareRenderData: mapped VBO is smaller than fish count.");
    }

    const int fishCount = static_cast<int>(fish.count);
    const int blocks = (fishCount + kBlockSize - 1) / kBlockSize;

    PrepareRenderDataKernel<<<blocks, kBlockSize>>>(
        fish.posX, fish.posY, fish.posZ,
        fish.velX, fish.velY, fish.velZ,
        fish.type,
        static_cast<RenderFish*>(devPtr), fishCount
    );
    CUDA_CHECK(cudaGetLastError());

    CUDA_CHECK(cudaGraphicsUnmapResources(1, &vboResource));
}