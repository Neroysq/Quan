#include "core/Application.h"
#include "core/OpenXRInstance.h"
#include "input/PunchDetector.h"
#include <spdlog/spdlog.h>
#include <chrono>

namespace Quan {

Application::Application() {
    m_lastUpdateTime = std::chrono::steady_clock::now();
}

Application::~Application() {
    Shutdown();
}

bool Application::Initialize() {
    spdlog::info("Initializing Quan application");
    
    if (!InitializeOpenXR()) {
        spdlog::error("Failed to initialize OpenXR");
        return false;
    }
    
    if (!InitializeRendering()) {
        spdlog::error("Failed to initialize rendering");
        return false;
    }
    
    if (!InitializeInput()) {
        spdlog::error("Failed to initialize input");
        return false;
    }
    
    if (!InitializeGameSystems()) {
        spdlog::error("Failed to initialize game systems");
        return false;
    }
    
    spdlog::info("Application initialized successfully");
    return true;
}

void Application::Shutdown() {
    spdlog::info("Shutting down application");
    
    // Cleanup in reverse order
    m_combatTargets.clear();
    m_collisionSystem.reset();
    m_hapticManager.reset();
    m_rightPunchDetector.reset();
    m_leftPunchDetector.reset();
    m_controllerInput.reset();
    m_renderer.reset();
    m_xrSession.reset();
    m_xrInstance.reset();
}

bool Application::InitializeOpenXR() {
    m_xrInstance = std::make_unique<OpenXRInstance>();
    return m_xrInstance->Initialize();
}

bool Application::InitializeRendering() {
    // TODO: Initialize Vulkan renderer
    // m_renderer = std::make_unique<Renderer>();
    // return m_renderer->Initialize(m_xrInstance->GetInstance());
    return true;  // Placeholder
}

bool Application::InitializeInput() {
    // Initialize punch detectors with custom config for optimal detection
    PunchDetector::Config punchConfig;
    punchConfig.punchThresholdVelocity = 2.0f;  // 2 m/s to register as punch
    punchConfig.maxPunchVelocity = 10.0f;       // Cap at 10 m/s
    punchConfig.jerkThreshold = 50.0f;          // Sharp acceleration needed
    punchConfig.sampleRate = 90.0f;             // Quest 2 controller rate
    
    m_leftPunchDetector = std::make_unique<PunchDetector>(Hand::Left, punchConfig);
    m_rightPunchDetector = std::make_unique<PunchDetector>(Hand::Right, punchConfig);
    
    // Set up callbacks
    auto onPunchStart = [this](const PunchData& data) { OnPunchStart(data); };
    auto onPunchConnect = [this](const PunchData& data) { OnPunchConnect(data); };
    
    m_leftPunchDetector->SetPunchStartCallback(onPunchStart);
    m_leftPunchDetector->SetPunchConnectCallback(onPunchConnect);
    m_rightPunchDetector->SetPunchStartCallback(onPunchStart);
    m_rightPunchDetector->SetPunchConnectCallback(onPunchConnect);
    
    spdlog::info("Input systems initialized");
    return true;
}

bool Application::InitializeGameSystems() {
    // TODO: Initialize collision system
    // m_collisionSystem = std::make_unique<CollisionSystem>();
    
    // TODO: Create combat target
    // auto target = std::make_unique<CombatTarget>();
    // target->SetPosition(Vec3(0, 1.5f, 2.0f));  // 2 meters in front
    // m_combatTargets.push_back(std::move(target));
    
    spdlog::info("Game systems initialized");
    return true;
}

void Application::Update() {
    // Calculate delta time
    auto now = std::chrono::steady_clock::now();
    m_deltaTime = std::chrono::duration<float>(now - m_lastUpdateTime).count();
    m_lastUpdateTime = now;
    
    // Update subsystems
    UpdateInput();
    UpdatePhysics(m_deltaTime);
    UpdateGameLogic(m_deltaTime);
    
    // Update statistics
    m_stats.sessionTime += m_deltaTime;
}

void Application::UpdateInput() {
    // TODO: Get controller states from OpenXR
    ControllerState leftState, rightState;
    
    // For now, simulate some data
    static float time = 0;
    time += m_deltaTime;
    
    // Simulate a punch pattern for testing
    if (static_cast<int>(time) % 3 == 1) {
        leftState.velocity = Vec3(0, 0, 3.0f);  // Forward punch
    }
    
    // Update punch detectors
    m_leftPunchDetector->Update(leftState, m_deltaTime);
    m_rightPunchDetector->Update(rightState, m_deltaTime);
}

void Application::UpdatePhysics(float deltaTime) {
    // TODO: Update collision system
    // m_collisionSystem->Update(deltaTime);
}

void Application::UpdateGameLogic(float deltaTime) {
    // TODO: Update combat targets
    // for (auto& target : m_combatTargets) {
    //     target->Update(deltaTime);
    // }
}

void Application::Render() {
    // TODO: Render frame
    // if (m_renderer && m_xrSession) {
    //     m_renderer->BeginFrame();
    //     m_renderer->DrawTargets(m_combatTargets);
    //     m_renderer->DrawUI(m_stats);
    //     m_renderer->EndFrame();
    // }
}

void Application::OnPunchStart(const PunchData& data) {
    spdlog::debug("Punch started - Hand: {}, Speed: {:.2f} m/s, Type: {}", 
                 data.hand == Hand::Left ? "Left" : "Right",
                 data.speed,
                 static_cast<int>(data.type));
    
    m_stats.totalPunches++;
    
    // Reset combo if too much time passed
    static auto lastPunchTime = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration<float>(now - lastPunchTime).count() > 2.0f) {
        m_stats.currentCombo = 0;
    }
    lastPunchTime = now;
    
    m_stats.currentCombo++;
    if (m_stats.currentCombo > m_stats.bestCombo) {
        m_stats.bestCombo = m_stats.currentCombo;
    }
    
    // Update speed statistics
    if (data.speed > m_stats.peakPunchSpeed) {
        m_stats.peakPunchSpeed = data.speed;
        spdlog::info("New peak punch speed: {:.2f} m/s", data.speed);
    }
    
    m_stats.averagePunchSpeed = (m_stats.averagePunchSpeed * (m_stats.totalPunches - 1) + data.speed) / m_stats.totalPunches;
}

void Application::OnPunchConnect(const PunchData& data) {
    spdlog::info("Punch connected! Power: {:.2f}, Impact: ({:.2f}, {:.2f}, {:.2f})",
                data.power,
                data.impactPoint.x, data.impactPoint.y, data.impactPoint.z);
    
    // TODO: Trigger haptic feedback
    // if (m_hapticManager) {
    //     HapticEvent event;
    //     event.hand = data.hand;
    //     event.amplitude = data.power;
    //     event.frequency = 320.0f;  // Hz
    //     event.duration = 0.1f + data.power * 0.1f;  // 0.1-0.2 seconds
    //     m_hapticManager->TriggerHaptic(event);
    // }
    
    // TODO: Apply damage to target
    // if (m_collisionSystem) {
    //     auto target = m_collisionSystem->GetHitTarget(data.impactPoint);
    //     if (target) {
    //         float damage = 10.0f * data.power;
    //         target->ApplyDamage(damage);
    //     }
    // }
}

} // namespace Quan