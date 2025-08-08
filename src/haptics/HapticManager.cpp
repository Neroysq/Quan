#include "haptics/HapticManager.h"
#include <spdlog/spdlog.h>
#include <algorithm>
#include <cmath>

namespace Quan {

HapticManager::HapticManager() {
    m_isHapticActive.fill(false);
    m_hapticEndTime.fill(0.0f);
}

HapticManager::~HapticManager() {
    Shutdown();
}

bool HapticManager::Initialize(XrInstance instance, XrSession session) {
    m_instance = instance;
    m_session = session;
    
    // Get haptic function pointers
    xrGetInstanceProcAddr(instance, "xrApplyHapticFeedback",
                         reinterpret_cast<PFN_xrVoidFunction*>(&m_pfnApplyHapticFeedback));
    xrGetInstanceProcAddr(instance, "xrStopHapticFeedback",
                         reinterpret_cast<PFN_xrVoidFunction*>(&m_pfnStopHapticFeedback));
    
    if (!m_pfnApplyHapticFeedback || !m_pfnStopHapticFeedback) {
        spdlog::error("Failed to get haptic function pointers");
        return false;
    }
    
    // Create action set for haptics
    XrActionSetCreateInfo actionSetInfo{XR_TYPE_ACTION_SET_CREATE_INFO};
    strcpy(actionSetInfo.actionSetName, "haptics");
    strcpy(actionSetInfo.localizedActionSetName, "Haptics");
    actionSetInfo.priority = 0;
    
    if (xrCreateActionSet(m_instance, &actionSetInfo, &m_actionSet) != XR_SUCCESS) {
        spdlog::error("Failed to create haptic action set");
        return false;
    }
    
    // Create haptic actions for each hand
    const char* handNames[] = {"left", "right"};
    for (int i = 0; i < 2; i++) {
        XrActionCreateInfo actionInfo{XR_TYPE_ACTION_CREATE_INFO};
        actionInfo.actionType = XR_ACTION_TYPE_VIBRATION_OUTPUT;
        sprintf(actionInfo.actionName, "haptic_%s", handNames[i]);
        sprintf(actionInfo.localizedActionName, "Haptic %s", handNames[i]);
        
        if (xrCreateAction(m_actionSet, &actionInfo, &m_hapticActions[i]) != XR_SUCCESS) {
            spdlog::error("Failed to create haptic action for {} hand", handNames[i]);
            return false;
        }
    }
    
    spdlog::info("Haptic manager initialized");
    return true;
}

void HapticManager::Shutdown() {
    // Stop all active haptics
    for (int i = 0; i < 2; i++) {
        if (m_isHapticActive[i]) {
            StopHaptic(static_cast<Hand>(i));
        }
    }
    
    // Destroy OpenXR resources
    for (auto& action : m_hapticActions) {
        if (action != XR_NULL_HANDLE) {
            xrDestroyAction(action);
            action = XR_NULL_HANDLE;
        }
    }
    
    if (m_actionSet != XR_NULL_HANDLE) {
        xrDestroyActionSet(m_actionSet);
        m_actionSet = XR_NULL_HANDLE;
    }
}

void HapticManager::TriggerHaptic(Hand hand, float amplitude, float duration) {
    HapticEvent event;
    event.hand = hand;
    event.amplitude = amplitude * m_intensityMultiplier;
    event.frequency = 200.0f;  // Default frequency
    event.duration = duration;
    
    TriggerHaptic(event);
}

void HapticManager::TriggerHaptic(const HapticEvent& event) {
    HapticPattern pattern;
    pattern.amplitude = std::clamp(event.amplitude * m_intensityMultiplier, 0.0f, 1.0f);
    pattern.frequency = event.frequency;
    pattern.duration = event.duration;
    
    PlayHaptic(event.hand, pattern);
}

void HapticManager::TriggerPattern(Hand hand, HapticType type) {
    HapticPattern pattern = GetPatternForType(type);
    PlayHaptic(hand, pattern);
}

void HapticManager::TriggerCustomPattern(Hand hand, const HapticPattern& pattern) {
    QueuedHaptic queued;
    queued.hand = hand;
    queued.pattern = pattern;
    queued.startTime = m_currentTime;
    queued.isPlaying = false;
    
    m_hapticQueue.push(queued);
}

void HapticManager::TriggerPunchImpact(const PunchData& punchData) {
    HapticPattern pattern = GeneratePunchPattern(punchData);
    PlayHaptic(punchData.hand, pattern);
    
    // Add subtle feedback to opposite hand for heavy hits
    if (punchData.power > 0.8f) {
        Hand oppositeHand = (punchData.hand == Hand::Left) ? Hand::Right : Hand::Left;
        HapticPattern echo;
        echo.amplitude = pattern.amplitude * 0.2f;
        echo.frequency = pattern.frequency;
        echo.duration = pattern.duration * 0.5f;
        
        // Delay the echo slightly
        QueuedHaptic queued;
        queued.hand = oppositeHand;
        queued.pattern = echo;
        queued.startTime = m_currentTime + 0.05f;  // 50ms delay
        queued.isPlaying = false;
        m_hapticQueue.push(queued);
    }
}

void HapticManager::TriggerComboHaptic(Hand hand, int comboCount) {
    // Create rhythmic pattern based on combo count
    float baseAmplitude = 0.3f + std::min(comboCount * 0.1f, 0.7f);
    
    for (int i = 0; i < std::min(comboCount, 5); i++) {
        QueuedHaptic queued;
        queued.hand = hand;
        queued.pattern.amplitude = baseAmplitude * (1.0f - i * 0.15f);
        queued.pattern.frequency = 250.0f + i * 20.0f;
        queued.pattern.duration = 0.05f;
        queued.startTime = m_currentTime + i * 0.08f;
        queued.isPlaying = false;
        
        m_hapticQueue.push(queued);
    }
}

void HapticManager::TriggerBlockedHaptic(Hand hand) {
    // Sharp, jarring feedback for blocked hits
    HapticPattern pattern;
    pattern.amplitude = 0.4f;
    pattern.frequency = 100.0f;  // Lower frequency for "thud"
    pattern.duration = 0.05f;
    
    PlayHaptic(hand, pattern);
}

void HapticManager::Update(float deltaTime) {
    m_currentTime += deltaTime;
    
    // Process haptic queue
    ProcessHapticQueue();
    
    // Stop expired haptics
    for (int i = 0; i < 2; i++) {
        if (m_isHapticActive[i] && m_currentTime >= m_hapticEndTime[i]) {
            StopHaptic(static_cast<Hand>(i));
        }
    }
}

void HapticManager::ProcessHapticQueue() {
    while (!m_hapticQueue.empty()) {
        QueuedHaptic& queued = m_hapticQueue.front();
        
        if (m_currentTime >= queued.startTime) {
            PlayHaptic(queued.hand, queued.pattern);
            m_hapticQueue.pop();
        } else {
            break;  // Queue is time-ordered
        }
    }
}

void HapticManager::PlayHaptic(Hand hand, const HapticPattern& pattern) {
    if (!m_pfnApplyHapticFeedback || !m_session) return;
    
    int handIndex = static_cast<int>(hand);
    
    // Stop current haptic if playing
    if (m_isHapticActive[handIndex]) {
        StopHaptic(hand);
    }
    
    XrHapticVibration vibration{XR_TYPE_HAPTIC_VIBRATION};
    vibration.amplitude = pattern.amplitude;
    vibration.frequency = pattern.frequency;
    vibration.duration = static_cast<XrDuration>(pattern.duration * 1e9);  // Convert to nanoseconds
    
    XrHapticActionInfo hapticInfo{XR_TYPE_HAPTIC_ACTION_INFO};
    hapticInfo.action = m_hapticActions[handIndex];
    
    XrResult result = m_pfnApplyHapticFeedback(m_session, &hapticInfo, 
                                               reinterpret_cast<XrHapticBaseHeader*>(&vibration));
    
    if (result == XR_SUCCESS) {
        m_isHapticActive[handIndex] = true;
        m_hapticEndTime[handIndex] = m_currentTime + pattern.duration;
        
        spdlog::debug("Haptic triggered - Hand: {}, Amplitude: {:.2f}, Duration: {:.2f}s",
                     handIndex, pattern.amplitude, pattern.duration);
    }
}

void HapticManager::StopHaptic(Hand hand) {
    if (!m_pfnStopHapticFeedback || !m_session) return;
    
    int handIndex = static_cast<int>(hand);
    
    XrHapticActionInfo hapticInfo{XR_TYPE_HAPTIC_ACTION_INFO};
    hapticInfo.action = m_hapticActions[handIndex];
    
    m_pfnStopHapticFeedback(m_session, &hapticInfo);
    m_isHapticActive[handIndex] = false;
}

HapticManager::HapticPattern HapticManager::GetPatternForType(HapticType type) const {
    HapticPattern pattern;
    
    switch (type) {
        case HapticType::LightTap:
            pattern.amplitude = 0.3f;
            pattern.frequency = 200.0f;
            pattern.duration = 0.05f;
            break;
            
        case HapticType::MediumHit:
            pattern.amplitude = 0.6f;
            pattern.frequency = 250.0f;
            pattern.duration = 0.1f;
            break;
            
        case HapticType::HeavyImpact:
            pattern.amplitude = 1.0f;
            pattern.frequency = 300.0f;
            pattern.duration = 0.15f;
            break;
            
        case HapticType::Critical:
            pattern.amplitude = 1.0f;
            pattern.frequency = 320.0f;
            pattern.duration = 0.25f;
            break;
            
        case HapticType::Blocked:
            pattern.amplitude = 0.4f;
            pattern.frequency = 100.0f;
            pattern.duration = 0.05f;
            break;
            
        case HapticType::Combo:
            pattern.amplitude = 0.5f;
            pattern.frequency = 280.0f;
            pattern.duration = 0.08f;
            break;
            
        default:
            pattern.amplitude = 0.5f;
            pattern.frequency = 200.0f;
            pattern.duration = 0.1f;
            break;
    }
    
    pattern.amplitude *= m_intensityMultiplier;
    return pattern;
}

HapticManager::HapticPattern HapticManager::GeneratePunchPattern(const PunchData& data) const {
    HapticPattern pattern;
    
    // Base amplitude from punch power
    pattern.amplitude = 0.3f + data.power * 0.7f;
    
    // Frequency based on punch type
    switch (data.type) {
        case PunchType::Jab:
            pattern.frequency = 200.0f;
            pattern.duration = 0.08f;
            break;
            
        case PunchType::Cross:
            pattern.frequency = 250.0f;
            pattern.duration = 0.12f;
            pattern.amplitude *= 1.1f;
            break;
            
        case PunchType::Hook:
            pattern.frequency = 280.0f;
            pattern.duration = 0.10f;
            break;
            
        case PunchType::Uppercut:
            pattern.frequency = 320.0f;
            pattern.duration = 0.15f;
            pattern.amplitude *= 1.2f;
            break;
            
        default:
            pattern.frequency = 200.0f;
            pattern.duration = 0.1f;
            break;
    }
    
    // Adjust for speed
    float speedMultiplier = std::min(data.speed / 8.0f, 1.5f);
    pattern.amplitude *= speedMultiplier;
    
    // Clamp and apply global multiplier
    pattern.amplitude = std::clamp(pattern.amplitude * m_intensityMultiplier, 0.0f, 1.0f);
    
    return pattern;
}

} // namespace Quan