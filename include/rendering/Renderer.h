#pragma once

#include "Types.h"
#include <memory>
#include <vector>
#include <array>

namespace Quan {

class VulkanContext;
class CombatTarget;
struct PunchData;

class Renderer {
public:
    struct Config {
        bool enableMSAA = true;
        uint32_t msaaSamples = 4;
        bool enableBloom = false;  // Performance consideration
        float renderScale = 1.0f;  // For dynamic resolution
    };
    
    struct FrameData {
        Mat4 view;
        Mat4 projection;
        Vec3 cameraPosition;
        float time;
    };
    
    struct Vertex {
        Vec3 position;
        Vec3 normal;
        Vec2 texCoord;
        Vec4 color;
    };
    
    struct Mesh {
        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;
        uint32_t vertexBuffer;
        uint32_t indexBuffer;
    };
    
public:
    Renderer(const Config& config = Config{});
    ~Renderer();
    
    bool Initialize(VulkanContext* vulkanContext);
    void Shutdown();
    
    // Frame rendering
    void BeginFrame(const FrameData& frameData);
    void EndFrame();
    
    // Render functions
    void RenderTarget(const CombatTarget* target);
    void RenderFists(const Vec3& leftPos, const Quat& leftRot, 
                     const Vec3& rightPos, const Quat& rightRot);
    void RenderEnvironment();
    void RenderParticles(const Vec3& position, float intensity);
    void RenderUI(float health, uint32_t combo, float punchSpeed);
    void RenderDamageNumber(const Vec3& worldPos, float damage, float age);
    
    // Effects
    void TriggerImpactEffect(const Vec3& position, const Vec3& normal, float intensity);
    void TriggerTrail(const Vec3& start, const Vec3& end, float width);
    
    // Dynamic content
    void UpdateTargetMesh(const CombatTarget* target);
    
private:
    // Pipeline creation
    bool CreateGraphicsPipeline();
    bool CreateUIPass();
    bool CreateParticleSystem();
    bool LoadShaders();
    
    // Mesh management
    Mesh CreateBoxMesh(const Vec3& size);
    Mesh CreateSphereMesh(float radius, uint32_t segments = 16);
    Mesh CreateCylinderMesh(float radius, float height);
    void UploadMesh(Mesh& mesh);
    
    // Rendering helpers
    void SetupLighting();
    void UpdateUniforms(const FrameData& frameData);
    Mat4 CalculateTargetTransform(const CombatTarget* target);
    
private:
    Config m_config;
    VulkanContext* m_vulkanContext = nullptr;
    
    // Meshes
    Mesh m_targetMesh;
    Mesh m_fistMesh;
    Mesh m_environmentMesh;
    std::vector<Mesh> m_particleMeshes;
    
    // Shaders and pipelines
    uint32_t m_vertexShader = 0;
    uint32_t m_fragmentShader = 0;
    uint32_t m_graphicsPipeline = 0;
    uint32_t m_uiPipeline = 0;
    uint32_t m_particlePipeline = 0;
    
    // Uniforms
    struct UniformBufferObject {
        Mat4 model;
        Mat4 view;
        Mat4 proj;
        Vec4 lightPos;
        Vec4 lightColor;
        Vec4 objectColor;
        float time;
        float damageFlash;
        float _padding[2];
    };
    
    std::vector<uint32_t> m_uniformBuffers;
    
    // Particle system
    struct Particle {
        Vec3 position;
        Vec3 velocity;
        Vec4 color;
        float size;
        float life;
    };
    
    static constexpr size_t MAX_PARTICLES = 1000;
    std::array<Particle, MAX_PARTICLES> m_particles;
    uint32_t m_activeParticles = 0;
    
    // Frame state
    FrameData m_currentFrameData;
    uint32_t m_currentFrameIndex = 0;
    
    // Effects state
    float m_impactFlashTime = 0.0f;
    Vec3 m_lastImpactPosition;
};

} // namespace Quan