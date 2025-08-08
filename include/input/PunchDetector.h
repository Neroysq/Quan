#pragma once

#include "Types.h"
#include <deque>
#include <functional>
#include <array>

namespace Quan {

class PunchDetector {
public:
    struct Config {
        float punchThresholdVelocity = 2.0f;      // m/s
        float maxPunchVelocity = 10.0f;           // m/s
        float punchEndVelocity = 1.0f;            // m/s
        size_t velocityHistorySize = 10;          // samples
        float sampleRate = 90.0f;                 // Hz
        
        // Advanced detection parameters
        float jerkThreshold = 50.0f;              // m/s³
        float angularVelocityWeight = 0.2f;       // contribution to punch detection
        float minimumPunchDuration = 0.05f;       // seconds
        float maximumPunchDuration = 0.5f;        // seconds
    };
    
    using PunchCallback = std::function<void(const PunchData&)>;
    
public:
    PunchDetector(Hand hand, const Config& config = Config{});
    
    void Update(const ControllerState& state, float deltaTime);
    void SetPunchStartCallback(PunchCallback callback) { m_onPunchStart = callback; }
    void SetPunchEndCallback(PunchCallback callback) { m_onPunchEnd = callback; }
    void SetPunchConnectCallback(PunchCallback callback) { m_onPunchConnect = callback; }
    
    float GetCurrentSpeed() const { return m_currentSpeed; }
    bool IsPunching() const { return m_isPunching; }
    PunchType GetCurrentPunchType() const { return m_currentPunchType; }
    
    // Advanced metrics
    float GetPunchPower() const;
    float GetAccuracy() const;
    Vec3 GetPredictedImpactPoint(float timeAhead = 0.1f) const;
    
private:
    void UpdateVelocityHistory(const Vec3& velocity);
    void CalculateJerk(float deltaTime);
    PunchType ClassifyPunch(const Vec3& velocity, const Vec3& angularVelocity);
    float CalculatePunchPower(float speed, float jerk, const Vec3& angularVelocity);
    bool DetectPunchStart();
    bool DetectPunchEnd();
    void AnalyzePunchTrajectory();
    
private:
    Hand m_hand;
    Config m_config;
    
    // State tracking
    bool m_isPunching = false;
    PunchType m_currentPunchType = PunchType::None;
    TimePoint m_punchStartTime;
    float m_currentSpeed = 0.0f;
    Vec3 m_currentVelocity{0.0f};
    
    // History buffers for analysis
    std::deque<Vec3> m_velocityHistory;
    std::deque<Vec3> m_positionHistory;
    std::deque<float> m_speedHistory;
    std::array<Vec3, 3> m_jerkBuffer;  // For jerk calculation
    
    // Motion analysis
    Vec3 m_peakVelocity{0.0f};
    float m_peakSpeed = 0.0f;
    float m_currentJerk = 0.0f;
    Vec3 m_punchDirection{0.0f};
    
    // Callbacks
    PunchCallback m_onPunchStart;
    PunchCallback m_onPunchEnd;
    PunchCallback m_onPunchConnect;
    
    // Statistics
    uint32_t m_totalPunches = 0;
    float m_averagePunchSpeed = 0.0f;
};

} // namespace Quan