# Quan (拳) - Game Design Document

## Overview
Quan is a VR fist-fighting game that combines intuitive motion-based combat with fitness tracking and RPG progression systems. The game focuses on delivering satisfying, physically engaging combat experiences while promoting player fitness.

## Core Pillars
1. **Simplicity**: Intuitive moves with clear visual, audio, and haptic feedback
2. **Satisfaction**: Addictive punch mechanics with superhero-like abilities
3. **Fitness-Focused**: Track and improve real-world fitness through gameplay

## Target Platforms
- Meta Quest 2/3 (60Hz minimum)
- SteamVR compatible headsets

## Combat System

### Motion Detection & Recognition
- **Full IK Reconstruction**: Reverse-engineer complete player movement using inverse kinematics
- **Punch Classification**:
  - Track motion path and velocity of both fists
  - Identify punch types (jab, cross, hook, uppercut)
  - Calculate punch strength based on acceleration and follow-through
  - Precision detection for accuracy-based mechanics

### Combat Format - HIIT-Inspired Rounds
- **Round Structure**:
  - Multiple burst phases (high-intensity combat)
  - Rest phases between bursts (defensive/evasive focus)
  - Extended rest between rounds for strategic decisions
- **Between Rounds**:
  - Equipment selection
  - Perk adjustment
  - Health recovery
  - Strategy planning

### Hit Feedback System
**Priority: Make punching addictive**
- **Visual Effects**:
  - Impact particles scaled to punch strength
  - Enemy deformation/knockback
  - Slow-motion on critical hits
  - Screen effects for player damage (without breaking immersion)
  
- **Audio Design**:
  - Dynamic sound effects based on punch speed/precision
  - Crispier, more satisfying sounds for faster punches
  - Layered audio: impact bass + surface texture + force modifier
  
- **Haptic Feedback**:
  - Variable vibration patterns based on impact force
  - Different patterns for blocked vs. clean hits
  - Subtle feedback for near-misses

### Special Mechanics
- **Bullet Time**: Triggered by combo chains or special meter
- **Power Strikes**: Charged punches with enlarged fist visualization
- **Defensive Options**: Dodging, weaving, blocking (design TBD)

## RPG Progression System

### Experience Categories
Players gain XP in different categories based on their actions:
- **Strength XP**: Heavy punches, knockouts
- **Speed XP**: Quick combos, rapid strikes
- **Defense XP**: Successful dodges, blocks
- **Precision XP**: Accurate hits to weak points
- **Endurance XP**: Sustained combat performance

### Perk System
- **Category-Based Skill Trees**:
  - Strength perks: Increased damage, stagger chance, power strike enhancements
  - Speed perks: Faster combos, bullet time duration, counter-attack windows
  - Defense perks: Damage reduction, auto-dodge chance, health regeneration
  - Precision perks: Critical hit chance, weak point damage, accuracy bonuses
  - Endurance perks: Stamina efficiency, burst duration, recovery speed
  
- **Unlock Mechanism**: Spend category-specific skill points earned from XP

### Equipment System
**Visible gear that affects playstyle:**
- **Gloves**: 
  - Primary stat modifiers (damage, speed, precision)
  - Special abilities (elemental effects, life steal, etc.)
- **Armor**: 
  - Defense modifiers
  - Movement speed adjustments
- **Rings**: 
  - Passive bonuses
  - Set bonuses when combined
- **Headgear** (if visible in mirrors/reflections):
  - Perception bonuses
  - Special vision modes

**Design Goal**: Equipment should dramatically affect playstyle and create diverse build possibilities, providing strong "养成感" (progression satisfaction)

## Fitness System

### Tracking Metrics
- Calories burned estimation
- Punch speed measurements
- Session duration and intensity
- Weekly/monthly progress tracking
- Manual weight recording

### Fitness Rewards
**Completely separated from gameplay progression:**
- Cosmetic unlocks (skins, visual effects, victory poses)
- Achievement badges
- Customization options for training environment
- Statistics and leaderboards

## Enemy Design (PvE Focus)
- Varied enemy types requiring different strategies
- Telegraph systems for enemy attacks
- Difficulty scaling based on player performance
- Boss encounters with pattern recognition

## Safety Features
- Full integration with Quest Guardian system
- Boundary warnings with increasing intensity
- Automatic pause when approaching boundaries
- Recommended play space indicators
- Rest reminders based on session intensity

