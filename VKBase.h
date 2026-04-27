#pragma once

#include <span>
#include <vector>

#include "EasyVkStart.h"


namespace vulkan {

    class GraphicsBase {
    private:
        GraphicsBase() = default;
        ~GraphicsBase() = default;

        uint32_t apiVersion = VK_API_VERSION_1_0;

        VkInstance instance;

        std::vector<const char*> instanceLayers;
        std::vector<const char*> instanceExtensions;

        static void AddLayerOrExtension(std::vector<const char*>& container, const char* name) {
            if (std::ranges::find(container, name) == container.end()) {
                container.push_back(name);
            }
        }

        VkDebugUtilsMessengerEXT debugMessenger;

        VkResult CreateDebugMessenger();

        VkSurfaceKHR surface;

        VkPhysicalDevice physicalDevice;
        VkPhysicalDeviceProperties physicalDeviceProperties;
        VkPhysicalDeviceMemoryProperties physicalDeviceMemoryProperties;
        std::vector<VkPhysicalDevice> availablePhysicalDevices;

        VkDevice device;
        uint32_t graphicQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        uint32_t presentQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        uint32_t computeQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        VkQueue graphicQueue;
        VkQueue presentQueue;
        VkQueue computeQueue;

        std::vector<const char*> deviceExtensions;

        VkResult GetQueueFamilyIndex(
            VkPhysicalDevice physicalDevice,
            bool enableGraphicQueue, bool enablePresentQueue, bool enableComputeQueue,
            uint32_t &graphicQueueFamilyIndex, uint32_t &presentQueueFamilyIndex, uint32_t &computeQueueFamilyIndex
        );

        std::vector<VkSurfaceFormatKHR> availableSurfaceFormats;

        VkSwapchainKHR swapchain;
        std::vector<VkImage> swapchainImages;
        std::vector<VkImageView> swapchainImageViews;
        // 保存交换链的创建信息以便重建交换链
        VkSwapchainCreateInfoKHR swapchainCreateInfo;

    public:

        [[nodiscard]] uint32_t ApiVersion() const {
            return apiVersion;
        }

        VkResult UseLatestApiVersion();

        GraphicsBase(const GraphicsBase&) = delete;
        GraphicsBase& operator=(const GraphicsBase&) = delete;

        // 实现单例模式
        static GraphicsBase& Base() {
            static GraphicsBase singleton;
            return singleton;
        }

        [[nodiscard]] VkInstance Instance() const {
            return instance;
        }

        [[nodiscard]] const std::vector<const char*> &InstanceLayers() const {
            return instanceLayers;
        }

        [[nodiscard]] const std::vector<const char*> &InstanceExtensions() const {
            return instanceExtensions;
        }

        void AddInstanceLayer(const char* layerName) {
            AddLayerOrExtension(instanceLayers, layerName);
        }

        void AddInstanceExtension(const char* extensionName) {
            AddLayerOrExtension(instanceExtensions, extensionName);
        }

        VkResult CreateInstance(VkInstanceCreateFlags flags = 0);

        VkResult CheckInstanceLayers(std::span<const char*> layerNamesToCheck);

        void InstanceLayers(const std::vector<const char*>& layerNames) {
            instanceLayers = layerNames;
        }

        VkResult CheckInstanceExtensions(std::span<const char*> extensionNamesToCheck, const char* layerName = nullptr) const;

        void InstanceExtensions(const std::vector<const char*>& extensionNames) {
            instanceExtensions = extensionNames;
        }

        [[nodiscard]] VkSurfaceKHR Surface() const {
            return surface;
        }

        void Surface(const VkSurfaceKHR pSurface) {
            if (surface == VK_NULL_HANDLE) {
                surface = pSurface;
            }
        }

        [[nodiscard]] VkPhysicalDevice PhysicalDevice() const {
            return physicalDevice;
        }

        [[nodiscard]] const VkPhysicalDeviceProperties& PhysicalDeviceProperties() const {
            return physicalDeviceProperties;
        }

        [[nodiscard]] const VkPhysicalDeviceMemoryProperties& PhysicalDeviceMemoryProperties() const {
            return physicalDeviceMemoryProperties;
        }

        [[nodiscard]] VkPhysicalDevice AvailablePhysicalDevices(const uint32_t index) const {
            return availablePhysicalDevices[index];
        }

        [[nodiscard]] uint32_t AvailablePhysicalDeviceCount() const {
            return availablePhysicalDevices.size();
        }

        [[nodiscard]] VkDevice Device() const {
            return device;
        }

        [[nodiscard]] uint32_t GraphicQueueFamilyIndex() const {
            return graphicQueueFamilyIndex;
        }

        [[nodiscard]] uint32_t PresentQueueFamilyIndex() const {
            return presentQueueFamilyIndex;
        }

        [[nodiscard]] uint32_t ComputeQueueFamilyIndex() const {
            return computeQueueFamilyIndex;
        }

        [[nodiscard]] VkQueue GraphicQueue() const {
            return graphicQueue;
        }

        [[nodiscard]] VkQueue PresentQueue() const {
            return presentQueue;
        }

        [[nodiscard]] VkQueue ComputeQueue() const {
            return computeQueue;
        }

        [[nodiscard]] const std::vector<const char*>& DeviceExtensions() const {
            return deviceExtensions;
        }

        void AddDeviceExtension(const char* extensionName) {
            AddLayerOrExtension(deviceExtensions, extensionName);
        }

        VkResult GetPhysicalDevice();

        VkResult DeterminePhysicalDevice(uint32_t deviceIndex = 0, bool enableGraphicQueue = true, bool enablePresentQueue = true, bool enableComputeQueue = false);

        VkResult CreateDevice(VkDeviceCreateFlags flags = 0);

        VkResult CheckDeviceExtensions(std::span<const char*> extensionNamesToCheck, const char* layerName = nullptr);

        void DeviceExtensions(const std::vector<const char*>& extensionNames) {
            deviceExtensions = extensionNames;
        }

        [[nodiscard]] const VkFormat& AvailableSurfaceFormats(const uint32_t index) const {
            return availableSurfaceFormats[index].format;
        }

        [[nodiscard]] const VkColorSpaceKHR& AvailableSurfaceColorSpaceKhr(const uint32_t index) const {
            return availableSurfaceFormats[index].colorSpace;
        }

        [[nodiscard]] uint32_t AvailableSurfaceFormatCount() const {
            return availableSurfaceFormats.size();
        }

        [[nodiscard]] VkSwapchainKHR Swapchain() const {
            return swapchain;
        }

        [[nodiscard]] VkImage SwapchainImages(const uint32_t index) const {
            return swapchainImages[index];
        }

        [[nodiscard]] VkImageView SwapchainImageViews(const uint32_t index) const {
            return swapchainImageViews[index];
        }

        [[nodiscard]] uint32_t SwapchainImageCount() const {
            return swapchainImages.size();
        }

        [[nodiscard]] const VkSwapchainCreateInfoKHR& SwapchainCreateInfo() const {
            return swapchainCreateInfo;
        }

        VkResult GetSurfaceFormats();

        VkResult SetSurfaceFormat(VkSurfaceFormatKHR surfaceFormat);

        VkResult CreateSwapchain(bool limitFrameRate = true, VkSwapchainCreateFlagsKHR flags = 0);

        VkResult RecreateSwapchain();
    };

}