#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <chrono>
#include <cstdint>

namespace Quan {

using Vec3 = glm::vec3;
using Vec4 = glm::vec4;
using Quat = glm::quat;
using Mat4 = glm::mat4;
using TimePoint = std::chrono::steady_clock::time_point;

enum class Hand {
    Left = 0,
    Right = 1
};

enum class PunchType {
    None,
    Jab,
    Cross,
    Hook,
    Uppercut
};

struct PunchData {
    Vec3 velocity;
    float speed;
    Vec3 direction;
    Hand hand;
    PunchType type;
    Vec3 impactPoint;
    TimePoint timestamp;
    float power;  // 0.0 - 1.0 normalized
};

struct ControllerState {
    Vec3 position;
    Quat orientation;
    Vec3 velocity;
    Vec3 angularVelocity;
    bool triggerPressed;
    float triggerValue;
    bool gripPressed;
    float gripValue;
    TimePoint lastUpdate;
};

struct HapticEvent {
    Hand hand;
    float amplitude;     // 0.0 - 1.0
    float frequency;     // Hz
    float duration;      // seconds
};

struct CollisionInfo {
    Vec3 point;
    Vec3 normal;
    float penetration;
    uint32_t targetId;
};

} // namespace Quan