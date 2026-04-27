#pragma once

#include "VKBase.h"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <print>



inline GLFWwindow* pWindow;
inline GLFWmonitor *pMonitor;

inline auto windowTitle = "EasyVulkan";

inline bool InitWindow(const VkExtent2D size, const bool fullscreen = false, const bool resizable = true, const bool limitFps = true) {
    if (!glfwInit()) {
        std::println("[ InitWindow ] ERROR: Failed to initialize GLFW");
        return false;
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, resizable);

    pMonitor = glfwGetPrimaryMonitor();
    // 取得显示器当前的视频模式
    const GLFWvidmode* pMode = glfwGetVideoMode(pMonitor);
    pWindow = fullscreen ?
        glfwCreateWindow(pMode->width, pMode->height, windowTitle, pMonitor, nullptr) :
        glfwCreateWindow(static_cast<int>(size.width), static_cast<int>(size.height), windowTitle, nullptr, nullptr);

    if (pWindow == nullptr) {
        std::println("[ InitWindow ] ERROR: Failed to create GLFW window");
        glfwTerminate();
        return false;
    }
    return true;
}

inline void TerminateWindow() {
    glfwTerminate();
}

inline void TitleFps() {
    static double lastTime = glfwGetTime();
    static unsigned int frameCount = 0;

    const double currentTime = glfwGetTime();
    const double deltaTime = currentTime - lastTime;
    ++frameCount;
    if (deltaTime >= 1) {
        const unsigned int fps = frameCount / deltaTime; // NOLINT(*-narrowing-conversions)
        glfwSetWindowTitle(pWindow, std::format("{} - FPS: {}", windowTitle, fps).c_str());
        frameCount = 0;
        lastTime = currentTime;
    }
}

inline void MakeWindowFullScreen() {
    const GLFWvidmode* pMode = glfwGetVideoMode(pMonitor);
    glfwSetWindowMonitor(pWindow, pMonitor, 0, 0, pMode->width, pMode->height, pMode->refreshRate);
    // glfwMaximizeWindow(pWindow);
}

inline void MakeWindowWindowed(const VkOffset2D position, const VkExtent2D size) {
    const GLFWvidmode* pMode = glfwGetVideoMode(pMonitor);
    glfwSetWindowMonitor(pWindow, nullptr, position.x, position.y, static_cast<int>(size.width), static_cast<int>(size.height), pMode->refreshRate);
}