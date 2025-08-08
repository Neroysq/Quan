#pragma once

#include "Types.h"
#include <openxr/openxr.h>
#include <queue>
#include <array>
#include <memory>

namespace Quan {

class HapticManager {
public:
    struct HapticPattern {
        float amplitude;      // 0.0 - 1.0
        float frequency;      // Hz (typically 0-320Hz for Quest)
        float duration;       // seconds
        
        // For advanced haptics (Quest Pro/3)
        std::vector<float> amplitudeEnvelope;  // Amplitude over time
        std::vector<uint8_t> pcmData;          // Raw PCM audio for haptics
    };
    
    enum class HapticType {
        LightTap,
        MediumHit,
        HeavyImpact,
        Critical,
        Blocked,
        Combo,
        Custom
    };
    
public:
    HapticManager();
    ~HapticManager();
    
    bool Initialize(XrInstance instance, XrSession session);
    void Shutdown();
    
    // Basic haptic trigger
    void TriggerHaptic(Hand hand, float amplitude, float duration);
    void TriggerHaptic(const HapticEvent& event);
    
    // Pattern-based haptics
    void TriggerPattern(Hand hand, HapticType type);
    void TriggerCustomPattern(Hand hand, const HapticPattern& pattern);
    
    // Advanced haptics for punch impacts
    void TriggerPunchImpact(const PunchData& punchData);
    void TriggerComboHaptic(Hand hand, int comboCount);
    void TriggerBlockedHaptic(Hand hand);
    
    // Update haptic queue (call each frame)
    void Update(float deltaTime);
    
    // Set global haptic intensity multiplier (for settings)
    void SetIntensityMultiplier(float multiplier) { m_intensityMultiplier = multiplier; }
    
private:
    struct QueuedHaptic {
        Hand hand;
        HapticPattern pattern;
        float startTime;
        bool isPlaying;
    };
    
    void ProcessHapticQueue();
    void PlayHaptic(Hand hand, const HapticPattern& pattern);
    void StopHaptic(Hand hand);
    
    HapticPattern GetPatternForType(HapticType type) const;
    HapticPattern GeneratePunchPattern(const PunchData& data) const;
    
private:
    XrInstance m_instance = XR_NULL_HANDLE;
    XrSession m_session = XR_NULL_HANDLE;
    
    // Action handles for haptics
    std::array<XrAction, 2> m_hapticActions;  // Left, Right
    XrActionSet m_actionSet = XR_NULL_HANDLE;
    
    // Haptic queue for complex patterns
    std::queue<QueuedHaptic> m_hapticQueue;
    std::array<bool, 2> m_isHapticActive;
    std::array<float, 2> m_hapticEndTime;
    
    // Settings
    float m_intensityMultiplier = 1.0f;
    bool m_advancedHapticsSupported = false;
    
    // Extension functions (if available)
    PFN_xrApplyHapticFeedback m_pfnApplyHapticFeedback = nullptr;
    PFN_xrStopHapticFeedback m_pfnStopHapticFeedback = nullptr;
    
    // Timing
    float m_currentTime = 0.0f;
};

} // namespace Quan