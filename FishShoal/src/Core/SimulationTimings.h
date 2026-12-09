#pragma once

struct SimulationTimings
{
    float dataGenerationMs = 0.0f;
    float initialHostToDeviceMs = 0.0f;

    float gridBuildMs = 0.0f;       // Spatial grid build
    float boidsStepMs = 0.0f;       // Boid updates
    float renderPrepMs = 0.0f;      // Interop kernel or CPU RenderFish build
    float perFrameCopyMs = 0.0f;    // OpenGL upload

    float TotalSimMs() const
    {
        return gridBuildMs + boidsStepMs + renderPrepMs + perFrameCopyMs;
    }
};