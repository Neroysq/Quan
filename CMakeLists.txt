cmake_minimum_required(VERSION 3.20)
project(Quan VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Platform detection
if(WIN32)
    add_definitions(-DPLATFORM_WINDOWS)
elseif(ANDROID)
    add_definitions(-DPLATFORM_QUEST)
endif()

# Find packages
find_package(Threads REQUIRED)
find_package(Vulkan REQUIRED)

# OpenXR
if(NOT ANDROID)
    find_package(OpenXR REQUIRED)
else()
    # For Quest, use Meta OpenXR Mobile SDK
    set(OPENXR_ROOT "${CMAKE_SOURCE_DIR}/third_party/OpenXR-SDK")
    set(OVR_OPENXR_MOBILE_SDK "${CMAKE_SOURCE_DIR}/third_party/ovr_openxr_mobile_sdk")
endif()

# Third party libraries
add_subdirectory(third_party/glm)
add_subdirectory(third_party/glfw)
add_subdirectory(third_party/spdlog)

# Source files
set(SOURCES
    src/main.cpp
    src/core/Application.cpp
    src/core/OpenXRInstance.cpp
    src/core/OpenXRSession.cpp
    src/core/SwapchainManager.cpp
    src/input/ControllerInput.cpp
    src/input/PunchDetector.cpp
    src/physics/CollisionSystem.cpp
    src/rendering/Renderer.cpp
    src/rendering/VulkanContext.cpp
    src/combat/CombatTarget.cpp
    src/haptics/HapticManager.cpp
    src/audio/AudioEngine.cpp
    src/math/QuaternionUtils.cpp
)

set(HEADERS
    include/core/Application.h
    include/core/OpenXRInstance.h
    include/core/OpenXRSession.h
    include/core/SwapchainManager.h
    include/input/ControllerInput.h
    include/input/PunchDetector.h
    include/physics/CollisionSystem.h
    include/rendering/Renderer.h
    include/rendering/VulkanContext.h
    include/combat/CombatTarget.h
    include/haptics/HapticManager.h
    include/audio/AudioEngine.h
    include/math/QuaternionUtils.h
    include/Types.h
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${Vulkan_INCLUDE_DIRS}
    ${OPENXR_INCLUDE_DIRS}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    ${CMAKE_THREAD_LIBS_INIT}
    ${Vulkan_LIBRARIES}
    ${OPENXR_LIBRARIES}
    glm::glm
    glfw
    spdlog::spdlog
)

# Copy shaders
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders
)

# Quest-specific build settings
if(ANDROID)
    set(CMAKE_ANDROID_ARCH_ABI arm64-v8a)
    set(CMAKE_ANDROID_STL_TYPE c++_shared)
    target_compile_definitions(${PROJECT_NAME} PRIVATE XR_USE_PLATFORM_ANDROID)
endif()