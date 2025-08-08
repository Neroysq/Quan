# Building Quan - Native OpenXR

## Prerequisites

### All Platforms
- CMake 3.20+
- C++20 compatible compiler
- Git

### Windows (PC VR)
- Visual Studio 2022
- Vulkan SDK 1.3+
- OpenXR Runtime (installed with SteamVR or Oculus)

### Quest (Android)
- Android NDK r23+
- Android SDK
- Meta OpenXR Mobile SDK
- adb for deployment

### Linux
- GCC 11+ or Clang 14+
- Vulkan SDK
- OpenXR Runtime (Monado)

## Dependencies Setup

```bash
# Clone the repository
git clone https://github.com/yourusername/quan.git
cd quan

# Create third_party directory
mkdir third_party
cd third_party

# Clone dependencies
git clone https://github.com/KhronosGroup/OpenXR-SDK.git
git clone https://github.com/g-truc/glm.git
git clone https://github.com/glfw/glfw.git
git clone https://github.com/gabime/spdlog.git

# For Quest builds, also download:
# Meta OpenXR Mobile SDK from https://developer.oculus.com/
```

## Building for PC VR

```bash
# From project root
mkdir build
cd build

# Configure
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build . --config Release

# Run
./Quan
```

## Building for Quest

```bash
# Set up environment variables
export ANDROID_NDK_HOME=/path/to/android-ndk
export OVR_OPENXR_MOBILE_SDK=/path/to/ovr_openxr_mobile_sdk

# Configure for Quest
mkdir build-quest
cd build-quest

cmake .. \
    -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-29 \
    -DANDROID=ON

# Build
cmake --build .

# Create APK (requires additional Android manifest and packaging)
# See packaging/ directory for details
```

## Project Structure

```
quan/
├── CMakeLists.txt
├── include/
│   ├── core/           # OpenXR setup, app lifecycle
│   ├── input/          # Controller tracking, punch detection
│   ├── rendering/      # Vulkan rendering
│   ├── physics/        # Collision detection
│   ├── combat/         # Game logic
│   └── Types.h         # Common types
├── src/
│   └── [corresponding .cpp files]
├── shaders/
│   ├── mesh.vert
│   └── mesh.frag
├── assets/
│   ├── models/
│   └── sounds/
└── third_party/
    ├── OpenXR-SDK/
    ├── glm/
    ├── glfw/
    └── spdlog/
```

## Performance Profiling

For Quest:
```bash
# Enable GPU profiling
adb shell setprop debug.oculus.gpuLevel 4

# Capture with RenderDoc
# or use Meta's OVR Metrics Tool
```

For PC:
- Use RenderDoc for GPU profiling
- Use Tracy or Intel VTune for CPU profiling

## Troubleshooting

### OpenXR not found
- Ensure OpenXR runtime is installed (SteamVR/Oculus app)
- Set OPENXR_ROOT environment variable

### Vulkan errors
- Update GPU drivers
- Verify Vulkan SDK installation with `vulkaninfo`

### Quest deployment issues
- Enable developer mode on Quest
- Check `adb devices` shows your headset
- Ensure USB debugging is authorized