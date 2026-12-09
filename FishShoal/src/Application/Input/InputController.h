#pragma once

struct GLFWwindow;
class Application;
class GuiOverlay;
class Renderer;

class InputController
{
public:
    InputController() = default;

    void Initialize(GLFWwindow* window, Application& app, Renderer& renderer, GuiOverlay& gui);

    bool IsRepelling() const { return m_isRepelling; }
    double GetCursorX() const { return m_lastMouseX; }
    double GetCursorY() const { return m_lastMouseY; }

private:
    static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void CursorPosCallback(GLFWwindow* window, double xpos, double ypos);
    static void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset);

    Application* m_app = nullptr;
    Renderer* m_renderer = nullptr;
    GuiOverlay* m_gui = nullptr;

    bool m_isDragging = false;
    bool m_isRepelling = false;
    double m_lastMouseX = 0.0;
    double m_lastMouseY = 0.0;
};