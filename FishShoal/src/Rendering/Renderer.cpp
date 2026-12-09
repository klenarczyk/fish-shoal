#include "Renderer.h"

#include "Core/MouseRay.h"
#include "Data/RenderFish.h"

#include <cuda_gl_interop.h>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

    // 2D triangle oriented along +X
    constexpr float kFishSize = 1.5f;
    constexpr float kFishVertices[] = {
         kFishSize,  0.0f,
        -kFishSize,  kFishSize * 0.67f,
        -kFishSize, -kFishSize * 0.67f
    };

    std::string ReadShaderFile(const char* path)
    {
        std::ifstream file{ path };

        if (!file.is_open())
            throw std::runtime_error(std::string("Could not open shader: ") + path);

        std::stringstream stream;
        stream << file.rdbuf();

        return stream.str();
    }
    
    // Configures RenderFish vertex attributes on the active VAO.
    // Expects the instance VBO to already be bound.
    void ConfigureInstanceAttributes()
    {
        constexpr GLsizei stride = static_cast<GLsizei>(sizeof(RenderFish));

        // Location 1: Position
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(RenderFish, posX)));
        glVertexAttribDivisor(1, 1);

        // Location 2: Velocity
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(RenderFish, velX)));
        glVertexAttribDivisor(2, 1);

        // Location 3: Type Id
        glEnableVertexAttribArray(3);
        glVertexAttribIPointer(3, 1, GL_INT, stride, reinterpret_cast<void*>(offsetof(RenderFish, type)));
        glVertexAttribDivisor(3, 1);
    }
}

Renderer::~Renderer()
{
    Shutdown();
}

bool Renderer::Initialize(int viewportWidth, int viewportHeight, bool enableInterop, size_t fishCount)
{
    SetViewportSize(viewportWidth, viewportHeight);

    m_shaderProgram = CreateShaderProgram();
    if (!m_shaderProgram) return false;

    m_viewLocation = glGetUniformLocation(m_shaderProgram, "uView");
    m_projLocation = glGetUniformLocation(m_shaderProgram, "uProjection");

    // Upload the triangle mesh once
    glGenBuffers(1, &m_meshVbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_meshVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(kFishVertices), kFishVertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    InitCpuBuffers(fishCount);
    
    if (enableInterop)
        InitInteropBuffer(fishCount);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    return true;
}

void Renderer::Shutdown()
{
    ShutdownInteropBuffer();

    if (m_cpuInstanceVbo)
    {
        glDeleteBuffers(1, &m_cpuInstanceVbo);
        m_cpuInstanceVbo = 0;
    }

    if (m_cpuVao)
    {
        glDeleteVertexArrays(1, &m_cpuVao);
        m_cpuVao = 0;
    }

    if (m_meshVbo)
    {
        glDeleteBuffers(1, &m_meshVbo);
        m_meshVbo = 0;
    }

    if (m_shaderProgram)
    {
        glDeleteProgram(m_shaderProgram);
        m_shaderProgram = 0;
    }

    m_cpuCapacity = 0;
}

void Renderer::SetViewportSize(int width, int height)
{
    m_viewportWidth = width;
    m_viewportHeight = height;

    m_camera.SetAspectRatio(
        static_cast<float>(m_viewportWidth) / static_cast<float>(std::max(1, m_viewportHeight))
    );
}

void Renderer::RotateCamera(float deltaYawDeg, float deltaPitchDeg)
{
    m_camera.Rotate(deltaYawDeg, deltaPitchDeg);
}

void Renderer::ZoomCamera(float deltaDistance)
{
    m_camera.Zoom(deltaDistance);
}

MouseRay Renderer::ScreenToWorldRay(float x, float y, int width, int height) const
{
    return m_camera.ScreenToWorldRay(x, y, width, height);
}

void Renderer::Render(const HostFishData& fish)
{
    if (fish.size() == 0) return;

    UploadCpuInstances(fish);

    glUseProgram(m_shaderProgram);
    BindCameraUniforms();

    glBindVertexArray(m_cpuVao);
    glDrawArraysInstanced(GL_TRIANGLES, 0, 3, static_cast<GLsizei>(fish.size()));

    glBindVertexArray(0);
    glUseProgram(0);
}

void Renderer::RenderInterop(size_t fishCount)
{
    if (fishCount == 0 || !m_interopVao) return;

    glUseProgram(m_shaderProgram);
    BindCameraUniforms();

    glBindVertexArray(m_interopVao);
    glDrawArraysInstanced(GL_TRIANGLES, 0, 3, static_cast<GLsizei>(fishCount));

    glBindVertexArray(0);
    glUseProgram(0);
}

// - Helpers -

GLuint Renderer::CompileShader(GLenum shaderType, const char* source)
{
    const GLuint shader = glCreateShader(shaderType);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char log[1024]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "Shader compilation error:\n" << log << '\n';

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

GLuint Renderer::CreateShaderProgram()
{
    const std::string vertexSource = ReadShaderFile("assets/Shaders/fish.vert");
    const std::string fragmentSource = ReadShaderFile("assets/Shaders/fish.frag");

    const GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, vertexSource.c_str());
    const GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentSource.c_str());

    if (!vertexShader || !fragmentShader)
    {
        if (vertexShader) glDeleteShader(vertexShader);
        if (fragmentShader) glDeleteShader(fragmentShader);

        return 0;
    }

    const GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    GLint success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    // Shaders aren't needed once linked
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    if (!success)
    {
        char log[1024]{};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::cerr << "Shader linking error:\n" << log << '\n';

        glDeleteProgram(program);
        return 0;
    }

    return program;
}

