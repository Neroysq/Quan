#include "physics/CollisionSystem.h"
#include <algorithm>
#include <cmath>
#include <spdlog/spdlog.h>

namespace Quan {

CollisionSystem::CollisionSystem(const Config& config) 
    : m_config(config) {
    spdlog::info("Collision system initialized with world bounds: ({:.1f}, {:.1f}, {:.1f}) to ({:.1f}, {:.1f}, {:.1f})",
                m_config.worldMin.x, m_config.worldMin.y, m_config.worldMin.z,
                m_config.worldMax.x, m_config.worldMax.y, m_config.worldMax.z);
}

CollisionSystem::~CollisionSystem() {
    m_colliders.clear();
    m_spatialHash.clear();
}

uint32_t CollisionSystem::AddCollider(const Collider& collider) {
    uint32_t id = m_nextColliderId++;
    Collider newCollider = collider;
    newCollider.id = id;
    
    m_colliders[id] = newCollider;
    UpdateSpatialHash(id);
    
    spdlog::debug("Added collider {} at ({:.2f}, {:.2f}, {:.2f})", 
                 id, collider.center.x, collider.center.y, collider.center.z);
    
    return id;
}

void CollisionSystem::RemoveCollider(uint32_t id) {
    auto it = m_colliders.find(id);
    if (it != m_colliders.end()) {
        // Remove from spatial hash
        uint32_t hash = HashPosition(it->second.center);
        auto& cell = m_spatialHash[hash];
        cell.erase(std::remove(cell.begin(), cell.end(), id), cell.end());
        
        m_colliders.erase(it);
        spdlog::debug("Removed collider {}", id);
    }
}

void CollisionSystem::UpdateCollider(uint32_t id, const Vec3& position) {
    auto it = m_colliders.find(id);
    if (it != m_colliders.end()) {
        // Remove from old spatial hash cell
        uint32_t oldHash = HashPosition(it->second.center);
        auto& oldCell = m_spatialHash[oldHash];
        oldCell.erase(std::remove(oldCell.begin(), oldCell.end(), id), oldCell.end());
        
        // Update position
        it->second.center = position;
        
        // Add to new spatial hash cell
        UpdateSpatialHash(id);
    }
}

bool CollisionSystem::CheckCollision(const Collider& a, const Collider& b, CollisionInfo& info) {
    // Quick distance check first
    float distSq = glm::length2(a.center - b.center);
    float maxDist = 0.0f;
    
    if (a.type == Collider::Sphere) maxDist += a.sphere.radius;
    if (b.type == Collider::Sphere) maxDist += b.sphere.radius;
    if (a.type == Collider::Box) maxDist += glm::length(a.box.halfExtents);
    if (b.type == Collider::Box) maxDist += glm::length(b.box.halfExtents);
    
    if (distSq > maxDist * maxDist) {
        return false;  // Too far apart
    }
    
    // Detailed collision check based on types
    if (a.type == Collider::Sphere && b.type == Collider::Sphere) {
        return SphereSphereCollision(a, b, info);
    } else if (a.type == Collider::Sphere && b.type == Collider::Box) {
        return SphereBoxCollision(a, b, info);
    } else if (a.type == Collider::Box && b.type == Collider::Sphere) {
        bool result = SphereBoxCollision(b, a, info);
        if (result) info.normal = -info.normal;  // Flip normal
        return result;
    } else if (a.type == Collider::Box && b.type == Collider::Box) {
        return BoxBoxCollision(a, b, info);
    } else if (a.type == Collider::Sphere && b.type == Collider::Capsule) {
        return SphereCapsuleCollision(a, b, info);
    }
    
    return false;
}

CollisionInfo CollisionSystem::CheckFistCollision(const Vec3& fistPosition, float fistRadius, const Vec3& velocity) {
    CollisionInfo result;
    result.targetId = 0;
    
    // Create temporary sphere collider for fist
    Collider fist;
    fist.type = Collider::Sphere;
    fist.center = fistPosition;
    fist.sphere.radius = fistRadius;
    
    // Extend check along velocity direction for continuous collision
    Vec3 extendedPosition = fistPosition + glm::normalize(velocity) * fistRadius;
    
    // Get nearby colliders
    auto nearby = GetNearbyColliders(extendedPosition, fistRadius * 2.0f);
    
    float closestDistSq = FLT_MAX;
    CollisionInfo closestHit;
    
    for (uint32_t id : nearby) {
        auto it = m_colliders.find(id);
        if (it == m_colliders.end()) continue;
        
        CollisionInfo info;
        if (CheckCollision(fist, it->second, info)) {
            float distSq = glm::length2(info.point - fistPosition);
            if (distSq < closestDistSq) {
                closestDistSq = distSq;
                closestHit = info;
                closestHit.targetId = id;
            }
        }
    }
    
    if (closestHit.targetId != 0) {
        // Enhanced collision info with velocity consideration
        closestHit.normal = glm::normalize(closestHit.normal);
        
        // Calculate impact force based on velocity alignment with hit normal
        float velocityAlignment = glm::dot(glm::normalize(velocity), -closestHit.normal);
        velocityAlignment = std::max(0.0f, velocityAlignment);  // Only positive (towards target)
        
        // Store velocity alignment in penetration (hack for now)
        closestHit.penetration *= (1.0f + velocityAlignment);
        
        spdlog::debug("Fist collision detected at ({:.2f}, {:.2f}, {:.2f}) with target {}", 
                     closestHit.point.x, closestHit.point.y, closestHit.point.z, closestHit.targetId);
    }
    
    return closestHit;
}

bool CollisionSystem::SphereSphereCollision(const Collider& a, const Collider& b, CollisionInfo& info) {
    Vec3 diff = b.center - a.center;
    float distSq = glm::length2(diff);
    float radiusSum = a.sphere.radius + b.sphere.radius;
    
    if (distSq < radiusSum * radiusSum) {
        float dist = std::sqrt(distSq);
        info.normal = (dist > 0.0001f) ? diff / dist : Vec3(0, 1, 0);
        info.penetration = radiusSum - dist;
        info.point = a.center + info.normal * a.sphere.radius;
        return true;
    }
    
    return false;
}

bool CollisionSystem::SphereBoxCollision(const Collider& sphere, const Collider& box, CollisionInfo& info) {
    // Find closest point on box to sphere center
    Vec3 closestPoint;
    for (int i = 0; i < 3; i++) {
        float min = box.center[i] - box.box.halfExtents[i];
        float max = box.center[i] + box.box.halfExtents[i];
        closestPoint[i] = std::clamp(sphere.center[i], min, max);
    }
    
    // Check if closest point is within sphere radius
    Vec3 diff = closestPoint - sphere.center;
    float distSq = glm::length2(diff);
    
    if (distSq < sphere.sphere.radius * sphere.sphere.radius) {
        float dist = std::sqrt(distSq);
        
        if (dist > 0.0001f) {
            info.normal = -diff / dist;  // Normal points away from box
        } else {
            // Sphere center inside box, find closest face
            Vec3 faceDistances;
            for (int i = 0; i < 3; i++) {
                float distToMax = box.center[i] + box.box.halfExtents[i] - sphere.center[i];
                float distToMin = sphere.center[i] - (box.center[i] - box.box.halfExtents[i]);
                faceDistances[i] = std::min(distToMax, distToMin);
            }
            
            // Find closest face
            int closestAxis = 0;
            float minDist = faceDistances[0];
            for (int i = 1; i < 3; i++) {
                if (faceDistances[i] < minDist) {
                    minDist = faceDistances[i];
                    closestAxis = i;
                }
            }
            
            info.normal = Vec3(0.0f);
            info.normal[closestAxis] = (sphere.center[closestAxis] > box.center[closestAxis]) ? 1.0f : -1.0f;
            dist = -minDist;  // Negative because we're inside
        }
        
        info.penetration = sphere.sphere.radius - dist;
        info.point = closestPoint;
        return true;
    }
    
    return false;
}

bool CollisionSystem::BoxBoxCollision(const Collider& a, const Collider& b, CollisionInfo& info) {
    // Simple AABB vs AABB
    Vec3 aMin = a.center - a.box.halfExtents;
    Vec3 aMax = a.center + a.box.halfExtents;
    Vec3 bMin = b.center - b.box.halfExtents;
    Vec3 bMax = b.center + b.box.halfExtents;
    
    // Check overlap on each axis
    bool overlap = true;
    for (int i = 0; i < 3; i++) {
        if (aMax[i] < bMin[i] || aMin[i] > bMax[i]) {
            overlap = false;
            break;
        }
    }
    
    if (overlap) {
        // Calculate penetration and normal (simplified)
        Vec3 penetrations;
        for (int i = 0; i < 3; i++) {
            float overlap1 = aMax[i] - bMin[i];
            float overlap2 = bMax[i] - aMin[i];
            penetrations[i] = std::min(overlap1, overlap2);
        }
        
        // Find axis of minimum penetration
        int minAxis = 0;
        float minPen = penetrations[0];
        for (int i = 1; i < 3; i++) {
            if (penetrations[i] < minPen) {
                minPen = penetrations[i];
                minAxis = i;
            }
        }
        
        info.penetration = minPen;
        info.normal = Vec3(0.0f);
        info.normal[minAxis] = (a.center[minAxis] > b.center[minAxis]) ? 1.0f : -1.0f;
        
        // Contact point (center of overlap region)
        info.point = (a.center + b.center) * 0.5f;
        
        return true;
    }
    
    return false;
}

bool CollisionSystem::SphereCapsuleCollision(const Collider& sphere, const Collider& capsule, CollisionInfo& info) {
    // Capsule as cylinder with spherical caps
    Vec3 capsuleBottom = capsule.center - Vec3(0, capsule.capsule.height * 0.5f, 0);
    Vec3 capsuleTop = capsule.center + Vec3(0, capsule.capsule.height * 0.5f, 0);
    
    // Find closest point on capsule line segment to sphere center
    Vec3 segment = capsuleTop - capsuleBottom;
    float t = glm::dot(sphere.center - capsuleBottom, segment) / glm::dot(segment, segment);
    t = std::clamp(t, 0.0f, 1.0f);
    
    Vec3 closestPoint = capsuleBottom + segment * t;
    
    // Check distance to closest point
    Vec3 diff = sphere.center - closestPoint;
    float distSq = glm::length2(diff);
    float radiusSum = sphere.sphere.radius + capsule.capsule.radius;
    
    if (distSq < radiusSum * radiusSum) {
        float dist = std::sqrt(distSq);
        info.normal = (dist > 0.0001f) ? diff / dist : Vec3(0, 1, 0);
        info.penetration = radiusSum - dist;
        info.point = closestPoint + info.normal * capsule.capsule.radius;
        return true;
    }
    
    return false;
}

void CollisionSystem::UpdateSpatialHash(uint32_t colliderId) {
    auto it = m_colliders.find(colliderId);
    if (it == m_colliders.end()) return;
    
    uint32_t hash = HashPosition(it->second.center);
    m_spatialHash[hash].push_back(colliderId);
}

std::vector<uint32_t> CollisionSystem::GetNearbyColliders(const Vec3& position, float radius) {
    std::vector<uint32_t> result;
    
    // Calculate cells to check based on radius
    int cellsToCheck = static_cast<int>(std::ceil(radius / m_config.cellSize));
    
    for (int dx = -cellsToCheck; dx <= cellsToCheck; dx++) {
        for (int dy = -cellsToCheck; dy <= cellsToCheck; dy++) {
            for (int dz = -cellsToCheck; dz <= cellsToCheck; dz++) {
                Vec3 checkPos = position + Vec3(dx, dy, dz) * m_config.cellSize;
                uint32_t hash = HashPosition(checkPos);
                
                auto it = m_spatialHash.find(hash);
                if (it != m_spatialHash.end()) {
                    result.insert(result.end(), it->second.begin(), it->second.end());
                }
            }
        }
    }
    
    // Remove duplicates
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    
    return result;
}

uint32_t CollisionSystem::HashPosition(const Vec3& position) {
    // Simple spatial hash
    int x = static_cast<int>(std::floor(position.x / m_config.cellSize));
    int y = static_cast<int>(std::floor(position.y / m_config.cellSize));
    int z = static_cast<int>(std::floor(position.z / m_config.cellSize));
    
    // Mix the coordinates (FNV-1a inspired)
    uint32_t hash = 2166136261u;
    hash ^= static_cast<uint32_t>(x);
    hash *= 16777619u;
    hash ^= static_cast<uint32_t>(y);
    hash *= 16777619u;
    hash ^= static_cast<uint32_t>(z);
    hash *= 16777619u;
    
    return hash;
}

void CollisionSystem::Update(float deltaTime) {
    // Clear collision pairs
    m_collisionPairs.clear();
    
    // Broad phase: find potential collision pairs using spatial hash
    for (const auto& [id, collider] : m_colliders) {
        auto nearby = GetNearbyColliders(collider.center, 2.0f);  // 2m radius check
        
        for (uint32_t otherId : nearby) {
            if (otherId <= id) continue;  // Avoid duplicate checks
            
            m_collisionPairs.push_back({id, otherId});
        }
    }
    
    // Narrow phase: check actual collisions
    for (const auto& [id1, id2] : m_collisionPairs) {
        auto it1 = m_colliders.find(id1);
        auto it2 = m_colliders.find(id2);
        
        if (it1 == m_colliders.end() || it2 == m_colliders.end()) continue;
        
        CollisionInfo info;
        if (CheckCollision(it1->second, it2->second, info)) {
            if (m_collisionCallback) {
                m_collisionCallback(info, it1->second, it2->second);
            }
        }
    }
}

std::vector<CollisionInfo> CollisionSystem::QuerySphere(const Vec3& center, float radius, uint32_t layerMask) {
    std::vector<CollisionInfo> results;
    
    Collider querySphere;
    querySphere.type = Collider::Sphere;
    querySphere.center = center;
    querySphere.sphere.radius = radius;
    
    auto nearby = GetNearbyColliders(center, radius);
    
    for (uint32_t id : nearby) {
        auto it = m_colliders.find(id);
        if (it == m_colliders.end()) continue;
        
        if ((it->second.layer & layerMask) == 0) continue;
        
        CollisionInfo info;
        if (CheckCollision(querySphere, it->second, info)) {
            info.targetId = id;
            results.push_back(info);
        }
    }
    
    return results;
}

} // namespace Quan