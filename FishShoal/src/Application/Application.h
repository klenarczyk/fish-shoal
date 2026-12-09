#pragma once

#include "Config/ApplicationConfig.h"
#include "Gui/GuiOverlay.h"
#include "Input/InputController.h"
#include "Rendering/Renderer.h"
#include "Simulation/Simulation.h"

struct GLFWwindow;

class Application
{
public:
	explicit Application(const ApplicationConfig& config = {});
	~Application();

	Application(const Application&) = delete;
	Application& operator=(const Application&) = delete;

	void Run();

	void OnResize(int width, int height);
	void TogglePause() { m_isPaused = !m_isPaused; }
	bool IsPaused() const { return m_isPaused; }

private:
	void InitGLFW();
	void InitWindow();
	void InitOpenGL();

	void Update(float deltaTime);
	void Render();

private:
	ApplicationConfig m_config;

	GLFWwindow* m_window = nullptr;
	InputController m_input;
	GuiOverlay m_gui;

	Simulation m_simulation;
	Renderer m_renderer;

	float m_lastFrameTime = 0.0f;
	float m_fps = 0.0f;

	bool m_running = true;
	bool m_isPaused = false;
};