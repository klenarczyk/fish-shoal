#include "Application.h"

#include "Core/MouseRay.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <stdexcept>

Application::Application(const ApplicationConfig& config)
    : m_config(config), 
    m_simulation(m_config.fishCount, CreateDefaultParameters(m_config.fishCount), m_config.useCuda)
{
    InitGLFW();
    InitWindow();
    InitOpenGL();

    if (!m_renderer.Initialize(m_config.windowWidth, m_config.windowHeight, m_config.useCuda, m_config.fishCount))
    {
        throw std::runtime_error("Failed to initialize the renderer.");
    }

    // Input callbacks must be bound before ImGui so ImGui can chain into them
    m_input.Initialize(m_window, *this, m_renderer, m_gui);
    m_gui.Initialize(m_window);
}

Application::~Application()
{
    m_gui.Shutdown();
    m_renderer.Shutdown();

    if (m_window)
        glfwDestroyWindow(m_window);

    glfwTerminate();
}

void Application::Run()
{
    m_lastFrameTime = static_cast<float>(glfwGetTime());

    while (!glfwWindowShouldClose(m_window) && m_running)
    {
        float currentTime = static_cast<float>(glfwGetTime());
        float deltaTime = currentTime - m_lastFrameTime;
        m_lastFrameTime = currentTime;

        // FPS counter
        m_fps = (deltaTime > 0.0f) ? (1.0f / deltaTime) : 0.0f;

        // Clamp to prevent large simulation jumps after stalls
        if (deltaTime > 0.1f) deltaTime = 0.1f;

        Update(deltaTime);
        Render();

        glfwPollEvents();
    }
}

void Application::OnResize(int width, int height)
{
    m_config.windowWidth = width;
    m_config.windowHeight = height;
    m_renderer.SetViewportSize(width, height);
}

void Application::InitGLFW()
{
    if (!glfwInit()) 
        throw std::runtime_error("Failed to initialize GLFW.");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
}

void Application::InitWindow()
{
    m_window = glfwCreateWindow(
        m_config.windowWidth,
        m_config.windowHeight,
        m_config.windowTitle.c_str(),
        nullptr, nullptr
    );

    if (!m_window)
    {
        glfwTerminate();
        throw std::runtime_error("Failed to create a GLFW window.");
    }

    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(0); // Disable VSync
}

void Application::InitOpenGL()
{
    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK)
        throw std::runtime_error("Failed to initialize GLEW.");

    glClearColor(0.025f, 0.025f, 0.025f, 1.0f);
    glEnable(GL_DEPTH_TEST);
}

void Application::Update(float deltaTime)
{
    if (m_isPaused) return;

    if (m_input.IsRepelling())
    {
       MouseRay ray = m_renderer.ScreenToWorldRay(
            static_cast<float>(m_input.GetCursorX()),
            static_cast<float>(m_input.GetCursorY()),
            m_config.windowWidth, m_config.windowHeight
        );

        m_simulation.SetMouseRay(ray, true);
    }
    else
    {
        m_simulation.SetMouseRay({}, false);
    }

    m_simulation.Update(deltaTime);
}

void Application::Render()
{
    glViewport(0, 0, m_config.windowWidth, m_config.windowHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    auto& params = m_simulation.GetParameters();

    // Zero-copy CUDA-OpenGL interop when running on GPU
    if (m_simulation.GetBackend() == SimulationBackend::GPU && m_renderer.GetCudaVboResource())
    {
        m_simulation.PrepareRenderData(m_renderer.GetCudaVboResource());
        m_renderer.RenderInterop(m_config.fishCount);
    }
    else
    {
        m_renderer.Render(m_simulation.GetFishData());

        // Measure render pass
        m_simulation.RecordRenderAndCopyMs(
            m_renderer.GetLastCpuPackMs(),
            m_renderer.GetLastCpuUploadMs()
        );
    }

    // - GUI -

    m_gui.BeginFrame();

    bool resetRequested = false;
    m_gui.Draw(
        m_simulation.GetBackend(),
        m_simulation.GetParameters(),
        m_config.fishCount,
        m_fps,
        m_simulation.GetTimings(),
        m_isPaused,
        resetRequested
    );

    if (resetRequested)
    {
        m_simulation.GetParameters() = CreateDefaultParameters(m_config.fishCount);
    }

    m_gui.EndFrame();

    // -

    glfwSwapBuffers(m_window);
}