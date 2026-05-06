#pragma once

#include <optional>
#include <print>
#include <span>
#include <vector>
#include <array>

#include "EasyVkStart.h"


namespace vulkan {

    struct QueueFamily {
        std::optional<uint32_t> graphicQueueFamily;
        std::optional<uint32_t> presentQueueFamily;
        std::optional<uint32_t> computeQueueFamily;

        // 图形和计算队列是必要的，呈现队列则需要根据情况
        [[nodiscard]] bool IsComplete(const bool presentQueue = true) const {
            return graphicQueueFamily.has_value() && computeQueueFamily.has_value() && (!presentQueue || presentQueueFamily.has_value());
        }
    };

    class GraphicsBase {
    private:
        GraphicsBase() = default;
        ~GraphicsBase() = default;

        uint32_t apiVersion = VK_API_VERSION_1_0;

        VkInstance mInstance{};

        std::vector<const char*> mInstanceLayers;
        std::vector<const char*> mInstanceExtensions;

        static void AddLayerOrExtension(std::vector<const char*>& container, const char* name) {
            if (std::ranges::find(container, name) == container.end()) {
                container.push_back(name);
            }
        }

        VkDebugUtilsMessengerEXT mDebugMessenger{};

        static void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& debugUtilsMessengerCreateInfo) {
            static const PFN_vkDebugUtilsMessengerCallbackEXT DebugUtilsMessengerCallback = [](
                const VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                const VkDebugUtilsMessageTypeFlagsEXT messageType,
                const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
                void* pUserData
            ) -> VkBool32 {
                const char* severity;
                const char* type;
                switch (messageSeverity) {
                    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
                        severity = "VERBOSE";
                        break;
                    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
                        severity = "INFO";
                    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
                        severity = "WARNING";
                        break;
                    case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
                        severity = "ERROR";
                        break;
                    default:
                        severity = "UNKNOWN";
                        break;
                };
                switch (messageType) {
                    case VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT:
                        type = "GENERAL";
                        break;
                    case VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT:
                        type = "VALIDATION";
                        break;
                    case VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT:
                        type = "PERFORMANCE";
                        break;
                    default:
                        type = "UNKNOWN";
                        break;
                }
                std::println(
                    "Severity: {}, Type: {}, Message: {}", severity, type, pCallbackData->pMessage
                );
                return VK_FALSE;
            };

            debugUtilsMessengerCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
                .messageSeverity =
                    VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT |
                    VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT,
                    // VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT,
                    // VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT,
                .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                    VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                    VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
                .pfnUserCallback = DebugUtilsMessengerCallback
            };
        }

        VkResult CreateDebugMessenger() {
            const auto vkCreateDebugUtilsMessenger = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(mInstance, "vkCreateDebugUtilsMessengerEXT"));
            if (vkCreateDebugUtilsMessenger == nullptr) {
                std::println("[ GraphicsBase::CreateDebugMessenger ] ERROR: Failed to get the vkCreateDebugUtilsMessengerEXT function!");
                return VK_RESULT_MAX_ENUM;
            }
            VkDebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfo{};
            populateDebugMessengerCreateInfo(debugUtilsMessengerCreateInfo);
            if (const VkResult result = vkCreateDebugUtilsMessenger(mInstance, &debugUtilsMessengerCreateInfo, nullptr, &mDebugMessenger); result != VK_SUCCESS) {
                std::println("[ GraphicsBase::CreateDebugMessenger ] ERROR: Failed to create a debug messenger! Error code: {}", string_VkResult(result));
                return result;
            }
            return VK_SUCCESS;
        }

        VkSurfaceKHR mSurface{};

        VkPhysicalDevice mPhysicalDevice{};
        VkPhysicalDeviceProperties mPhysicalDeviceProperties{};
        VkPhysicalDeviceMemoryProperties mPhysicalDeviceMemoryProperties{};
        std::vector<VkPhysicalDevice> availablePhysicalDevices{};

        VkDevice mDevice{};
        QueueFamily mQueueFamily{};
        VkQueue mGraphicQueue{};
        VkQueue mPresentQueue{};
        VkQueue mComputeQueue{};

        std::vector<const char*> mDeviceExtensions;

        VkResult FindQueueFamilyIndices(
            const VkPhysicalDevice pPhysicalDevice,
            QueueFamily& queueFamily
        ) const {
            uint32_t queueFamilyCount = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(pPhysicalDevice, &queueFamilyCount, nullptr);
            if (queueFamilyCount == 0) {
                return VK_RESULT_MAX_ENUM;
            }
            std::vector<VkQueueFamilyProperties> queueFamilyPropertieses(queueFamilyCount);
            vkGetPhysicalDeviceQueueFamilyProperties(pPhysicalDevice, &queueFamilyCount, queueFamilyPropertieses.data());

            for (auto i = 0; i < queueFamilyCount; i++) {
                const VkBool32 supportGraphic =  queueFamilyPropertieses[i].queueFlags & VK_QUEUE_GRAPHICS_BIT;
                const VkBool32 supportCompute = queueFamilyPropertieses[i].queueFlags & VK_QUEUE_COMPUTE_BIT;
                VkBool32 supportPresentation = false;
                if (mSurface != VK_NULL_HANDLE) {
                    if (const VkResult result = vkGetPhysicalDeviceSurfaceSupportKHR(pPhysicalDevice, i, mSurface, &supportPresentation); result != VK_SUCCESS) {
                        // 无法获取支持情况
                        return result;
                    }
                }
                // 如果同时支持图形、计算、呈现，则直接返回，呈现仅在需要时才检查
                if (supportGraphic && supportCompute && (!mSurface || supportPresentation)) {
                    queueFamily.graphicQueueFamily = i;
                    queueFamily.computeQueueFamily = i;
                    queueFamily.presentQueueFamily = i;
                    return VK_SUCCESS;
                }
                // 一定有同时支持图形和计算的队列族
                if (supportGraphic && supportCompute) {
                    queueFamily.graphicQueueFamily = i;
                    queueFamily.computeQueueFamily = i;
                }
                if (!mSurface && supportPresentation) {
                    queueFamily.presentQueueFamily = i;
                }
            }
            if (!queueFamily.IsComplete(mSurface != VK_NULL_HANDLE)) {
                return VK_RESULT_MAX_ENUM;
            }
            return VK_SUCCESS;
        }

        std::vector<VkSurfaceFormatKHR> availableSurfaceFormats;

        VkSwapchainKHR mSwapchain{};
        std::vector<VkImage> mSwapchainImages;
        std::vector<VkImageView> mSwapchainImageViews;
        // 保存交换链的创建信息以便重建交换链
        VkSwapchainCreateInfoKHR mSwapchainCreateInfo{};

    public:

        [[nodiscard]] uint32_t ApiVersion() const {
            return apiVersion;
        }

        VkResult UseLatestApiVersion() {
            if (vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceVersion")) {
                return vkEnumerateInstanceVersion(&apiVersion);
            }
            return VK_SUCCESS;
        }

        GraphicsBase(const GraphicsBase&) = delete;
        GraphicsBase& operator=(const GraphicsBase&) = delete;

        // 实现单例模式
        static GraphicsBase& Base() {
            static GraphicsBase singleton;
            return singleton;
        }

        [[nodiscard]] VkInstance Instance() const {
            return mInstance;
        }

        [[nodiscard]] const std::vector<const char*> &InstanceLayers() const {
            return mInstanceLayers;
        }

        [[nodiscard]] const std::vector<const char*> &InstanceExtensions() const {
            return mInstanceExtensions;
        }

        void AddInstanceLayer(const char* layerName) {
            AddLayerOrExtension(mInstanceLayers, layerName);
        }

        void AddInstanceExtension(const char* extensionName) {
            AddLayerOrExtension(mInstanceExtensions, extensionName);
        }

        VkResult CreateInstance(const VkInstanceCreateFlags flags = 0) {
#ifndef NDEBUG
            AddInstanceLayer("VK_LAYER_KHRONOS_validation");
            AddInstanceExtension(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
            VkDebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfo{};
            populateDebugMessengerCreateInfo(debugUtilsMessengerCreateInfo);
#endif
            const VkApplicationInfo applicationInfo = {
                .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                .pApplicationName = "EasyVulkan",
                .apiVersion = apiVersion,
            };
            const VkInstanceCreateInfo instanceCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
#ifndef NDEBUG
                .pNext = &debugUtilsMessengerCreateInfo,
#endif
                .flags = flags,
                .pApplicationInfo = &applicationInfo,
                .enabledLayerCount = static_cast<uint32_t>(mInstanceLayers.size()),
                .ppEnabledLayerNames = mInstanceLayers.data(),
                .enabledExtensionCount = static_cast<uint32_t>(mInstanceExtensions.size()),
                .ppEnabledExtensionNames = mInstanceExtensions.data(),

            };

            if (const VkResult result = vkCreateInstance(&instanceCreateInfo, nullptr, &mInstance); result != VK_SUCCESS) {
                std::println("[ GraphicsBase::CreateInstance ] ERROR: Failed to create a vulkan instance! Error code: {}", static_cast<int32_t>(result));
                return result;
            }
            std::println("Vulkan API Version: {}.{}.{}", VK_VERSION_MAJOR(apiVersion), VK_VERSION_MINOR(apiVersion), VK_VERSION_PATCH(apiVersion));
#ifndef NDEBUG
            CreateDebugMessenger();
#endif
            return VK_SUCCESS;
        }

        static VkResult CheckInstanceLayers(std::span<const char*> layerNamesToCheck) {
            uint32_t layerCount = 0;
            std::vector<VkLayerProperties> availableLayers;
            if (const VkResult result = vkEnumerateInstanceLayerProperties(&layerCount, nullptr)) {
                std::println("[ GraphicsBase::CheckInstanceLayers ] ERROR: Failed to get the number of instance layers!");
                return result;
            }
            if (layerCount > 0) {
                availableLayers.resize(layerCount);
                if (const VkResult result = vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data()); result != VK_SUCCESS) {
                    std::println("[ GraphicsBase::CheckInstanceLayers ] ERROR: Failed to get the instance layer properties! Error code: {}", string_VkResult(result));
                    return result;
                }
                for (auto &layerName : layerNamesToCheck) {
                    if (std::ranges::find(availableLayers, layerName, &VkLayerProperties::layerName) == availableLayers.end()) {
                        layerName = nullptr;
                    }
                }
            } else {
                for (auto &layerName : layerNamesToCheck) {
                    layerName = nullptr;
                }
            }
            return VK_SUCCESS;
        }

        void InstanceLayers(const std::vector<const char*>& layerNames) {
            mInstanceLayers = layerNames;
        }

        static VkResult CheckInstanceExtensions(std::span<const char*> extensionNamesToCheck, const char* layerName = nullptr) {
            uint32_t extensionCount;
            std::vector<VkExtensionProperties> availableExtensions;
            if (const VkResult result = vkEnumerateInstanceExtensionProperties(layerName, &extensionCount, nullptr)) {
                layerName ?
                    std::println("[ GraphicsBase::CheckInstanceExtensions ] ERROR: Failed to get the number of instance extensions! Layer Name: {}", layerName)
                :
                    std::println("[ GraphicsBase::CheckInstanceExtensions ] ERROR: Failed to get the number of instance extensions!");
                return result;
            }
            if (extensionCount > 0) {
                availableExtensions.resize(extensionCount);
                if (const VkResult result = vkEnumerateInstanceExtensionProperties(layerName, &extensionCount, availableExtensions.data()); result != VK_SUCCESS) {
                    std::println("[ GraphicsBase::CheckInstanceExtensions ] ERROR: Failed to get the instance extension properties! Error code: {}", string_VkResult(result));
                    return result;
                }
                for (auto &extensionName : extensionNamesToCheck) {
                    if (std::ranges::find(availableExtensions, extensionName, &VkExtensionProperties::extensionName) == availableExtensions.end()) {
                        extensionName = nullptr;
                    }
                }
            } else {
                for (auto &extensionName : extensionNamesToCheck) {
                    extensionName = nullptr;
                }
            }
            return VK_SUCCESS;

        }

        void InstanceExtensions(const std::vector<const char*>& extensionNames) {
            mInstanceExtensions = extensionNames;
        }

        [[nodiscard]] VkSurfaceKHR Surface() const {
            return mSurface;
        }

        void SetSurface(const VkSurfaceKHR pSurface) {
            if (mSurface == VK_NULL_HANDLE) {
                mSurface = pSurface;
            }
        }

        [[nodiscard]] VkPhysicalDevice PhysicalDevice() const {
            return mPhysicalDevice;
        }

        void SetPhysicalDevice(const VkPhysicalDevice pPhysicalDevice) {
            if (mPhysicalDevice == VK_NULL_HANDLE) {
                mPhysicalDevice = pPhysicalDevice;
            }
        }

        [[nodiscard]] const VkPhysicalDeviceProperties& PhysicalDeviceProperties() const {
            return mPhysicalDeviceProperties;
        }

        [[nodiscard]] const VkPhysicalDeviceMemoryProperties& PhysicalDeviceMemoryProperties() const {
            return mPhysicalDeviceMemoryProperties;
        }

        [[nodiscard]] VkPhysicalDevice AvailablePhysicalDevices(const uint32_t index) const {
            return availablePhysicalDevices[index];
        }

        [[nodiscard]] uint32_t AvailablePhysicalDeviceCount() const {
            return availablePhysicalDevices.size();
        }

        [[nodiscard]] VkDevice Device() const {
            return mDevice;
        }

        void SetQueueFamily(const QueueFamily &pQueueFamily) {
            mQueueFamily = pQueueFamily;
        }

        [[nodiscard]] uint32_t GraphicQueueFamilyIndex() const {
            return mQueueFamily.graphicQueueFamily.has_value() ? mQueueFamily.graphicQueueFamily.value() : VK_QUEUE_FAMILY_IGNORED;
        }

        [[nodiscard]] uint32_t PresentQueueFamilyIndex() const {
            return mQueueFamily.presentQueueFamily.has_value() ? mQueueFamily.presentQueueFamily.value() : VK_QUEUE_FAMILY_IGNORED;
        }

        [[nodiscard]] uint32_t ComputeQueueFamilyIndex() const {
            return mQueueFamily.computeQueueFamily.has_value() ? mQueueFamily.computeQueueFamily.value() : VK_QUEUE_FAMILY_IGNORED;
        }

        [[nodiscard]] VkQueue GraphicQueue() const {
            return mGraphicQueue;
        }

        [[nodiscard]] VkQueue PresentQueue() const {
            return mPresentQueue;
        }

        [[nodiscard]] VkQueue ComputeQueue() const {
            return mComputeQueue;
        }

        [[nodiscard]] const std::vector<const char*>& DeviceExtensions() const {
            return mDeviceExtensions;
        }

        void AddDeviceExtension(const char* extensionName) {
            AddLayerOrExtension(mDeviceExtensions, extensionName);
        }

        VkResult GetPhysicalDevices() {
            uint32_t physicalDeviceCount;
            if (const VkResult result = vkEnumeratePhysicalDevices(mInstance, &physicalDeviceCount, nullptr); result != VK_SUCCESS) {
                std::println("[ GraphicsBase::GetPhysicalDevices ] ERROR: Failed to get the number of physical devices! Error code: {}", string_VkResult(result));
                return result;
            }
            if (physicalDeviceCount == 0) {
                std::println("[ GraphicsBase::GetPhysicalDevices ] ERROR: Failed to find any physical devices support vulkan!");
                abort();
            }
            availablePhysicalDevices.resize(physicalDeviceCount);
            if (const VkResult result = vkEnumeratePhysicalDevices(mInstance, &physicalDeviceCount, availablePhysicalDevices.data()); result != VK_SUCCESS) {
                std::println("[ GraphicsBase::GetPhysicalDevices ] ERROR: Failed to get the physical devices! Error code: {}", string_VkResult(result));
                return result;
            }
            return VK_SUCCESS;
        }

        VkResult ChoosePhysicalDevice() {
            // 选择第一个支持的物理设备
            for (const auto &pPhysicalDevice : availablePhysicalDevices) {
                QueueFamily pQueueFamily;
                FindQueueFamilyIndices(pPhysicalDevice, pQueueFamily);
                if (pQueueFamily.IsComplete(mSurface != VK_NULL_HANDLE)) {
                    mPhysicalDevice = pPhysicalDevice;
                    mQueueFamily = pQueueFamily;
                    vkGetPhysicalDeviceProperties(mPhysicalDevice, &mPhysicalDeviceProperties);
                    vkGetPhysicalDeviceMemoryProperties(mPhysicalDevice, &mPhysicalDeviceMemoryProperties);
                    std::println("Renderer: {}", mPhysicalDeviceProperties.deviceName);
                    return VK_SUCCESS;
                }
            }
            return VK_RESULT_MAX_ENUM;
        }

        VkResult CreateDevice(const VkDeviceCreateFlags flags = 0) {
            constexpr float queuePriority = 1.0f;
            std::array<VkDeviceQueueCreateInfo, 3> queueCreateInfos{
                VkDeviceQueueCreateInfo{
                    .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                    .queueCount = 1,
                    .pQueuePriorities = &queuePriority,
                },
                VkDeviceQueueCreateInfo{
                    .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                    .queueCount = 1,
                    .pQueuePriorities = &queuePriority,
                },
                VkDeviceQueueCreateInfo{
                    .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
                    .queueCount = 1,
                    .pQueuePriorities = &queuePriority,
                }
            };
            uint32_t queueCreateInfoCount = 0;
            if (GraphicQueueFamilyIndex() != VK_QUEUE_FAMILY_IGNORED) {
                queueCreateInfos[queueCreateInfoCount].queueFamilyIndex = GraphicQueueFamilyIndex();
                ++queueCreateInfoCount;
            }
            if (PresentQueueFamilyIndex() != VK_QUEUE_FAMILY_IGNORED && PresentQueueFamilyIndex() != GraphicQueueFamilyIndex()) {
                queueCreateInfos[queueCreateInfoCount].queueFamilyIndex = PresentQueueFamilyIndex();
                ++queueCreateInfoCount;
            }
            if (ComputeQueueFamilyIndex() != VK_QUEUE_FAMILY_IGNORED && ComputeQueueFamilyIndex() != GraphicQueueFamilyIndex() && ComputeQueueFamilyIndex() != PresentQueueFamilyIndex()) {
                queueCreateInfos[queueCreateInfoCount].queueFamilyIndex = ComputeQueueFamilyIndex();
                ++queueCreateInfoCount;
            }
            VkPhysicalDeviceFeatures physicalDeviceFeatures;
            vkGetPhysicalDeviceFeatures(mPhysicalDevice, &physicalDeviceFeatures);
            const VkDeviceCreateInfo deviceCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
                .flags = flags,
                .queueCreateInfoCount = queueCreateInfoCount,
                .pQueueCreateInfos = queueCreateInfos.data(),
                .enabledExtensionCount = static_cast<uint32_t>(mDeviceExtensions.size()),
                .ppEnabledExtensionNames = mDeviceExtensions.data(),
                // 开启所有获取到的物理设备特性，不会减慢初始化速度或加重渲染负载
                .pEnabledFeatures = &physicalDeviceFeatures
            };
            if (const VkResult result = vkCreateDevice(mPhysicalDevice, &deviceCreateInfo, nullptr, &mDevice); result != VK_SUCCESS) {
                std::println("[ GraphicsBase::CreateDevice ] ERROR: Failed to create a vulkan logical device! Error code: {}", string_VkResult(result));
                return result;
            }
            if (GraphicQueueFamilyIndex() != VK_QUEUE_FAMILY_IGNORED) {
                vkGetDeviceQueue(mDevice, GraphicQueueFamilyIndex(), 0, &mGraphicQueue);
            }
            if (PresentQueueFamilyIndex() != VK_QUEUE_FAMILY_IGNORED) {
                vkGetDeviceQueue(mDevice, PresentQueueFamilyIndex(), 0, &mPresentQueue);
            }
            if (ComputeQueueFamilyIndex() != VK_QUEUE_FAMILY_IGNORED) {
                vkGetDeviceQueue(mDevice, ComputeQueueFamilyIndex(), 0, &mComputeQueue);
            }
            return VK_SUCCESS;

        }

        VkResult CheckDeviceExtensions(std::span<const char*> extensionNamesToCheck, const char* layerName = nullptr);

        void DeviceExtensions(const std::vector<const char*>& extensionNames) {
            mDeviceExtensions = extensionNames;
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
            return mSwapchain;
        }

        [[nodiscard]] VkImage SwapchainImages(const uint32_t index) const {
            return mSwapchainImages[index];
        }

        [[nodiscard]] VkImageView SwapchainImageViews(const uint32_t index) const {
            return mSwapchainImageViews[index];
        }

        [[nodiscard]] uint32_t SwapchainImageCount() const {
            return mSwapchainImages.size();
        }

        [[nodiscard]] const VkSwapchainCreateInfoKHR& SwapchainCreateInfo() const {
            return mSwapchainCreateInfo;
        }

        VkResult GetSurfaceFormats();

        VkResult SetSurfaceFormat(VkSurfaceFormatKHR surfaceFormat);

        VkResult CreateSwapchain(bool limitFrameRate = true, VkSwapchainCreateFlagsKHR flags = 0);

        VkResult RecreateSwapchain();
    };

}