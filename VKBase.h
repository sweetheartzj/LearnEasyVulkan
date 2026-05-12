#pragma once

#include <algorithm>
#include <optional>
#include <print>
#include <span>
#include <vector>
#include <array>

#include "EasyVkStart.h"

#define VK_RESULT_THROW

#ifndef NDEBUG
#define ENABLE_DEBUG_MSG true
#else
#define ENABLE_DEBUG_MSG false
#endif

#define DestroyHandleBy(Func) if (handle) { Func(graphicsBase::Base().Device(), handle, nullptr); handle = VK_NULL_HANDLE; }
#define MoveHandle handle = other.handle; other.handle = VK_NULL_HANDLE;
#define DefineHandleTypeOperator operator decltype(handle)() const { return handle; }
#define DefineAddressFunction const decltype(handle)* Address() const { return &handle; }
#define ExecuteOnce(...) { static bool executed = false; if (executed) return __VA_ARGS__; executed = true; }



namespace vulkan {
    constexpr VkExtent2D defaultWindowSize = { 1280, 720 };

#ifdef VK_RESULT_THROW
    class result_t {
        VkResult result;

    public:
        inline static void(*callback_throw)(VkResult) = nullptr;

        // ReSharper disable once CppNonExplicitConvertingConstructor
        result_t(const VkResult result) : result(result) {}
        result_t(result_t&& other)  noexcept : result(other.result) {
            other.result = VK_SUCCESS;
        }
        ~result_t() noexcept(false) {
            if (static_cast<uint32_t>(result) < VK_RESULT_MAX_ENUM)
                return;
            if (callback_throw)
                callback_throw(result);
            throw result; // NOLINT(*-exception-baseclass)
        }
        // ReSharper disable once CppNonExplicitConversionOperator
        operator VkResult() const {
            return result;
        }
    };

#elifdef VK_RESULT_NODISCARD
    struct [[nodiscard]] result_t {
        VkResult result;
        explicit result_t(const VkResult result) : result(result) {}
        explicit operator VkResult() const {
            return result;
        }
    };
#else
using result_t = VkResult;
#endif

    template<typename T>
    class arrayRef {
        T* const pArray = nullptr;
        size_t length = 0;
    public:
        arrayRef() = default;
        explicit arrayRef(T& data) : pArray(&data), length(1) {}
        template<size_t N>
        explicit arrayRef(T(&data)[N]) : pArray(data), length(N) {}
        template<typename R>
        explicit arrayRef(R&& range) requires requires(R r) {
            requires std::ranges::contiguous_range<R>;
            requires std::ranges::sized_range<R>;
            requires std::ranges::borrowed_range<R>;
            requires std::convertible_to<decltype(std::ranges::data(r)), T*>;
            requires sizeof(std::iter_value_t<R>) == sizeof(T);
        } : pArray(std::ranges::data(range)), length(std::ranges::size(range)) {}
        explicit arrayRef(const arrayRef<std::remove_const_t<T>>& other) :  pArray(other.Pointer()), length(other.length) {}
        T* Pointer() const {
            return pArray;
        }
        [[nodiscard]] size_t Length() const {
            return length;
        }
        T& operator[](size_t index) const {return pArray[index];}
        T* begin() const {return pArray;}
        T* end() const {return pArray + length;}
        arrayRef& operator=(const arrayRef&) = delete;
    };

    struct QueueFamily {
        std::optional<uint32_t> graphicQueueFamily;
        std::optional<uint32_t> presentQueueFamily;
        std::optional<uint32_t> computeQueueFamily;

        // 图形和计算队列是必要的，呈现队列则需要根据情况
        [[nodiscard]] bool IsComplete(const bool presentQueue = true) const {
            return graphicQueueFamily.has_value() && computeQueueFamily.has_value() && (!presentQueue || presentQueueFamily.has_value());
        }
    };

    struct SwapchainDetails {
    private:
        result_t GetSurfaceCapabilities(const VkPhysicalDevice physicalDevice, const VkSurfaceKHR surface) {
            if (const VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities)) {
                std::println("[ SwapChainDetails::GetSurfaceCapabilities ] ERROR: Failed to get the surface capabilities! Error code: {}", string_VkResult(result));
                return result;
            }
            return VK_SUCCESS;
        }

