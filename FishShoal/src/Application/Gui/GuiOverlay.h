#pragma once

#include "Core/SimulationParameters.h"
#include "Core/SimulationTimings.h"
#include "Simulation/ISimulation.h"

struct GLFWwindow;

class GuiOverlay
{
public:
    GuiOverlay() = default;
    ~GuiOverlay();

    GuiOverlay(const GuiOverlay&) = delete;
    GuiOverlay& operator=(const GuiOverlay&) = delete;

    void Initialize(GLFWwindow* window);
    void Shutdown();

    void ToggleVisible() { m_isVisible = !m_isVisible; }
    bool IsVisible() const { return m_isVisible; }

    void BeginFrame();
    void Draw(
        SimulationBackend backend,
        SimulationParameters& params,
        size_t fishCount,
        float fps,
        const SimulationTimings& timings,
        bool& isPaused,
        bool& resetRequested
    );
    void EndFrame();

    // True when the visible overlay is capturing input
    bool WantsCaptureMouse() const;
    bool WantsCaptureKeyboard() const;

private:
    bool m_initialized = false;
    bool m_isVisible = true;
    bool m_frameStarted = false;

    // Benchmarks
    float m_gridMs = 0.0f;
    float m_boidsMs = 0.0f;
    float m_renderPrepMs = 0.0f;
    float m_copyMs = 0.0f;
};