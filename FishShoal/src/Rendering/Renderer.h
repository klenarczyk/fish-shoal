#pragma once

#include "Core/HostFishData.h"
#include "Data/RenderFish.h"
#include "Scene/Camera.h"

#include <cuda_runtime.h>
#include <GL/glew.h>

#include <vector>

class Renderer
{
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool Initialize(int viewportWidth, int viewportHeight, bool enableInterop, size_t fishCount = 0);
    void Shutdown();

    void SetViewportSize(int width, int height);

    void RotateCamera(float deltaYawDeg, float deltaPitchDeg);
    void ZoomCamera(float deltaDistance);
    MouseRay ScreenToWorldRay(float x, float y, int width, int height) const;

    void Render(const HostFishData& fish);  // CPU path: packs HostFishData into VBO before drawing
    void RenderInterop(size_t fishCount);   // GPU path: VBO is populated via CUDA before calling

    cudaGraphicsResource* GetCudaVboResource() const { return m_cudaVboResource; }
    float GetLastCpuPackMs() const { return m_lastCpuPackMs; }
    float GetLastCpuUploadMs() const { return m_lastCpuUploadMs; }

private:
    GLuint CompileShader(GLenum shaderType, const char* source);
    GLuint CreateShaderProgram();

    void InitCpuBuffers(size_t fishCount);
    void EnsureCpuCapacity(size_t count);
    void UploadCpuInstances(const HostFishData& fish);

    void InitInteropBuffer(size_t fishCount);
    void ShutdownInteropBuffer();

    void BindCameraUniforms() const;

private:
    Camera m_camera;

    GLuint m_shaderProgram = 0;
    GLuint m_meshVbo = 0;

    // CPU rendering resources
    GLuint m_cpuVao = 0;
    GLuint m_cpuInstanceVbo = 0;
    size_t m_cpuCapacity = 0;
    std::vector<RenderFish> m_cpuInstances;

    // CUDA-OpenGL zero-copy interop resources
    GLuint m_interopVao = 0;
    GLuint m_interopVbo = 0;
    size_t m_interopCapacity = 0;
    cudaGraphicsResource* m_cudaVboResource = nullptr;

    GLint m_viewLocation = -1;
    GLint m_projLocation = -1;

    int m_viewportWidth = 1280;
    int m_viewportHeight = 720;

    // Benchmarks
    float m_lastCpuPackMs = 0.0f;
    float m_lastCpuUploadMs = 0.0f;
};