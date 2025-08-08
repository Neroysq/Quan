#include "combat/CombatTarget.h"
#include "physics/CollisionSystem.h"
#include <spdlog/spdlog.h>
#include <algorithm>
#include <cmath>

namespace Quan {

CombatTarget::CombatTarget(const Config& config)
    : m_config(config)
    , m_currentHealth(config.maxHealth)
    , m_position(config.position) {
    
    spdlog::info("Combat target created at ({:.2f}, {:.2f}, {:.2f}) with {} health",
                m_position.x, m_position.y, m_position.z, m_currentHealth);
}

CombatTarget::~CombatTarget() {
    if (m_collisionSystem) {
        if (m_headColliderId) m_collisionSystem->RemoveCollider(m_headColliderId);
        if (m_bodyColliderId) m_collisionSystem->RemoveCollider(m_bodyColliderId);
    }
}

void CombatTarget::Update(float deltaTime) {
    if (m_isDead) return;
    
    // Update timers
    m_timeSinceLastHit += deltaTime;
    
    // Process knockback
    ProcessKnockback(deltaTime);
    
    // Update movement (for moving targets)
    if (m_config.type == TargetType::MovingTarget) {
        UpdateMovement(deltaTime);
    }
    
    // Health regeneration
    if (m_config.regenRate > 0 && m_currentHealth < m_config.maxHealth) {
        Heal(m_config.regenRate * deltaTime);
    }
    
    // Update visual effects
    if (m_damageFlashTime > 0) {
        m_damageFlashTime -= deltaTime;
    }
    
    // Wobble effect after hit
    if (m_wobbleTime > 0) {
        m_wobbleTime -= deltaTime;
        float wobbleIntensity = m_wobbleTime * 2.0f;
        m_wobbleOffset = Vec3(
            std::sin(m_wobbleTime * 30.0f) * wobbleIntensity * 0.05f,
            0,
            std::cos(m_wobbleTime * 30.0f) * wobbleIntensity * 0.05f
        );
    } else {
        m_wobbleOffset = Vec3(0.0f);
    }
    
    // Update colliders if they exist
    UpdateColliders();
}

void CombatTarget::OnPunchHit(const PunchData& punchData, const Vec3& hitPoint) {
    if (m_isDead) return;
    
    HitZone zone = DetermineHitZone(hitPoint);
    float damage = CalculateDamage(punchData, zone);
    bool isCritical = CheckCritical(punchData);
    
    if (isCritical) {
        damage *= 2.0f;
        m_criticalHits++;
        spdlog::info("CRITICAL HIT! Damage: {:.1f}", damage);
    }
    
    // Apply damage
    TakeDamage(damage, zone);
    
    // Visual feedback
    m_damageFlashTime = 0.1f;
    m_wobbleTime = 0.3f;
    
    // Apply knockback based on punch power and direction
    float knockbackForce = punchData.power * 2.0f;
    if (isCritical) knockbackForce *= 1.5f;
    
    Vec3 knockbackDir = punchData.direction;
    knockbackDir.y *= 0.5f;  // Reduce vertical knockback
    ApplyKnockback(knockbackDir * knockbackForce, 0.3f);
    
    // Statistics
    m_totalHits++;
    m_totalDamageDealt += damage;
    m_lastDamage = damage;
    if (damage > m_highestDamage) {
        m_highestDamage = damage;
    }
    
    // Trigger callback
    if (m_onHit) {
        HitInfo info{
            .punchData = punchData,
            .zone = zone,
            .damage = damage,
            .hitPoint = hitPoint,
            .isCritical = isCritical
        };
        m_onHit(info);
    }
    
    m_timeSinceLastHit = 0.0f;
    
    spdlog::debug("Target hit - Zone: {}, Damage: {:.1f}, Health: {:.1f}/{:.1f}",
                 static_cast<int>(zone), damage, m_currentHealth, m_config.maxHealth);
}

void CombatTarget::TakeDamage(float damage, HitZone zone) {
    m_currentHealth = std::max(0.0f, m_currentHealth - damage);
    
    if (m_currentHealth <= 0 && !m_isDead) {
        Die();
    }
}

void CombatTarget::Heal(float amount) {
    m_currentHealth = std::min(m_config.maxHealth, m_currentHealth + amount);
}

void CombatTarget::Reset() {
    m_currentHealth = m_config.maxHealth;
    m_isDead = false;
    m_position = m_config.position;
    m_velocity = Vec3(0.0f);
    m_knockbackVelocity = Vec3(0.0f);
    m_knockbackDuration = 0.0f;
    m_knockbackTime = 0.0f;
    m_damageFlashTime = 0.0f;
    m_wobbleTime = 0.0f;
    m_wobbleOffset = Vec3(0.0f);
    
    // Reset statistics
    m_totalHits = 0;
    m_criticalHits = 0;
    m_totalDamageDealt = 0.0f;
    m_highestDamage = 0.0f;
    m_lastDamage = 0.0f;
    
    spdlog::info("Combat target reset");
}

void CombatTarget::SetPosition(const Vec3& position) {
    m_position = position;
    UpdateColliders();
}

void CombatTarget::ApplyKnockback(const Vec3& force, float duration) {
    m_knockbackVelocity = force;
    m_knockbackDuration = duration;
    m_knockbackTime = 0.0f;
}

CombatTarget::HitZone CombatTarget::DetermineHitZone(const Vec3& hitPoint) const {
    float relativeHeight = hitPoint.y - m_position.y;
    
    if (relativeHeight > 0.5f) {  // Head is 0.5m above center
        return HitZone::Head;
    } else if (relativeHeight < -0.3f) {  // Low hits
        return HitZone::Arms;
    } else {
        return HitZone::Body;
    }
}

float CombatTarget::CalculateDamage(const PunchData& punchData, HitZone zone) {
    // Base damage from punch speed and power
    float baseDamage = 5.0f + (punchData.speed * 2.0f) + (punchData.power * 10.0f);
    
    // Zone multiplier
    float zoneMultiplier = 1.0f;
    switch (zone) {
        case HitZone::Head:
            zoneMultiplier = m_config.headMultiplier;
            break;
        case HitZone::Body:
            zoneMultiplier = m_config.bodyMultiplier;
            break;
        case HitZone::Arms:
            zoneMultiplier = m_config.armsMultiplier;
            break;
    }
    
    // Punch type bonus
    float typeBonus = 1.0f;
    switch (punchData.type) {
        case PunchType::Cross:
            typeBonus = 1.2f;
            break;
        case PunchType::Uppercut:
            typeBonus = 1.3f;
            break;
        case PunchType::Hook:
            typeBonus = 1.15f;
            break;
        default:
            typeBonus = 1.0f;
    }
    
    return baseDamage * zoneMultiplier * typeBonus;
}

bool CombatTarget::CheckCritical(const PunchData& punchData) {
    // Higher chance for critical with perfect hits
    float critChance = 0.05f;  // 5% base
    
    // Increase crit chance based on punch power
    critChance += punchData.power * 0.15f;  // Up to +15%
    
    // Uppercuts have higher crit chance
    if (punchData.type == PunchType::Uppercut) {
        critChance += 0.1f;
    }
    
    // Quick consecutive hits increase crit chance
    if (m_timeSinceLastHit < 0.5f) {
        critChance += 0.1f;
    }
    
    return (static_cast<float>(rand()) / RAND_MAX) < critChance;
}

void CombatTarget::ProcessKnockback(float deltaTime) {
    if (m_knockbackDuration > 0) {
        m_knockbackTime += deltaTime;
        
        if (m_knockbackTime < m_knockbackDuration) {
            // Apply knockback with easing
            float t = m_knockbackTime / m_knockbackDuration;
            float easing = 1.0f - t * t;  // Quadratic ease out
            
            Vec3 knockbackDelta = m_knockbackVelocity * easing * deltaTime;
            m_position += knockbackDelta;
        } else {
            m_knockbackDuration = 0.0f;
            m_knockbackVelocity = Vec3(0.0f);
        }
    }
}

void CombatTarget::UpdateMovement(float deltaTime) {
    if (m_config.type == TargetType::MovingTarget) {
        // Simple circular movement pattern
        static float moveTime = 0.0f;
        moveTime += deltaTime;
        
        float radius = 1.5f;
        float speed = 0.5f;
        
        Vec3 basePos = m_config.position;
        m_position.x = basePos.x + std::cos(moveTime * speed) * radius;
        m_position.z = basePos.z + std::sin(moveTime * speed) * radius;
    }
}

void CombatTarget::Die() {
    m_isDead = true;
    m_currentHealth = 0.0f;
    
    spdlog::info("Combat target defeated! Total hits: {}, Total damage: {:.1f}, Highest hit: {:.1f}",
                m_totalHits, m_totalDamageDealt, m_highestDamage);
    
    if (m_onDeath) {
        m_onDeath();
    }
    
    // Auto-reset after 2 seconds (for demo)
    // In real game, this would be handled by game logic
}

void CombatTarget::SetupColliders(CollisionSystem* collisionSystem) {
    m_collisionSystem = collisionSystem;
    
    if (!m_collisionSystem) return;
    
    // Create head collider (sphere)
    Collider headCollider;
    headCollider.type = Collider::Sphere;
    headCollider.center = m_position + Vec3(0, 0.6f, 0);  // Head 0.6m above center
    headCollider.sphere.radius = 0.15f;
    headCollider.layer = 1;  // Target layer
    headCollider.userData = this;
    m_headColliderId = m_collisionSystem->AddCollider(headCollider);
    
    // Create body collider (box)
    Collider bodyCollider;
    bodyCollider.type = Collider::Box;
    bodyCollider.center = m_position;
    bodyCollider.box.halfExtents = Vec3(0.3f, 0.5f, 0.2f);
    bodyCollider.layer = 1;  // Target layer
    bodyCollider.userData = this;
    m_bodyColliderId = m_collisionSystem->AddCollider(bodyCollider);
}

void CombatTarget::UpdateColliders() {
    if (!m_collisionSystem) return;
    
    Vec3 actualPos = m_position + m_wobbleOffset;
    
    if (m_headColliderId) {
        m_collisionSystem->UpdateCollider(m_headColliderId, actualPos + Vec3(0, 0.6f, 0));
    }
    
    if (m_bodyColliderId) {
        m_collisionSystem->UpdateCollider(m_bodyColliderId, actualPos);
    }
}

CombatTarget::VisualState CombatTarget::GetVisualState() const {
    VisualState state;
    
    // Position with wobble
    state.position = m_position + m_wobbleOffset;
    
    // Rotation based on knockback
    float knockbackAngle = glm::length(m_knockbackVelocity) * 0.1f;
    state.rotation = glm::angleAxis(knockbackAngle, Vec3(1, 0, 0));
    
    // Scale (squash on hit)
    float squash = m_damageFlashTime > 0 ? (1.0f - m_damageFlashTime * 0.2f) : 1.0f;
    state.scale = Vec3(1.0f, squash, 1.0f);
    
    // Color with damage flash
    state.color = Vec4(1.0f);
    if (m_damageFlashTime > 0) {
        state.color.r = 1.0f;
        state.color.g = 1.0f - m_damageFlashTime * 3.0f;
        state.color.b = 1.0f - m_damageFlashTime * 3.0f;
    }
    
    // Health-based color tint
    float healthPercent = GetHealthPercentage();
    if (healthPercent < 0.3f) {
        state.color.g *= 0.7f;
        state.color.b *= 0.7f;
    }
    
    state.damageFlashIntensity = m_damageFlashTime;
    state.knockbackOffset = glm::length(m_knockbackVelocity);
    
    return state;
}

} // namespace Quan