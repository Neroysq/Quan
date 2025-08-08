#pragma once

#include "Types.h"
#include <memory>
#include <vector>
#include <unordered_map>
#include <string>

namespace Quan {

class AudioEngine {
public:
    struct Config {
        uint32_t sampleRate = 48000;
        uint32_t bufferSize = 512;
        uint32_t maxVoices = 32;
        bool enable3D = true;
        float masterVolume = 1.0f;
    };
    
    struct AudioClip {
        uint32_t id;
        std::vector<float> samples;
        uint32_t sampleRate;
        uint32_t channels;
        float duration;
    };
    
    struct SpatialAudioSource {
        Vec3 position;
        Vec3 velocity;
        float volume = 1.0f;
        float pitch = 1.0f;
        float minDistance = 1.0f;
        float maxDistance = 100.0f;
        bool looping = false;
        bool playing = false;
    };
    
    enum class SoundType {
        Impact,
        Whoosh,
        Critical,
        UI,
        Ambient
    };
    
public:
    AudioEngine(const Config& config = Config{});
    ~AudioEngine();
    
    bool Initialize();
    void Shutdown();
    void Update(const Vec3& listenerPosition, const Vec3& listenerVelocity, const Quat& listenerOrientation);
    
    // Sound loading and management
    uint32_t LoadSound(const std::string& filename);
    uint32_t CreateProceduralSound(SoundType type, float frequency, float duration);
    void UnloadSound(uint32_t soundId);
    
    // Playback
    uint32_t PlaySound(uint32_t soundId, float volume = 1.0f, float pitch = 1.0f);
    uint32_t PlaySoundAtPosition(uint32_t soundId, const Vec3& position, float volume = 1.0f, float pitch = 1.0f);
    void StopSound(uint32_t voiceId);
    void StopAllSounds();
    
    // Dynamic sound generation for punches
    void PlayPunchSound(const PunchData& punchData, const Vec3& impactPoint);
    void PlayWhooshSound(const Vec3& handPosition, const Vec3& velocity);
    void PlayCriticalHitSound(const Vec3& position, float intensity);
    
    // Volume control
    void SetMasterVolume(float volume);
    void SetCategoryVolume(SoundType category, float volume);
    
    // Effects
    void SetReverbEnabled(bool enabled) { m_reverbEnabled = enabled; }
    void SetDopplerEnabled(bool enabled) { m_dopplerEnabled = enabled; }
    
private:
    // Audio generation
    AudioClip GenerateImpactSound(float pitch, float volume, float duration);
    AudioClip GenerateWhooshSound(float pitch, float volume, float duration);
    void AddSineWave(std::vector<float>& buffer, float frequency, float amplitude, float phase = 0.0f);
    void AddNoise(std::vector<float>& buffer, float amplitude);
    void ApplyEnvelope(std::vector<float>& buffer, float attack, float decay, float sustain, float release);
    
    // Spatial audio
    void UpdateSpatialAudio(SpatialAudioSource& source, const Vec3& listenerPos, const Quat& listenerRot);
    float CalculateDistance3D(const Vec3& sourcePos, const Vec3& listenerPos);
    Vec2 CalculateStereoPosition(const Vec3& sourcePos, const Vec3& listenerPos, const Quat& listenerRot);
    
    // Audio processing
    void MixAudio(float* outputBuffer, size_t frameCount);
    void ProcessVoice(uint32_t voiceId, float* outputBuffer, size_t frameCount);
    
private:
    Config m_config;
    
    // Audio clips
    std::unordered_map<uint32_t, AudioClip> m_clips;
    uint32_t m_nextClipId = 1;
    
    // Voice management
    struct Voice {
        uint32_t clipId = 0;
        uint32_t playPosition = 0;
        SpatialAudioSource source;
        float leftGain = 1.0f;
        float rightGain = 1.0f;
        bool active = false;
    };
    
    std::vector<Voice> m_voices;
    uint32_t m_nextVoiceId = 1;
    
    // Volume control
    float m_masterVolume = 1.0f;
    std::unordered_map<SoundType, float> m_categoryVolumes;
    
    // Listener state
    Vec3 m_listenerPosition{0.0f};
    Vec3 m_listenerVelocity{0.0f};
    Quat m_listenerOrientation{1.0f, 0.0f, 0.0f, 0.0f};
    
    // Effects
    bool m_reverbEnabled = false;
    bool m_dopplerEnabled = true;
    
    // Platform-specific audio context
    void* m_audioContext = nullptr;  // Platform-specific implementation
    
    // Pre-generated sounds for performance
    uint32_t m_lightImpactSound = 0;
    uint32_t m_heavyImpactSound = 0;
    uint32_t m_whooshSounds[3] = {0, 0, 0};  // Different pitches
    uint32_t m_criticalSound = 0;
};

} // namespace Quan