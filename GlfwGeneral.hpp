#pragma once

#include "VKBase.h"

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <print>

using vulkan::GraphicsBase;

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

    uint32_t extensionCount = 0;
    const char** extensionNames = glfwGetRequiredInstanceExtensions(&extensionCount);
    if (extensionNames == nullptr) {
        std::println("[ InitWindow ] ERROR: Vulkan is not supported by the system");
        glfwTerminate();
        return false;
    }
    for (auto i = 0; i < extensionCount; ++i) {
        GraphicsBase::Base().AddInstanceExtension(extensionNames[i]);
    }
    GraphicsBase::Base().AddDeviceExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    GraphicsBase::Base().UseLatestApiVersion();
    // 在创建 window surface 之前创建 vulkan 实例
    if (GraphicsBase::Base().CreateInstance() != VK_SUCCESS) {
        std::println("[ InitWindow ] ERROR: Failed to create Vulkan instance");
        glfwTerminate();
        return false;
    }

    // 创建 window surface
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    if (const VkResult result = glfwCreateWindowSurface(GraphicsBase::Base().Instance(), pWindow, nullptr, &surface); result != VK_SUCCESS) {
        std::println("[ InitWindow ] ERROR: Failed to create window surface: {}! Error code: {}", string_VkResult(result));
        glfwTerminate();
        return false;
    }
    GraphicsBase::Base().SetSurface(surface);

    // 获取并选择物理设备
    if (GraphicsBase::Base().GetPhysicalDevices() != VK_SUCCESS) {
        std::println("[ InitWindow ] ERROR: Failed to get physical devices");
        glfwTerminate();
        return false;
    }
    if (const VkResult result = GraphicsBase::Base().ChoosePhysicalDevice(); result != VK_SUCCESS) {
        std::println("[ InitWindow ] ERROR: Failed to choose physical device: {}! Error code: {}", string_VkResult(result));
        glfwTerminate();
        return false;
    }
    // 创建逻辑设备
    if (GraphicsBase::Base().CreateDevice() != VK_SUCCESS) {
        std::println("[ InitWindow ] ERROR: Failed to create logical device");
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