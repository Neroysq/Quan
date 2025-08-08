#include "core/OpenXRInstance.h"
#include <spdlog/spdlog.h>
#include <algorithm>
#include <cstring>

namespace Quan {

OpenXRInstance::OpenXRInstance() {
}

OpenXRInstance::~OpenXRInstance() {
    Shutdown();
}

bool OpenXRInstance::Initialize() {
    if (!CheckExtensions()) {
        return false;
    }
    
    if (!CreateInstance()) {
        return false;
    }
    
    if (!GetSystem()) {
        return false;
    }
    
    LogInstanceInfo();
    return true;
}

void OpenXRInstance::Shutdown() {
    if (m_instance != XR_NULL_HANDLE) {
        xrDestroyInstance(m_instance);
        m_instance = XR_NULL_HANDLE;
    }
}

bool OpenXRInstance::CheckExtensions() {
    uint32_t extensionCount = 0;
    xrEnumerateInstanceExtensionProperties(nullptr, 0, &extensionCount, nullptr);
    
    std::vector<XrExtensionProperties> extensions(extensionCount, {XR_TYPE_EXTENSION_PROPERTIES});
    xrEnumerateInstanceExtensionProperties(nullptr, extensionCount, &extensionCount, extensions.data());
    
    m_availableExtensions.clear();
    for (const auto& ext : extensions) {
        m_availableExtensions.push_back(ext.extensionName);
        spdlog::debug("Available extension: {}", ext.extensionName);
    }
    
    // Required extensions
    std::vector<std::string> requiredExtensions = {
        "XR_KHR_opengl_enable",  // For OpenGL (fallback from Vulkan for simplicity)
        
        #ifdef PLATFORM_QUEST
        "XR_KHR_android_create_instance",
        #endif
    };
    
    // Optional extensions we want if available
    std::vector<std::string> optionalExtensions = {
        "XR_EXT_hand_tracking",
        "XR_FB_display_refresh_rate",
        "XR_EXT_performance_settings",
        "XR_FB_haptic_amplitude_envelope",
        "XR_FB_haptic_pcm"
    };
    
    // Check required extensions
    for (const auto& req : requiredExtensions) {
        if (!IsExtensionSupported(req)) {
            spdlog::error("Required extension {} not supported", req);
            return false;
        }
        m_enabledExtensions.push_back(req);
    }
    
    // Enable optional extensions if available
    for (const auto& opt : optionalExtensions) {
        if (IsExtensionSupported(opt)) {
            m_enabledExtensions.push_back(opt);
            spdlog::info("Enabling optional extension: {}", opt);
            
            if (opt == "XR_EXT_hand_tracking") {
                m_handTrackingSupported = true;
            } else if (opt == "XR_FB_display_refresh_rate") {
                m_refreshRateSupported = true;
            }
        }
    }
    
    return true;
}

bool OpenXRInstance::CreateInstance() {
    XrApplicationInfo appInfo = {};
    std::strcpy(appInfo.applicationName, "Quan VR");
    appInfo.applicationVersion = XR_MAKE_VERSION(0, 1, 0);
    std::strcpy(appInfo.engineName, "Quan Native");
    appInfo.engineVersion = XR_MAKE_VERSION(0, 1, 0);
    appInfo.apiVersion = XR_CURRENT_API_VERSION;
    
    std::vector<const char*> enabledExts;
    for (const auto& ext : m_enabledExtensions) {
        enabledExts.push_back(ext.c_str());
    }
    
    XrInstanceCreateInfo createInfo = {XR_TYPE_INSTANCE_CREATE_INFO};
    createInfo.applicationInfo = appInfo;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(enabledExts.size());
    createInfo.enabledExtensionNames = enabledExts.data();
    
    #ifdef PLATFORM_QUEST
    XrInstanceCreateInfoAndroidKHR androidInfo = {XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR};
    // androidInfo.applicationVM = // Set from JNI
    // androidInfo.applicationActivity = // Set from JNI
    createInfo.next = &androidInfo;
    #endif
    
    XrResult result = xrCreateInstance(&createInfo, &m_instance);
    if (XR_FAILED(result)) {
        spdlog::error("Failed to create OpenXR instance: {}", result);
        return false;
    }
    
    // Get function pointers for extensions
    xrGetInstanceProcAddr(m_instance, "xrGetSystemProperties", 
                         reinterpret_cast<PFN_xrVoidFunction*>(&m_pfnGetSystemProperties));
    
    spdlog::info("OpenXR instance created successfully");
    return true;
}

bool OpenXRInstance::GetSystem() {
    XrSystemGetInfo systemInfo = {XR_TYPE_SYSTEM_GET_INFO};
    systemInfo.formFactor = m_formFactor;
    
    XrResult result = xrGetSystem(m_instance, &systemInfo, &m_systemId);
    if (XR_FAILED(result)) {
        spdlog::error("Failed to get OpenXR system: {}", result);
        return false;
    }
    
    spdlog::info("OpenXR system acquired");
    return true;
}

void OpenXRInstance::LogInstanceInfo() {
    XrSystemProperties systemProps = {XR_TYPE_SYSTEM_PROPERTIES};
    
    if (m_pfnGetSystemProperties) {
        m_pfnGetSystemProperties(m_instance, m_systemId, &systemProps);
        
        spdlog::info("System: {}", systemProps.systemName);
        spdlog::info("Vendor ID: {}", systemProps.vendorId);
        spdlog::info("Max swapchain dimensions: {}x{}", 
                    systemProps.graphicsProperties.maxSwapchainImageWidth,
                    systemProps.graphicsProperties.maxSwapchainImageHeight);
        spdlog::info("Max layers: {}", systemProps.graphicsProperties.maxLayerCount);
    }
}

bool OpenXRInstance::IsExtensionSupported(const std::string& extension) const {
    return std::find(m_availableExtensions.begin(), 
                    m_availableExtensions.end(), 
                    extension) != m_availableExtensions.end();
}

} // namespace Quan