#pragma once

#include "Types.h"
#include <functional>
#include <memory>

namespace Quan {

class CollisionSystem;

class CombatTarget {
public:
    enum class TargetType {
        TrainingDummy,
        HeavyBag,
        SpeedBag,
        MovingTarget
    };
    
    enum class HitZone {
        Head,
        Body,
        Arms
    };
    
    struct Config {
        float maxHealth = 100.0f;
        float headMultiplier = 1.5f;
        float bodyMultiplier = 1.0f;
        float armsMultiplier = 0.5f;
        float regenRate = 0.0f;  // Health per second
        Vec3 position = Vec3(0, 1.5f, 2.0f);
        TargetType type = TargetType::TrainingDummy;
    };
    
    struct HitInfo {
        PunchData punchData;
        HitZone zone;
        float damage;
        Vec3 hitPoint;
        bool isCritical;
    };
    
    using HitCallback = std::function<void(const HitInfo&)>;
    using DeathCallback = std::function<void()>;
    
public:
    CombatTarget(const Config& config = Config{});
    ~CombatTarget();
    
    // Core functionality
    void Update(float deltaTime);
    void OnPunchHit(const PunchData& punchData, const Vec3& hitPoint);
    void TakeDamage(float damage, HitZone zone = HitZone::Body);
    void Heal(float amount);
    void Reset();
    
    // Movement (for moving targets)
    void SetPosition(const Vec3& position);
    void SetVelocity(const Vec3& velocity) { m_velocity = velocity; }
    void ApplyKnockback(const Vec3& force, float duration);
    
    // Getters
    Vec3 GetPosition() const { return m_position; }
    float GetHealth() const { return m_currentHealth; }
    float GetHealthPercentage() const { return m_currentHealth / m_config.maxHealth; }
    bool IsAlive() const { return m_currentHealth > 0; }
    TargetType GetType() const { return m_config.type; }
    uint32_t GetHitCount() const { return m_totalHits; }
    float GetLastDamage() const { return m_lastDamage; }
    
    // Collision
    void SetupColliders(CollisionSystem* collisionSystem);
    void UpdateColliders();
    
    // Callbacks
    void SetHitCallback(HitCallback callback) { m_onHit = callback; }
    void SetDeathCallback(DeathCallback callback) { m_onDeath = callback; }
    
    // Visual feedback helpers
    struct VisualState {
        Vec3 position;
        Quat rotation;
        Vec3 scale;
        Vec4 color;
        float damageFlashIntensity;
        float knockbackOffset;
    };
    VisualState GetVisualState() const;
    
private:
    HitZone DetermineHitZone(const Vec3& hitPoint) const;
    float CalculateDamage(const PunchData& punchData, HitZone zone);
    bool CheckCritical(const PunchData& punchData);
    void ProcessKnockback(float deltaTime);
    void UpdateMovement(float deltaTime);
    void Die();
    
private:
    Config m_config;
    
    // Health
    float m_currentHealth;
    float m_lastDamage = 0.0f;
    
    // Position and physics
    Vec3 m_position;
    Vec3 m_velocity{0.0f};
    Vec3 m_knockbackVelocity{0.0f};
    float m_knockbackDuration = 0.0f;
    float m_knockbackTime = 0.0f;
    
    // Visual feedback
    float m_damageFlashTime = 0.0f;
    float m_wobbleTime = 0.0f;
    Vec3 m_wobbleOffset{0.0f};
    
    // Statistics
    uint32_t m_totalHits = 0;
    uint32_t m_criticalHits = 0;
    float m_totalDamageDealt = 0.0f;
    float m_highestDamage = 0.0f;
    
    // Collision
    CollisionSystem* m_collisionSystem = nullptr;
    uint32_t m_headColliderId = 0;
    uint32_t m_bodyColliderId = 0;
    
    // Callbacks
    HitCallback m_onHit;
    DeathCallback m_onDeath;
    
    // State
    bool m_isDead = false;
    float m_timeSinceLastHit = 0.0f;
};

} // namespace Quan