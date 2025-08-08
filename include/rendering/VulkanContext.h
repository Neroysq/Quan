#pragma once

#include <vulkan/vulkan.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <vector>
#include <memory>
#include "Types.h"

namespace Quan {

class VulkanContext {
public:
    struct Config {
        bool enableValidation = true;
        uint32_t maxFramesInFlight = 2;
        VkFormat preferredSwapchainFormat = VK_FORMAT_R8G8B8A8_SRGB;
    };
    
    struct SwapchainImage {
        VkImage image;
        VkImageView imageView;
        VkFramebuffer framebuffer;
    };
    
public:
    VulkanContext(const Config& config = Config{});
    ~VulkanContext();
    
    bool Initialize(XrInstance xrInstance, XrSystemId systemId);
    void Shutdown();
    
    // Getters
    VkInstance GetInstance() const { return m_instance; }
    VkPhysicalDevice GetPhysicalDevice() const { return m_physicalDevice; }
    VkDevice GetDevice() const { return m_device; }
    VkQueue GetGraphicsQueue() const { return m_graphicsQueue; }
    VkCommandPool GetCommandPool() const { return m_commandPool; }
    VkRenderPass GetRenderPass() const { return m_renderPass; }
    uint32_t GetGraphicsQueueFamily() const { return m_graphicsQueueFamily; }
    
    // Frame management
    VkCommandBuffer BeginFrame(uint32_t frameIndex);
    void EndFrame(uint32_t frameIndex);
    
    // Swapchain management
    bool CreateSwapchain(XrSession session, uint32_t width, uint32_t height);
    void DestroySwapchain();
    std::vector<SwapchainImage>& GetSwapchainImages() { return m_swapchainImages; }
    
private:
    bool CreateInstance();
    bool SelectPhysicalDevice();
    bool CreateLogicalDevice();
    bool CreateRenderPass();
    bool CreateCommandPool();
    bool CreateCommandBuffers();
    bool CreateSyncObjects();
    
    // Helpers
    bool CheckValidationLayerSupport();
    std::vector<const char*> GetRequiredExtensions();
    uint32_t FindQueueFamily(VkPhysicalDevice device);
    VkFormat FindDepthFormat();
    
private:
    Config m_config;
    
    // Core Vulkan objects
    VkInstance m_instance = VK_NULL_HANDLE;
    VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
    VkDevice m_device = VK_NULL_HANDLE;
    VkQueue m_graphicsQueue = VK_NULL_HANDLE;
    uint32_t m_graphicsQueueFamily = 0;
    
    // Rendering objects
    VkRenderPass m_renderPass = VK_NULL_HANDLE;
    VkCommandPool m_commandPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> m_commandBuffers;
    
    // Swapchain
    VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
    std::vector<SwapchainImage> m_swapchainImages;
    VkFormat m_swapchainFormat;
    VkExtent2D m_swapchainExtent;
    
    // Synchronization
    std::vector<VkSemaphore> m_imageAvailableSemaphores;
    std::vector<VkSemaphore> m_renderFinishedSemaphores;
    std::vector<VkFence> m_inFlightFences;
    uint32_t m_currentFrame = 0;
    
    // Debug
    VkDebugUtilsMessengerEXT m_debugMessenger = VK_NULL_HANDLE;
    
    // OpenXR integration
    XrGraphicsBindingVulkanKHR m_graphicsBinding{XR_TYPE_GRAPHICS_BINDING_VULKAN_KHR};
};

} // namespace Quan