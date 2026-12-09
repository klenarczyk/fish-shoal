#include "InputController.h"

#include "Application/Application.h"
#include "Application/Gui/GuiOverlay.h"
#include "Rendering/Renderer.h"

#include <GLFW/glfw3.h>

void InputController::Initialize(GLFWwindow* window, Application& app, Renderer& renderer, GuiOverlay& gui)
{
    m_app = &app;
    m_renderer = &renderer;
    m_gui = &gui;

    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
    glfwSetKeyCallback(window, KeyCallback);
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    glfwSetCursorPosCallback(window, CursorPosCallback);
    glfwSetScrollCallback(window, ScrollCallback);
}

void InputController::FramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    if (width <= 0 || height <= 0) return;

    auto* input = static_cast<InputController*>(glfwGetWindowUserPointer(window));

    if (input && input->m_app)
    {
        input->m_app->OnResize(width, height);
    }
}

void InputController::KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS) return;

    auto* input = static_cast<InputController*>(glfwGetWindowUserPointer(window));

    // Toggle the overlay even when ImGui holds the keyboard focus
    if (key == GLFW_KEY_F1)
    {
        input->m_gui->ToggleVisible();
        return;
    }

    if (input->m_gui->WantsCaptureKeyboard()) return;

    switch (key)
    {
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, true);
            break;

        case GLFW_KEY_SPACE:
            input->m_app->TogglePause();
            break;

        default:
            break;
    }
}

void InputController::MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    auto* input = static_cast<InputController*>(glfwGetWindowUserPointer(window));

    if (button == GLFW_MOUSE_BUTTON_LEFT) // Scene dragging
    {
        if (action == GLFW_PRESS)
        {
            if (input->m_gui->WantsCaptureMouse()) return;
            input->m_isDragging = true;
            glfwGetCursorPos(window, &input->m_lastMouseX, &input->m_lastMouseY);
        }
        else if (action == GLFW_RELEASE)
        {
            input->m_isDragging = false;
        }
    }
    else if (button == GLFW_MOUSE_BUTTON_RIGHT) // Mouse avoidance
    {
        if (action == GLFW_PRESS)
        {
            if (input->m_gui->WantsCaptureMouse()) return;
            input->m_isRepelling = true;
            glfwGetCursorPos(window, &input->m_lastMouseX, &input->m_lastMouseY);
        }
        else if (action == GLFW_RELEASE)
        {
            input->m_isRepelling = false;
        }
    }
}

void InputController::CursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    auto* input = static_cast<InputController*>(glfwGetWindowUserPointer(window));

    if (input->m_isDragging)
    {
        constexpr float kSensitivity = 0.25f;
        const float dx = static_cast<float>(xpos - input->m_lastMouseX) * kSensitivity;
        const float dy = static_cast<float>(ypos - input->m_lastMouseY) * kSensitivity;

        input->m_renderer->RotateCamera(dx, dy);
    }

    input->m_lastMouseX = xpos;
    input->m_lastMouseY = ypos;
}

void InputController::ScrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    auto* input = static_cast<InputController*>(glfwGetWindowUserPointer(window));

    if (input->m_gui->WantsCaptureMouse()) return;

    constexpr float kZoomStep = 15.0f;
    input->m_renderer->ZoomCamera(static_cast<float>(-yoffset) * kZoomStep);
}