#include <iostream>
#include <memory>
#include <thread>
#include <chrono>
#include <spdlog/spdlog.h>

#include "core/Application.h"
#include "core/OpenXRInstance.h"
#include "input/PunchDetector.h"

int main(int argc, char* argv[]) {
    // Initialize logging
    spdlog::set_level(spdlog::level::debug);
    spdlog::info("Quan VR Combat System v0.1.0");
    
    // Platform-specific initialization
#ifdef PLATFORM_QUEST
    spdlog::info("Running on Quest platform");
#elif PLATFORM_WINDOWS
    spdlog::info("Running on Windows platform");
#endif
    
    try {
        // Create application
        auto app = std::make_unique<Quan::Application>();
        
        if (!app->Initialize()) {
            spdlog::error("Failed to initialize application");
            return -1;
        }
        
        spdlog::info("Application initialized successfully");
        
        // Main loop
        while (app->IsRunning()) {
            app->Update();
            app->Render();
            
            // Target 90 FPS
            std::this_thread::sleep_for(std::chrono::microseconds(11111));
        }
        
        app->Shutdown();
        
    } catch (const std::exception& e) {
        spdlog::error("Fatal error: {}", e.what());
        return -1;
    }
    
    spdlog::info("Application shutdown complete");
    return 0;
}