## Art Direction
- Low-poly aesthetic for performance
- Comfortable, non-fatiguing lighting
- Clear visual hierarchy for gameplay elements
- Distinctive silhouettes for enemy types

## Technical Requirements
- Maintain 60+ FPS on Quest 2
- Minimal latency for motion tracking
- Robust gesture recognition system
- Efficient physics for multiple enemies

## Combat Demo Specifications

### Minimum Viable Features
**Core Mechanics:**
1. **Punch Detection**
   - Basic velocity threshold (> 2 m/s for punch registration)
   - Direction classification (straight/hook detection)
   - Both hands tracked independently
   - Simple collision detection with enemy hitbox

2. **Single Enemy Type**
   - Training dummy that reacts to hits
   - Basic hit reactions (knockback, stagger)
   - Simple health system with visual feedback
   - Respawns after defeat

3. **Essential Feedback**
   - Impact particle effects
   - Hit sound (3 variations based on punch speed)
   - Controller haptics (simple vibration on hit)
   - Damage numbers (optional toggle)

4. **Basic Environment**
   - Simple training room (10x10m)
   - Good lighting for visibility
   - Performance benchmark area

### Demo Progression
**Version 0.1 - Static Target**
- Stationary dummy
- Punch detection working
- Basic visual/audio feedback
- FPS counter

**Version 0.2 - Reactive Combat**
- Dummy has simple animations (hit reactions)
- Combo counter
- Punch speed display
- Different hit zones (head/body)

**Version 0.3 - Interactive Combat**
- Dummy can attack (telegraphed punches)
- Player must dodge/move
- Health system for player
- Round timer

### Technical Stack Decision

**Engine: Unity 2022.3 LTS**

**Why Unity:**
- Mature VR ecosystem with Meta XR SDK
- Proven Quest optimization pipeline
- Large asset store for rapid prototyping
- FinalIK available for motion reconstruction
- Quick iteration on combat feel
- Strong community support for VR-specific issues

**VR Framework Stack:**
- **Meta XR SDK** (formerly Oculus Integration) for Quest
- **OpenXR** backend for cross-platform compatibility
- **XR Interaction Toolkit** for base interactions
- Consider **Hurricane VR** for physics-based hands if needed

**Key Unity Systems for Quan:**
1. **Input System Package** - for controller tracking
2. **Burst Compiler + Jobs System** - for performance
3. **Universal Render Pipeline (URP)** - optimized for mobile VR
4. **Addressables** - for efficient content loading
5. **FinalIK** or custom IK solution - for full-body reconstruction

**Key Systems to Prototype:**
1. Fist velocity tracking
2. Collision detection
3. Haptic feedback manager
4. Audio system with dynamic pitch
5. Simple enemy state machine

### Performance Targets
- Quest 2: Stable 72 FPS
- Quest 3: Stable 90 FPS
- PC VR: 90+ FPS
- Latency: < 20ms from punch to feedback

### Testing Priorities
1. Does punching feel satisfying?
2. Is hit detection reliable?
3. Can players understand enemy attacks?
4. Is the feedback clear enough?
5. Does it make players want to keep punching?

## Development Roadmap
1. **Phase 1**: Combat Demo
   - Week 1-2: Basic punch detection and collision
   - Week 3-4: Feedback systems (VFX, SFX, haptics)
   - Week 5-6: Enemy dummy with reactions
   - Week 7-8: Polish and optimization
   
2. **Phase 2**: RPG Integration
   - Experience and perk systems
   - Equipment implementation
   - Progression balancing
   
3. **Phase 3**: Fitness System
   - Tracking implementation
   - Cosmetic rewards
   - Statistics dashboard
   
4. **Phase 4**: Campaign Mode
   - Level progression
   - Enemy variety
   - Boss encounters

## Open Design Questions
1. How to handle blocking mechanics without physical feedback?
2. Should combos be preset or discovered through experimentation?
3. How to balance realism vs. arcade feel in physics?
4. What's the optimal round length for HIIT effectiveness?
5. How to indicate enemy attacks without UI clutter?

## Next Steps
- Prototype motion detection system
- Test various haptic feedback patterns
- Design enemy AI behavior trees
- Create detailed perk descriptions and balancing