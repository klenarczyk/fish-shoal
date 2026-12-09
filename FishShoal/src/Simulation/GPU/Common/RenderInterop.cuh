#pragma once

#include "DeviceFishData.cuh"

#include <cuda_runtime.h>

void LaunchPrepareRenderData(
    const DeviceFishData& fish,
    cudaGraphicsResource* vboResource
);