        result_t GetSurfaceFormats(const VkPhysicalDevice physicalDevice, const VkSurfaceKHR surface) {
            uint32_t surfaceFormatCount;
            if (const VkResult result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, nullptr); result != VK_SUCCESS) {
                std::println("[ SwapChainDetails::GetSurfaceCapabilities ] ERROR: Failed to get the number of surface formats! Error code: {}", string_VkResult(result));
                return result;
            }
            if (surfaceFormatCount == 0) {
                std::println("[ SwapChainDetails::GetSurfaceCapabilities ] ERROR: Failed to find any surface formats support vulkan!");
                return VK_RESULT_MAX_ENUM;
            }
            surfaceFormats.resize(surfaceFormatCount);
            if (const VkResult result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, surfaceFormats.data()); result != VK_SUCCESS) {
                std::println("[ SwapChainDetails::GetSurfaceCapabilities ] ERROR: Failed to get the surface formats! Error code: {}", string_VkResult(result));
                return result;
            }
            return VK_SUCCESS;
        }

        result_t GetPresentModes(const VkPhysicalDevice physicalDevice, const VkSurfaceKHR surface) {
            uint32_t presentModeCount;
            if (const VkResult result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, nullptr); result != VK_SUCCESS) {
                std::println("[ SwapChainDetails::GetPresentModes ] ERROR: Failed to get the number of present modes! Error code: {}", string_VkResult(result));
                return result;
            }
            if (presentModeCount == 0) {
                std::println("[ SwapChainDetails::GetPresentModes ] ERROR: Failed to find any present modes support vulkan!");
                return VK_RESULT_MAX_ENUM;
            }
            presentModes.resize(presentModeCount);
            if (const VkResult result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, presentModes.data()); result != VK_SUCCESS) {
                std::println("[ SwapChainDetails::GetPresentModes ] ERROR: Failed to get the present modes! Error code: {}", string_VkResult(result));
                return result;
            }
            return VK_SUCCESS;
        }

    public:
        VkSurfaceCapabilitiesKHR surfaceCapabilities;
        std::vector<VkSurfaceFormatKHR> surfaceFormats;
        std::vector<VkPresentModeKHR> presentModes;

        result_t GetSwapChainDetails(const VkPhysicalDevice physicalDevice, const VkSurfaceKHR surface) {
            if (const VkResult result = GetSurfaceCapabilities(physicalDevice, surface); result != VK_SUCCESS) {
                return result;
            }
            if (const VkResult result = GetSurfaceFormats(physicalDevice, surface); result != VK_SUCCESS) {
                return result;
            }
            if (const VkResult result = GetPresentModes(physicalDevice, surface); result != VK_SUCCESS) {
                return result;
            }
            return VK_SUCCESS;
        }

        // 创建交换链时指定最小图像数量
        [[nodiscard]] uint32_t GetMinImageCount() const {
            // 交换链图像的数量尽量不要太少，避免阻塞；也不要太多，避免多余的显存开销
            // 如果允许的最大数量与最小数量不等，则使用最小值 + 1，否则使用最小值
            return surfaceCapabilities.minImageCount + (surfaceCapabilities.maxImageCount > surfaceCapabilities.minImageCount);
        }

        // 创建交换链时指定图像范围
        [[nodiscard]] VkExtent2D GetImageExtent2D() const {
            // currentExtent 的宽高为 0xFFFFFFFF 时，表示当前 window surface 大小将由交换链范围决定
            return surfaceCapabilities.currentExtent.width != UINT32_MAX ?
                surfaceCapabilities.currentExtent :
                VkExtent2D{
                    std::ranges::clamp(defaultWindowSize.width, surfaceCapabilities.minImageExtent.width, surfaceCapabilities.maxImageExtent.width),
                    std::ranges::clamp(defaultWindowSize.height, surfaceCapabilities.minImageExtent.height, surfaceCapabilities.maxImageExtent.height)
                };
        }

        [[nodiscard]] VkSurfaceTransformFlagBitsKHR GetPreTransform() const {
            return surfaceCapabilities.currentTransform;
        }

        // 创建交换链时指定处理图像透明通道的方式
        [[nodiscard]] VkCompositeAlphaFlagBitsKHR ChooseCompositeAlpha() const {
            // 使用用窗口系统相关的指令设定处理透明通道的方式
            if (surfaceCapabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR) {
                return VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
            }
            // 默认不透明
            return VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        }

        // 创建交换链时指定图像的用途
        [[nodiscard]] VkImageUsageFlags ChooseImageUsage() const {
            // 必须被用作颜色附件
            VkImageUsageFlags imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
            // 最好还能被用作数据传送的目标，如清屏
            if (surfaceCapabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) {
                imageUsage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
            }
            // 还可能得被用作数据传送的来源，如实现窗口截屏
            if (surfaceCapabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) {
                imageUsage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
            } else {
                std::println("[ GraphicsBase::GetImageUsageFlags ] WARNING: The surface does not support VK_IMAGE_USAGE_TRANSFER_SRC_BIT!");
            }
            return imageUsage;
        }

        // 创建交换链时指定图像的共享模式
        [[nodiscard]] static VkSharingMode ChooseImageSharingMode(const QueueFamily& queueFamily) {
            // 独占模式，一个图像一次只能由一个队列族拥有
            if (!queueFamily.presentQueueFamily.has_value() || queueFamily.presentQueueFamily.value() == queueFamily.graphicQueueFamily.value()) {
                return VK_SHARING_MODE_EXCLUSIVE;
            }
            return VK_SHARING_MODE_CONCURRENT;
        }

        // 创建交换链时指定图像格式
        [[nodiscard]] VkSurfaceFormatKHR ChooseSurfaceFormat() const {
            // 默认格式应当满足 RGBA 四通道
            for (const auto& format : surfaceFormats) {
                if (format.format == VK_FORMAT_R8G8B8A8_UNORM && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                    return format;
                }
                if (format.format == VK_FORMAT_B8G8R8A8_UNORM && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                    return format;
                }
            }
            return surfaceFormats[0];
        }

        // 创建交换链时指定图像的呈现模式
        [[nodiscard]] VkPresentModeKHR ChoosePresentMode(const bool limitFrameRate = true) const {
            if (!limitFrameRate) {
                for (const auto& mode : presentModes) {
                    if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
                        return mode;
                    }
                }
            }
            return VK_PRESENT_MODE_FIFO_KHR;
        }

    };

    class Fence {
        VkFence mHandle = VK_NULL_HANDLE;
        VkDevice mDevice = VK_NULL_HANDLE;
    public:
        result_t Create(VkFenceCreateInfo& createInfo) {
            createInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
            if (const VkResult result = vkCreateFence(mDevice, &createInfo, nullptr, &mHandle); result != VK_SUCCESS) {
                std::println("[ fence::Create ] ERROR: Failed to create fence! Error code: {}", string_VkResult(result));
                return result;
            }
            return VK_SUCCESS;
        }

        result_t Create(const VkFenceCreateInfo& createInfo) {
            if (const VkResult result = vkCreateFence(mDevice, &createInfo, nullptr, &mHandle); result != VK_SUCCESS) {
                std::println("[ fence::Create ] ERROR: Failed to create fence! Error code: {}", string_VkResult(result));
                return result;
            }
            return VK_SUCCESS;
        }

        result_t Create(const VkFenceCreateFlags flags = 0) {
            VkFenceCreateInfo createInfo{
                .flags = flags
            };
            return Create(createInfo);
        }

        Fence(const VkDevice device, VkFenceCreateInfo& createInfo) {
            mDevice = device;
            Create(createInfo);
        }
        // 默认构造器创建未置位的栅栏
        explicit Fence(const VkDevice device, const VkFenceCreateFlags flags = 0) {
            mDevice = device;
            Create(flags);
        }
        Fence(Fence&& other) noexcept {
            mHandle = other.mHandle;
            other.mHandle = VK_NULL_HANDLE;
            other.mDevice = VK_NULL_HANDLE;
        }
        ~Fence() {
            if (mDevice != VK_NULL_HANDLE) {
                vkDestroyFence(mDevice, mHandle, nullptr);
            }
            mHandle = VK_NULL_HANDLE;
            mDevice = VK_NULL_HANDLE;
        }

        [[nodiscard]] result_t Wait() const {
            if (const VkResult result = vkWaitForFences(mDevice, 1, &mHandle, VK_FALSE, UINT64_MAX); result != VK_SUCCESS) {
                std::println("[ fence::Wait ] ERROR: Failed to wait for fence! Error code: {}", string_VkResult(result));
                return result;
            }
            return VK_SUCCESS;
        }

        [[nodiscard]] result_t Reset() const {
            if (const VkResult result = vkResetFences(mDevice, 1, &mHandle); result != VK_SUCCESS) {
                std::println("[ fence::Reset ] ERROR: Failed to reset fence! Error code: {}", string_VkResult(result));
                return result;
            }
            return VK_SUCCESS;
        }

        [[nodiscard]] result_t WaitAndReset() const {
            if (const VkResult result = Wait(); result != VK_SUCCESS) {
                return result;
            }
            return Reset();
        }

        [[nodiscard]] result_t Status() const {
            const VkResult result = vkGetFenceStatus(mDevice, mHandle);
            if (result < 0) {
                std::println("[ fence::Status ] ERROR: Failed to get fence status! Error code: {}", string_VkResult(result));
            }
            return result;
        }
    };

    class Semaphore {
        VkSemaphore mHandle = VK_NULL_HANDLE;
        VkDevice mDevice = VK_NULL_HANDLE;
    public:
        result_t Create(VkSemaphoreCreateInfo& createInfo) {
            createInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
            if (const VkResult result = vkCreateSemaphore(mDevice, &createInfo, nullptr, &mHandle); result != VK_SUCCESS) {
                std::println("[ semaphore::Create ] ERROR: Failed to create semaphore! Error code: {}", string_VkResult(result));
                return result;
            }
            return VK_SUCCESS;
        }
        result_t Create(/*VkSemaphoreCreateFlags flags*/) {
            VkSemaphoreCreateInfo createInfo{};
            return Create(createInfo);
        }

        Semaphore(const VkDevice device, VkSemaphoreCreateInfo& createInfo) {
            mDevice = device;
            Create(createInfo);
        }

        explicit Semaphore(const VkDevice device) {
            mDevice = device;
            Create();
        }
        ~Semaphore() {
            if (mHandle != VK_NULL_HANDLE) {
                vkDestroySemaphore(mDevice, mHandle, nullptr);
            }
            mHandle = VK_NULL_HANDLE;
            mDevice = VK_NULL_HANDLE;
        }


    };


    class GraphicsBase {
    private:
        GraphicsBase() = default;
        ~GraphicsBase() {
            if (mInstance == VK_NULL_HANDLE) {
                return;
            }
            if (mDevice != VK_NULL_HANDLE) {
                auto _ = WaitIdle();
                if (mSwapchain) {
                    ExecuteCallbacks(destroySwapchainCallbacks);
                    DestroySwapchainImageViews();
                    vkDestroySwapchainKHR(mDevice, mSwapchain, nullptr);
                }
                ExecuteCallbacks(destroyDeviceCallbacks);
                vkDestroyDevice(mDevice, nullptr);
            }
            if (mSurface != VK_NULL_HANDLE) {
                vkDestroySurfaceKHR(mInstance, mSurface, nullptr);
            }
            if (mDebugMessenger != VK_NULL_HANDLE) {
                const auto func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(
                    mInstance, "vkDestroyDebugUtilsMessengerEXT"));
                if (func) {
                    func(mInstance, mDebugMessenger, nullptr);
                }
            }
            vkDestroyInstance(mInstance, nullptr);
        }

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

        result_t CreateDebugMessenger() {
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

        result_t FindQueueFamilyIndices(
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

        SwapchainDetails mSwapchainDetails{};
        // std::vector<VkSurfaceFormatKHR> availableSurfaceFormats;

        VkSwapchainKHR mSwapchain{};
        std::vector<VkImage> mSwapchainImages;
        std::vector<VkImageView> mSwapchainImageViews;
        // 保存交换链的创建信息以便重建交换链
        VkSwapchainCreateInfoKHR mSwapchainCreateInfo{};

        std::vector<void(*)()> createSwapchainCallbacks{};
        std::vector<void(*)()> destroySwapchainCallbacks{};

        std::vector<void(*)()> createDeviceCallbacks{};
        std::vector<void(*)()> destroyDeviceCallbacks{};

        static void ExecuteCallbacks(const std::vector<void(*)()> &callbacks) {
            for (const auto& callback : callbacks) {
                callback();
            }
        }

        result_t CreateSwapchainInternal() {
            // 创建交换链
            if (const VkResult result = vkCreateSwapchainKHR(mDevice, &mSwapchainCreateInfo, nullptr, &mSwapchain); result != VK_SUCCESS) {
                std::println("[ GraphicsBase::CreateSwapchainInternal ] ERROR: Failed to create a swapchain! Error code: {}", string_VkResult(result));
                return result;
            }
            // 获取交换链图像
            uint32_t swapchainImageCount = 0;
            if (const VkResult result = vkGetSwapchainImagesKHR(mDevice, mSwapchain, &swapchainImageCount, nullptr); result != VK_SUCCESS) {
                std::println("[ GraphicsBase::CreateSwapchainInternal ] ERROR: Failed to get the swapchain images count! Error code: {}", string_VkResult(result));
                return result;
            }
            mSwapchainImages.resize(swapchainImageCount);
            if (const VkResult result = vkGetSwapchainImagesKHR(mDevice, mSwapchain, &swapchainImageCount, mSwapchainImages.data()); result != VK_SUCCESS) {
                std::println("[ GraphicsBase::CreateSwapchainInternal ] ERROR: Failed to get the swapchain images! Error code: {}", string_VkResult(result));
                return result;
            }
            // 为交换链图像创建 ImageView
            mSwapchainImageViews.resize(swapchainImageCount);
            for (auto i = 0; i < swapchainImageCount; i++) {
                const VkImageViewCreateInfo imageViewCreateInfo = {
                    .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                    .image = mSwapchainImages[i],
                    .viewType = VK_IMAGE_VIEW_TYPE_2D,
                    .format = mSwapchainCreateInfo.imageFormat,
                    .subresourceRange = {
                        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                        .baseMipLevel = 0,
                        .levelCount = 1,
                        .baseArrayLayer = 0,
                        .layerCount = 1,
                    }
                };
                if (const VkResult result = vkCreateImageView(mDevice, &imageViewCreateInfo, nullptr, &mSwapchainImageViews[i]); result != VK_SUCCESS) {
                    std::println("[ GraphicsBase::CreateSwapchainInternal ] ERROR: Failed to create a swapchain image view! Error code: {}", string_VkResult(result));
                    return result;
                }
            }
            return VK_SUCCESS;
        }

        void DestroySwapchainImageViews() {
            for (const auto& imageView : mSwapchainImageViews) {
                if (imageView == VK_NULL_HANDLE) {
                    continue;
                }
                vkDestroyImageView(mDevice, imageView, nullptr);
            }
            mSwapchainImageViews.clear();
        }

    public:

        [[nodiscard]] uint32_t ApiVersion() const {
            return apiVersion;
        }

        result_t UseLatestApiVersion() {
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

        result_t CreateInstance(const VkInstanceCreateFlags flags = 0) {
            if constexpr (ENABLE_DEBUG_MSG) {
                AddInstanceLayer("VK_LAYER_KHRONOS_validation");
                AddInstanceExtension(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
            }
            const VkApplicationInfo applicationInfo = {
                .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
                .pApplicationName = "EasyVulkan",
                .apiVersion = apiVersion,
            };
            VkInstanceCreateInfo instanceCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
                .flags = flags,
                .pApplicationInfo = &applicationInfo,
                .enabledLayerCount = static_cast<uint32_t>(mInstanceLayers.size()),
                .ppEnabledLayerNames = mInstanceLayers.data(),
                .enabledExtensionCount = static_cast<uint32_t>(mInstanceExtensions.size()),
                .ppEnabledExtensionNames = mInstanceExtensions.data(),

            };
            if constexpr (ENABLE_DEBUG_MSG) {
                VkDebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfo{};
                populateDebugMessengerCreateInfo(debugUtilsMessengerCreateInfo);
                instanceCreateInfo.pNext = &debugUtilsMessengerCreateInfo;
            }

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

        static result_t CheckInstanceLayers(std::span<const char*> layerNamesToCheck) {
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

        static result_t CheckInstanceExtensions(std::span<const char*> extensionNamesToCheck, const char* layerName = nullptr) {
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
            return mQueueFamily.graphicQueueFamily.value_or(VK_QUEUE_FAMILY_IGNORED);
        }

        [[nodiscard]] uint32_t PresentQueueFamilyIndex() const {
            return mQueueFamily.presentQueueFamily.value_or(VK_QUEUE_FAMILY_IGNORED);
        }

        [[nodiscard]] uint32_t ComputeQueueFamilyIndex() const {
            return mQueueFamily.computeQueueFamily.value_or(VK_QUEUE_FAMILY_IGNORED);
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

        result_t GetPhysicalDevices() {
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

        result_t ChoosePhysicalDevice() {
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

        result_t CreateDevice(const VkDeviceCreateFlags flags = 0) {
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
            ExecuteCallbacks(createDeviceCallbacks);
            return VK_SUCCESS;

        }

        result_t CheckDeviceExtensions(std::span<const char*> extensionNamesToCheck, const char* layerName = nullptr);

        void DeviceExtensions(const std::vector<const char*>& extensionNames) {
            mDeviceExtensions = extensionNames;
        }

        // [[nodiscard]] const VkFormat& AvailableSurfaceFormats(const uint32_t index) const {
        //     return availableSurfaceFormats[index].format;
        // }

        // [[nodiscard]] const VkColorSpaceKHR& AvailableSurfaceColorSpaceKhr(const uint32_t index) const {
        //     return availableSurfaceFormats[index].colorSpace;
        // }

        // [[nodiscard]] uint32_t AvailableSurfaceFormatCount() const {
        //     return availableSurfaceFormats.size();
        // }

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

        void AddCreateSwapchainCallback(void(*function)()) {
            createSwapchainCallbacks.push_back(function);
        }

        void AddDestroySwapchainCallback(void(*function)()) {
            destroySwapchainCallbacks.push_back(function);
        }

        void AddCreateDeviceCallback(void(*function)()) {
            createDeviceCallbacks.push_back(function);
        }

        void AddDestroyDeviceCallback(void(*function)()) {
            destroyDeviceCallbacks.push_back(function);
        }

        result_t CreateSwapchain(const bool limitFrameRate = true, const VkSwapchainCreateFlagsKHR flags = 0) {
            mSwapchainDetails.GetSwapChainDetails(mPhysicalDevice, mSurface);
            const auto minImageCount = mSwapchainDetails.GetMinImageCount();
            const auto surfaceFormat = mSwapchainDetails.ChooseSurfaceFormat();
            const auto imageExtent = mSwapchainDetails.GetImageExtent2D();
            const auto imageUsage = mSwapchainDetails.ChooseImageUsage();
            const auto compositeAlpha = mSwapchainDetails.ChooseCompositeAlpha();
            const auto presentMode = mSwapchainDetails.ChoosePresentMode(limitFrameRate);

            const VkSharingMode imageSharingMode = mQueueFamily.presentQueueFamily == mQueueFamily.graphicQueueFamily ? VK_SHARING_MODE_EXCLUSIVE : VK_SHARING_MODE_CONCURRENT;
            const uint32_t queueFamilyIndexCount = imageSharingMode == VK_SHARING_MODE_EXCLUSIVE ? 0 : 2;
            const uint32_t* pQueueFamilyIndices = imageSharingMode == VK_SHARING_MODE_EXCLUSIVE ? nullptr : new uint32_t[2]{mQueueFamily.graphicQueueFamily.value(), mQueueFamily.presentQueueFamily.value()};

            mSwapchainCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
                .flags = flags,
                .surface = mSurface,
                .minImageCount = minImageCount,
                .imageFormat = surfaceFormat.format,
                .imageColorSpace = surfaceFormat.colorSpace,
                .imageExtent = imageExtent,
                .imageArrayLayers = 1,
                .imageUsage = imageUsage,
                .imageSharingMode = imageSharingMode,
                .queueFamilyIndexCount = queueFamilyIndexCount,
                .pQueueFamilyIndices = pQueueFamilyIndices,
                .preTransform = mSwapchainDetails.GetPreTransform(),
                .compositeAlpha = compositeAlpha,
                .presentMode = presentMode,
                .clipped = VK_TRUE,
            };

            if (const VkResult result = CreateSwapchainInternal(); result != VK_SUCCESS) {
                return result;
            }
            ExecuteCallbacks(createSwapchainCallbacks);
            return VK_SUCCESS;
        }

        result_t RecreateSwapchain() {
            mSwapchainDetails.GetSwapChainDetails(mPhysicalDevice, mSurface);
            if (mSwapchainDetails.surfaceCapabilities.currentExtent.width == 0 || mSwapchainDetails.surfaceCapabilities.currentExtent.height == 0) {
                return VK_SUBOPTIMAL_KHR;
            }
            mSwapchainCreateInfo.imageExtent = mSwapchainDetails.surfaceCapabilities.currentExtent;
            mSwapchainCreateInfo.oldSwapchain = mSwapchain;
            VkResult result = vkQueueWaitIdle(mGraphicQueue);
            if (result == VK_SUCCESS && mGraphicQueue != mPresentQueue) {
                result = vkQueueWaitIdle(mPresentQueue);
            }
            if (result != VK_SUCCESS) {
                std::println("[ GraphicsBase::RecreateSwapchain ] ERROR: Failed to wait for idle queues! Error code: {}", string_VkResult(result));
                return result;
            }
            ExecuteCallbacks(destroySwapchainCallbacks);
            DestroySwapchainImageViews();
            if (result = CreateSwapchainInternal(); result != VK_SUCCESS) {
                return result;
            }
            ExecuteCallbacks(createSwapchainCallbacks);
            return VK_SUCCESS;
        }

        [[nodiscard]] result_t WaitIdle() const {
            const VkResult result = vkDeviceWaitIdle(mDevice);
            if (result != VK_SUCCESS) {
                std::println("[ GraphicsBase::WaitIdle ] ERROR: Failed to wait for idle device! Error code: {}", string_VkResult(result));
            }
            return result;
        }

        result_t RecreateDevice(const VkDeviceCreateFlags flags) {
            if (mDevice != VK_NULL_HANDLE) {
                if (const VkResult result = WaitIdle();
                    result != VK_SUCCESS && result != VK_ERROR_DEVICE_LOST) {
                    if (mSwapchain != VK_NULL_HANDLE) {
                        ExecuteCallbacks(destroySwapchainCallbacks);
                        DestroySwapchainImageViews();
                        vkDestroySwapchainKHR(mDevice, mSwapchain, nullptr);
                        mSwapchain = VK_NULL_HANDLE;
                        mSwapchainCreateInfo = {};
                    }
                    ExecuteCallbacks(destroyDeviceCallbacks);
                    vkDestroyDevice(mDevice, nullptr);
                    mDevice = VK_NULL_HANDLE;
                    }
            }
            return CreateDevice(flags);
        }

        void Terminate() {
            this->~GraphicsBase();
            mInstance = VK_NULL_HANDLE;
            mPhysicalDevice = VK_NULL_HANDLE;
            mDevice = VK_NULL_HANDLE;
            mSurface = VK_NULL_HANDLE;
            mSwapchain = VK_NULL_HANDLE;
            delete[] mSwapchainCreateInfo.pQueueFamilyIndices;
            mSwapchainCreateInfo = {};
            mDebugMessenger = VK_NULL_HANDLE;
        }

    };

}
