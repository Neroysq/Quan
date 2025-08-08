#pragma once

#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <vector>
#include <string>
#include <memory>

namespace Quan {

class OpenXRInstance {
public:
    OpenXRInstance();
    ~OpenXRInstance();
    
    bool Initialize();
    void Shutdown();
    
    XrInstance GetInstance() const { return m_instance; }
    XrSystemId GetSystemId() const { return m_systemId; }
    XrFormFactor GetFormFactor() const { return m_formFactor; }
    
    bool IsExtensionSupported(const std::string& extension) const;
    bool IsHandTrackingSupported() const { return m_handTrackingSupported; }
    
private:
    bool CreateInstance();
    bool GetSystem();
    bool CheckExtensions();
    void LogInstanceInfo();
    
private:
    XrInstance m_instance = XR_NULL_HANDLE;
    XrSystemId m_systemId = XR_NULL_SYSTEM_ID;
    XrFormFactor m_formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    
    std::vector<std::string> m_enabledExtensions;
    std::vector<std::string> m_availableExtensions;
    
    bool m_handTrackingSupported = false;
    bool m_refreshRateSupported = false;
    
    // Extension function pointers
    PFN_xrGetSystemProperties m_pfnGetSystemProperties = nullptr;
};

} // namespace Quan