void Renderer::InitCpuBuffers(size_t fishCount)
{
    glGenVertexArrays(1, &m_cpuVao);
    glBindVertexArray(m_cpuVao);

    // Location 0: Base triangle geometry
    glBindBuffer(GL_ARRAY_BUFFER, m_meshVbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);

    // VBO updated from HostFishData each frame
    glGenBuffers(1, &m_cpuInstanceVbo);
    if (fishCount > 0) 
        EnsureCpuCapacity(fishCount);

    glBindBuffer(GL_ARRAY_BUFFER, m_cpuInstanceVbo);
    ConfigureInstanceAttributes();

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Renderer::EnsureCpuCapacity(size_t count)
{
    if (count <= m_cpuCapacity) return;

    m_cpuCapacity = count;
    m_cpuInstances.resize(count);

    glBindBuffer(GL_ARRAY_BUFFER, m_cpuInstanceVbo);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(m_cpuCapacity * sizeof(RenderFish)),
        nullptr,
        GL_DYNAMIC_DRAW
    );
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Renderer::UploadCpuInstances(const HostFishData& fish)
{
    // Measure render pass
    using Clock = std::chrono::high_resolution_clock;

    size_t fishCount = fish.size();
    EnsureCpuCapacity(fishCount);

    // Pack (+ Measure) SOA (HostFishData) into AOS (RenderFish)
    auto t0 = Clock::now();
    for (size_t i = 0; i < fishCount; i++)
    {
        m_cpuInstances[i] = {
            fish.posX[i], fish.posY[i], fish.posZ[i],
            fish.velX[i], fish.velY[i], fish.velZ[i],
            fish.type[i]
        };
    }
    auto t1 = Clock::now();
    
    // Measure upload to GPU
    glBindBuffer(GL_ARRAY_BUFFER, m_cpuInstanceVbo);
    glBufferSubData(
        GL_ARRAY_BUFFER,
        0,
        static_cast<GLsizeiptr>(fishCount * sizeof(RenderFish)),
        m_cpuInstances.data()
    );
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    auto t2 = Clock::now();

    m_lastCpuPackMs = std::chrono::duration<float, std::milli>(t1 - t0).count();
    m_lastCpuUploadMs = std::chrono::duration<float, std::milli>(t2 - t1).count();
}

void Renderer::InitInteropBuffer(size_t fishCount)
{
    ShutdownInteropBuffer();
    if (fishCount == 0) return;

    m_interopCapacity = fishCount;

    glGenVertexArrays(1, &m_interopVao);
    glBindVertexArray(m_interopVao);

    // Location 0: Base triangle geometry
    glBindBuffer(GL_ARRAY_BUFFER, m_meshVbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);

    // VBO populated by CUDA each frame
    glGenBuffers(1, &m_interopVbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_interopVbo);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(m_interopCapacity * sizeof(RenderFish)),
        nullptr,
        GL_DYNAMIC_DRAW
    );

    ConfigureInstanceAttributes();

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Expose VBO to CUDA so kernels can write without CPU round-trips.
    const cudaError_t err = cudaGraphicsGLRegisterBuffer(
        &m_cudaVboResource,
        m_interopVbo,
        cudaGraphicsRegisterFlagsWriteDiscard
    );

    if (err != cudaSuccess)
    {
        std::cerr << "cudaGraphicsGLRegisterBuffer failed: " << cudaGetErrorString(err) << '\n';
        m_cudaVboResource = nullptr;
    }
}

void Renderer::ShutdownInteropBuffer()
{
    if (m_cudaVboResource)
    {
        cudaGraphicsUnregisterResource(m_cudaVboResource);
        m_cudaVboResource = nullptr;
    }

    if (m_interopVbo)
    {
        glDeleteBuffers(1, &m_interopVbo);
        m_interopVbo = 0;
    }

    if (m_interopVao)
    {
        glDeleteVertexArrays(1, &m_interopVao);
        m_interopVao = 0;
    }

    m_interopCapacity = 0;
}

void Renderer::BindCameraUniforms() const
{
    const glm::mat4 view = m_camera.GetViewMatrix();
    const glm::mat4 proj = m_camera.GetProjectionMatrix();

    if (m_viewLocation != -1)
        glUniformMatrix4fv(m_viewLocation, 1, GL_FALSE, glm::value_ptr(view));

    if (m_projLocation != -1)
        glUniformMatrix4fv(m_projLocation, 1, GL_FALSE, glm::value_ptr(proj));
}