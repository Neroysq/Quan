#include "input/PunchDetector.h"
#include <algorithm>
#include <numeric>
#include <cmath>

namespace Quan {

PunchDetector::PunchDetector(Hand hand, const Config& config)
    : m_hand(hand)
    , m_config(config) {
    m_velocityHistory.resize(config.velocityHistorySize);
    m_positionHistory.resize(config.velocityHistorySize);
    m_speedHistory.resize(config.velocityHistorySize);
}

void PunchDetector::Update(const ControllerState& state, float deltaTime) {
    // Calculate velocity if not provided by OpenXR
    Vec3 velocity = state.velocity;
    if (glm::length(velocity) < 0.001f && !m_positionHistory.empty()) {
        velocity = (state.position - m_positionHistory.back()) / deltaTime;
    }
    
    m_currentVelocity = velocity;
    m_currentSpeed = glm::length(velocity);
    
    UpdateVelocityHistory(velocity);
    CalculateJerk(deltaTime);
    
    // Update position history
    m_positionHistory.push_back(state.position);
    if (m_positionHistory.size() > m_config.velocityHistorySize) {
        m_positionHistory.pop_front();
    }
    
    // Punch state machine
    if (!m_isPunching) {
        if (DetectPunchStart()) {
            m_isPunching = true;
            m_punchStartTime = std::chrono::steady_clock::now();
            m_currentPunchType = ClassifyPunch(velocity, state.angularVelocity);
            m_peakVelocity = velocity;
            m_peakSpeed = m_currentSpeed;
            
            if (m_onPunchStart) {
                PunchData data{
                    .velocity = velocity,
                    .speed = m_currentSpeed,
                    .direction = glm::normalize(velocity),
                    .hand = m_hand,
                    .type = m_currentPunchType,
                    .impactPoint = Vec3(0.0f),
                    .timestamp = m_punchStartTime,
                    .power = GetPunchPower()
                };
                m_onPunchStart(data);
            }
        }
    } else {
        // Track peak velocity during punch
        if (m_currentSpeed > m_peakSpeed) {
            m_peakSpeed = m_currentSpeed;
            m_peakVelocity = velocity;
        }
        
        // Check for punch end
        if (DetectPunchEnd()) {
            m_isPunching = false;
            
            if (m_onPunchEnd) {
                PunchData data{
                    .velocity = m_peakVelocity,
                    .speed = m_peakSpeed,
                    .direction = glm::normalize(m_peakVelocity),
                    .hand = m_hand,
                    .type = m_currentPunchType,
                    .impactPoint = Vec3(0.0f),
                    .timestamp = std::chrono::steady_clock::now(),
                    .power = GetPunchPower()
                };
                m_onPunchEnd(data);
            }
            
            // Update statistics
            m_totalPunches++;
            m_averagePunchSpeed = (m_averagePunchSpeed * (m_totalPunches - 1) + m_peakSpeed) / m_totalPunches;
            
            // Reset peak tracking
            m_peakSpeed = 0.0f;
            m_peakVelocity = Vec3(0.0f);
            m_currentPunchType = PunchType::None;
        }
    }
}

void PunchDetector::UpdateVelocityHistory(const Vec3& velocity) {
    m_velocityHistory.push_back(velocity);
    if (m_velocityHistory.size() > m_config.velocityHistorySize) {
        m_velocityHistory.pop_front();
    }
    
    m_speedHistory.push_back(glm::length(velocity));
    if (m_speedHistory.size() > m_config.velocityHistorySize) {
        m_speedHistory.pop_front();
    }
}

void PunchDetector::CalculateJerk(float deltaTime) {
    if (m_velocityHistory.size() < 3) return;
    
    // Jerk = derivative of acceleration = second derivative of velocity
    size_t size = m_velocityHistory.size();
    Vec3 accel1 = (m_velocityHistory[size-1] - m_velocityHistory[size-2]) / deltaTime;
    Vec3 accel2 = (m_velocityHistory[size-2] - m_velocityHistory[size-3]) / deltaTime;
    Vec3 jerk = (accel1 - accel2) / deltaTime;
    
    m_currentJerk = glm::length(jerk);
}

PunchType PunchDetector::ClassifyPunch(const Vec3& velocity, const Vec3& angularVelocity) {
    // Transform velocity to local hand space (simplified - would need proper transform)
    // For now, use world space classification
    
    float forward = velocity.z;  // Forward/back
    float lateral = std::abs(velocity.x);  // Side to side
    float vertical = velocity.y;  // Up/down
    
    // Uppercut: strong upward component
    if (vertical > forward * 0.7f && vertical > 1.0f) {
        return PunchType::Uppercut;
    }
    
    // Hook: strong lateral component with rotation
    if (lateral > forward * 1.2f && glm::length(angularVelocity) > 2.0f) {
        return PunchType::Hook;
    }
    
    // Jab (left hand) or Cross (right hand): primarily forward
    if (forward > lateral) {
        return (m_hand == Hand::Left) ? PunchType::Jab : PunchType::Cross;
    }
    
    return PunchType::Jab;  // Default
}

float PunchDetector::CalculatePunchPower(float speed, float jerk, const Vec3& angularVelocity) {
    // Normalize speed component (0-1)
    float speedPower = std::min(speed / m_config.maxPunchVelocity, 1.0f);
    
    // Jerk contribution (sharp acceleration)
    float jerkPower = std::min(jerk / 100.0f, 1.0f) * 0.3f;
    
    // Angular velocity contribution (rotation adds power)
    float rotationPower = std::min(glm::length(angularVelocity) / 10.0f, 1.0f) * m_config.angularVelocityWeight;
    
    return std::min(speedPower + jerkPower + rotationPower, 1.0f);
}

bool PunchDetector::DetectPunchStart() {
    // Multiple criteria for punch detection
    bool velocityThresholdMet = m_currentSpeed >= m_config.punchThresholdVelocity;
    bool jerkThresholdMet = m_currentJerk >= m_config.jerkThreshold;
    
    // Look for acceleration pattern (speed increasing)
    bool accelerating = false;
    if (m_speedHistory.size() >= 3) {
        size_t size = m_speedHistory.size();
        accelerating = m_speedHistory[size-1] > m_speedHistory[size-2] &&
                      m_speedHistory[size-2] > m_speedHistory[size-3];
    }
    
    return velocityThresholdMet && (jerkThresholdMet || accelerating);
}

bool PunchDetector::DetectPunchEnd() {
    // Punch ends when velocity drops below threshold
    bool velocityBelowThreshold = m_currentSpeed < m_config.punchEndVelocity;
    
    // Or if punch has been going for too long
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration<float>(now - m_punchStartTime).count();
    bool tooLong = duration > m_config.maximumPunchDuration;
    
    return velocityBelowThreshold || tooLong;
}

float PunchDetector::GetPunchPower() const {
    return CalculatePunchPower(m_peakSpeed, m_currentJerk, Vec3(0.0f));  // TODO: pass angular velocity
}

float PunchDetector::GetAccuracy() const {
    // Calculate based on velocity consistency during punch
    if (m_velocityHistory.size() < 3) return 0.0f;
    
    // Calculate variance in direction
    Vec3 avgDirection(0.0f);
    for (const auto& vel : m_velocityHistory) {
        if (glm::length(vel) > 0.1f) {
            avgDirection += glm::normalize(vel);
        }
    }
    avgDirection = glm::normalize(avgDirection);
    
    float consistency = 0.0f;
    for (const auto& vel : m_velocityHistory) {
        if (glm::length(vel) > 0.1f) {
            consistency += glm::dot(glm::normalize(vel), avgDirection);
        }
    }
    
    return consistency / m_velocityHistory.size();
}

Vec3 PunchDetector::GetPredictedImpactPoint(float timeAhead) const {
    if (!m_isPunching || m_positionHistory.empty()) {
        return Vec3(0.0f);
    }
    
    // Simple linear prediction
    return m_positionHistory.back() + m_currentVelocity * timeAhead;
}

} // namespace Quan