#pragma once

#include "Types.h"
#include <vector>
#include <unordered_map>
#include <functional>

namespace Quan {

struct Collider {
    enum Type {
        Sphere,
        Box,
        Capsule
    };
    
    Type type;
    Vec3 center;
    union {
        struct { float radius; } sphere;
        struct { Vec3 halfExtents; } box;
        struct { float radius; float height; } capsule;
    };
    
    uint32_t id;
    uint32_t layer;
    bool isTrigger;
    void* userData;  // Pointer to owning object (CombatTarget, etc.)
};

class CollisionSystem {
public:
    using CollisionCallback = std::function<void(const CollisionInfo&, const Collider&, const Collider&)>;
    
    struct Config {
        Vec3 worldMin = Vec3(-10.0f, 0.0f, -10.0f);
        Vec3 worldMax = Vec3(10.0f, 5.0f, 10.0f);
        float cellSize = 0.5f;  // Spatial hash cell size
        uint32_t maxColliders = 256;
    };
    
public:
    CollisionSystem(const Config& config = Config{});
    ~CollisionSystem();
    
    // Collider management
    uint32_t AddCollider(const Collider& collider);
    void RemoveCollider(uint32_t id);
    void UpdateCollider(uint32_t id, const Vec3& position);
    
    // Collision detection
    bool CheckCollision(const Collider& a, const Collider& b, CollisionInfo& info);
    std::vector<CollisionInfo> QuerySphere(const Vec3& center, float radius, uint32_t layerMask = 0xFFFFFFFF);
    std::vector<CollisionInfo> QueryBox(const Vec3& center, const Vec3& halfExtents, uint32_t layerMask = 0xFFFFFFFF);
    bool Raycast(const Vec3& origin, const Vec3& direction, float maxDistance, CollisionInfo& hit, uint32_t layerMask = 0xFFFFFFFF);
    
    // Fist collision special handling
    CollisionInfo CheckFistCollision(const Vec3& fistPosition, float fistRadius, const Vec3& velocity);
    
    // Update spatial partitioning
    void Update(float deltaTime);
    
    // Callbacks
    void SetCollisionCallback(CollisionCallback callback) { m_collisionCallback = callback; }
    
    // Debug
    uint32_t GetColliderCount() const { return static_cast<uint32_t>(m_colliders.size()); }
    void DebugDraw();
    
private:
    // Collision detection algorithms
    bool SphereSphereCollision(const Collider& a, const Collider& b, CollisionInfo& info);
    bool SphereBoxCollision(const Collider& sphere, const Collider& box, CollisionInfo& info);
    bool BoxBoxCollision(const Collider& a, const Collider& b, CollisionInfo& info);
    bool SphereCapsuleCollision(const Collider& sphere, const Collider& capsule, CollisionInfo& info);
    
    // Spatial partitioning
    void UpdateSpatialHash(uint32_t colliderId);
    std::vector<uint32_t> GetNearbyColliders(const Vec3& position, float radius);
    uint32_t HashPosition(const Vec3& position);
    
private:
    Config m_config;
    
    // Collider storage
    std::unordered_map<uint32_t, Collider> m_colliders;
    uint32_t m_nextColliderId = 1;
    
    // Spatial hash
    std::unordered_map<uint32_t, std::vector<uint32_t>> m_spatialHash;
    
    // Collision pairs to avoid duplicate checks
    std::vector<std::pair<uint32_t, uint32_t>> m_collisionPairs;
    
    // Callback
    CollisionCallback m_collisionCallback;
};

} // namespace Quan