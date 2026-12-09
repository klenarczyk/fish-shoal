#include "GuiOverlay.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <iostream>

GuiOverlay::~GuiOverlay()
{
    Shutdown();
}

void GuiOverlay::Initialize(GLFWwindow* window)
{
    if (m_initialized) return;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    // Chains into GLFW callbacks registered by the InputController
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    m_initialized = true;
}

void GuiOverlay::Shutdown()
{
    if (!m_initialized) return;

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    m_initialized = false;
    m_frameStarted = false;
}

void GuiOverlay::BeginFrame()
{
    if (!m_initialized || !m_isVisible || m_frameStarted) return;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    m_frameStarted = true;
}

void GuiOverlay::Draw(
    SimulationBackend backend,
    SimulationParameters& params,
    std::size_t fishCount,
    float fps,
    const SimulationTimings& timings,
    bool& isPaused,
    bool& resetRequested)
{
    if (!m_frameStarted) return;

    ImGui::SetNextWindowPos(ImVec2(15.0f, 15.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(340.0f, 520.0f), ImGuiCond_FirstUseEver);

    if (!ImGui::Begin("Simulation Controls (F1 to Hide)"))
    {
        ImGui::End();
        return;
    }

    // - Stats & Playback -

    ImGui::Text("Fish Count: %zu | FPS: %.1f (%.2f ms)",
        fishCount, fps, fps > 0.0f ? 1000.0f / fps : 0.0f
    );

    if (ImGui::Button(isPaused ? "Resume (Space)" : "Pause (Space)", ImVec2(145.0f, 0.0f)))
    {
        isPaused = !isPaused;
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset Defaults", ImVec2(145.0f, 0.0f)))
    {
        resetRequested = true;
    }

    // - Performance & Timings -

    m_gridMs = timings.gridBuildMs;
    m_boidsMs = timings.boidsStepMs;
    m_renderPrepMs = timings.renderPrepMs;
    m_copyMs = timings.perFrameCopyMs;

    if (ImGui::CollapsingHeader("Performance", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::TextDisabled("Setup");
        ImGui::BulletText("Data Generation:   %.3f ms", timings.dataGenerationMs);
        ImGui::BulletText("Initial H2D Copy:  %.3f ms", timings.initialHostToDeviceMs);

        ImGui::Spacing();
        ImGui::TextDisabled("Per-Frame");
        ImGui::BulletText("Spatial Grid Sort: %.3f ms", m_gridMs);
        ImGui::BulletText("Boids Steering:    %.3f ms", m_boidsMs);
        ImGui::BulletText("Render Prep:       %.3f ms", m_renderPrepMs);
        ImGui::BulletText("CPU-GPU Copy:      %.3f ms", m_copyMs);

        const float totalMs = m_gridMs + m_boidsMs + m_renderPrepMs + m_copyMs;
        ImGui::Separator();
        ImGui::Text("Total Sim + Upload: %.3f ms", totalMs);

        if (ImGui::Button("Print Benchmark Snapshot", ImVec2(-1.0f, 0.0f)))
        {
            std::cout
                << "\n=== Benchmark Snapshot ("
                << (backend == SimulationBackend::GPU ? "GPU" : "CPU")
                << ", N=" << fishCount << ") ===\n"
                << "Data Generation:    " << timings.dataGenerationMs << " ms\n"
                << "Initial H2D Copy:   " << timings.initialHostToDeviceMs << " ms\n"
                << "Spatial Grid Build: " << m_gridMs << " ms\n"
                << "Boids Steering:     " << m_boidsMs << " ms\n"
                << "Render Prep:        " << m_renderPrepMs << " ms\n"
                << "Per-Frame Copy:     " << m_copyMs << " ms\n"
                << "Total Sim Step:     " << totalMs << " ms\n"
                << "FPS:                " << fps << "\n"
                << "=========================================\n";
        }
    }

    ImGui::Separator();

    // - Environment & Mouse -

    if (ImGui::CollapsingHeader("Environment & Mouse", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::SliderFloat("Simulation Speed", &params.simulationSpeed, 0.1f, 3.0f, "%.2fx");

        ImGui::Spacing();
        ImGui::SliderFloat("Tank Size", &params.worldSize, 150.0f, 1000.0f, "%.0f");
        ImGui::SliderFloat("Boundary Margin", &params.boundaryMargin, 5.0f, 100.0f, "%.1f");
        ImGui::SliderFloat("Boundary Weight", &params.boundaryWeight, 0.0f, 50.0f, "%.1f");

        ImGui::Spacing();
        ImGui::SliderFloat("Mouse Radius", &params.mouseRadius, 10.0f, 200.0f, "%.1f");
        ImGui::SliderFloat("Mouse Weight", &params.mouseWeight, 0.0f, 300.0f, "%.0f");
    }

    ImGui::Separator();

    // - Fish Type Parameters -

    for (int t = 0; t < FISH_TYPE_COUNT; t++)
    {
        ImGui::PushID(t);
        const char* label = GetFishTypeName(static_cast<FishType>(t));

        if (ImGui::CollapsingHeader(label))
        {
            FishParameters& fishParams = params.fishTypes[t];

            ImGui::SliderFloat("Separation Weight", &fishParams.separationWeight, 0.0f, 600.0f, "%.1f");
            ImGui::SliderFloat("Alignment Weight", &fishParams.alignmentWeight, 0.0f, 20.0f, "%.1f");
            ImGui::SliderFloat("Cohesion Weight", &fishParams.cohesionWeight, 0.0f, 1.0f, "%.2f");

            ImGui::Spacing();
            ImGui::SliderFloat("Perception Radius", &fishParams.perceptionRadius, 5.0f, 50.0f, "%.1f");
            ImGui::SliderFloat("Separation Radius", &fishParams.separationRadius, 2.0f, 30.0f, "%.1f");

            if (fishParams.separationRadius > fishParams.perceptionRadius)
                fishParams.separationRadius = fishParams.perceptionRadius;

            ImGui::Spacing();
            ImGui::SliderFloat("Min Speed", &fishParams.minSpeed, 0.5f, 12.0f, "%.1f");
            ImGui::SliderFloat("Max Speed", &fishParams.maxSpeed, 1.0f, 20.0f, "%.1f");

            if (fishParams.maxSpeed < fishParams.minSpeed)
                fishParams.maxSpeed = fishParams.minSpeed;

            ImGui::SliderFloat("Speed Multiplier", &fishParams.speedMultiplier, 0.2f, 2.5f, "%.2f");
            ImGui::SliderFloat("Force Multiplier", &fishParams.forceMultiplier, 0.2f, 3.0f, "%.2f");
        }
        ImGui::PopID();
    }

    ImGui::End();
}

void GuiOverlay::EndFrame()
{
    if (!m_frameStarted) return;

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    m_frameStarted = false;
}

bool GuiOverlay::WantsCaptureMouse() const
{
    return m_initialized && m_isVisible && ImGui::GetIO().WantCaptureMouse;
}

bool GuiOverlay::WantsCaptureKeyboard() const
{
    return m_initialized && m_isVisible && ImGui::GetIO().WantCaptureKeyboard;
}