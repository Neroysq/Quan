#pragma once

#include <memory>
#include <vector>
#include "Types.h"

namespace Quan {

class OpenXRInstance;
class OpenXRSession;
class ControllerInput;
class PunchDetector;
class HapticManager;
class Renderer;
class CollisionSystem;
class CombatTarget;

class Application {
public:
    Application();
    ~Application();
    
    bool Initialize();
    void Shutdown();
    
    void Update();
    void Render();
    
    bool IsRunning() const { return m_isRunning; }
    void RequestExit() { m_isRunning = false; }
    
private:
    bool InitializeOpenXR();
    bool InitializeRendering();
    bool InitializeInput();
    bool InitializeGameSystems();
    
    void UpdateInput();
    void UpdatePhysics(float deltaTime);
    void UpdateGameLogic(float deltaTime);
    
    void OnPunchStart(const PunchData& data);
    void OnPunchConnect(const PunchData& data);
    
private:
    bool m_isRunning = true;
    
    // Core systems
    std::unique_ptr<OpenXRInstance> m_xrInstance;
    std::unique_ptr<OpenXRSession> m_xrSession;
    std::unique_ptr<Renderer> m_renderer;
    
    // Input systems
    std::unique_ptr<ControllerInput> m_controllerInput;
    std::unique_ptr<PunchDetector> m_leftPunchDetector;
    std::unique_ptr<PunchDetector> m_rightPunchDetector;
    std::unique_ptr<HapticManager> m_hapticManager;
    
    // Game systems
    std::unique_ptr<CollisionSystem> m_collisionSystem;
    std::vector<std::unique_ptr<CombatTarget>> m_combatTargets;
    
    // Timing
    std::chrono::steady_clock::time_point m_lastUpdateTime;
    float m_deltaTime = 0.0f;
    
    // Statistics
    struct Stats {
        uint32_t totalPunches = 0;
        float averagePunchSpeed = 0.0f;
        float peakPunchSpeed = 0.0f;
        uint32_t currentCombo = 0;
        uint32_t bestCombo = 0;
        float sessionTime = 0.0f;
    } m_stats;
};

} // namespace Quan