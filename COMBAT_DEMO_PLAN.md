# Quan Combat Demo - Development Plan

## Project Setup

### Unity Configuration
- **Unity Version**: 2022.3 LTS
- **Render Pipeline**: URP (Universal Render Pipeline)
- **Target Platform**: Android (Quest 2/3) + Windows (PC VR)

### Required Packages
```
- XR Plugin Management
- OpenXR Plugin
- XR Interaction Toolkit (2.5+)
- Meta XR SDK (optional, for Quest-specific features)
- Universal RP
- Input System
- TextMeshPro
```

## Core Systems Architecture

### 1. PunchDetector.cs
```csharp
// Attached to each hand controller
public class PunchDetector : MonoBehaviour
{
    // Key responsibilities:
    // - Track controller velocity (position delta / time)
    // - Detect when velocity exceeds threshold (2.0 m/s)
    // - Classify punch type (jab, hook, uppercut)
    // - Trigger collision events
    // - Store punch metadata (speed, direction, hand)
    
    public float punchThreshold = 2.0f;
    public float maxPunchSpeed = 10.0f;
    
    // Events
    public UnityEvent<PunchData> OnPunchStart;
    public UnityEvent<PunchData> OnPunchConnect;
}
```

### 2. HapticManager.cs
```csharp
// Singleton for managing controller vibration
public class HapticManager : MonoBehaviour
{
    // Vibration patterns:
    // - Light hit: 0.1s, 0.3 amplitude
    // - Medium hit: 0.15s, 0.6 amplitude  
    // - Heavy hit: 0.2s, 1.0 amplitude
    // - Blocked: 0.05s, 0.2 amplitude
    
    public void TriggerImpact(float intensity, XRNode hand);
}
```

### 3. CombatTarget.cs
```csharp
// Training dummy component
public class CombatTarget : MonoBehaviour
{
    // Features:
    // - Health system
    // - Hit zones (head = 1.5x damage, body = 1x)
    // - Visual feedback (material flash, knockback)
    // - Hit reaction animations
    // - Damage number spawning
    
    public float health = 100f;
    public GameObject damageNumberPrefab;
}
```

### 4. ImpactFeedback.cs
```csharp
// Manages all feedback for a successful hit
public class ImpactFeedback : MonoBehaviour
{
    // Spawns on impact point
    // - Particle burst (scaled by punch force)
    // - Sound effect (pitch modified by speed)
    // - Optional: Slow motion for 0.1s on critical
}
```

## Scene Structure

```
QuanCombatDemo
├── XR Origin
│   ├── Camera Offset
│   │   └── Main Camera
│   ├── Left Hand Controller
│   │   ├── PunchDetector
│   │   └── Hand Visual (glove model)
│   └── Right Hand Controller
│       ├── PunchDetector
│       └── Hand Visual (glove model)
├── Environment
│   ├── Floor (10x10m)
│   ├── Walls (visual boundary)
│   └── Lighting (baked for performance)
├── Combat Target
│   ├── CombatTarget script
│   ├── Colliders (head, body)
│   └── Health Bar Canvas
└── Managers
    ├── HapticManager
    ├── AudioManager
    └── UI Manager (FPS counter, punch speed)
```

## Implementation Phases

### Week 1: Basic Detection
- [ ] Unity project with VR template
- [ ] Basic hand tracking
- [ ] Velocity calculation
- [ ] Debug UI showing speed

### Week 2: Collision & Feedback
- [ ] Fist colliders
- [ ] Target with hit detection
- [ ] Basic haptic feedback
- [ ] Impact sound

### Week 3: Polish
- [ ] Particle effects
- [ ] Damage numbers
- [ ] Hit reactions
- [ ] Combo counter

### Week 4: Optimization
- [ ] Quest build
- [ ] Performance profiling
- [ ] Settings menu
- [ ] Telemetry

## Performance Targets
- Quest 2: 72 FPS stable
- Quest 3: 90 FPS stable  
- Punch-to-feedback latency: < 20ms
- Memory usage: < 2GB on Quest

## Testing Checklist
- [ ] Punch detection reliability
- [ ] Both hands work independently
- [ ] Haptics feel responsive
- [ ] No motion sickness
- [ ] Guardian/boundary compatibility
- [ ] Performance on minimum spec

## Demo Metrics to Track
- Average punch speed
- Peak punch speed
- Hits per minute
- Accuracy (hits vs misses)
- Combo chains
- Session duration