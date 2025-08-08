#include "audio/AudioEngine.h"
#include <spdlog/spdlog.h>
#include <algorithm>
#include <cmath>
#include <random>

namespace Quan {

AudioEngine::AudioEngine(const Config& config) 
    : m_config(config) {
    
    // Initialize category volumes
    m_categoryVolumes[SoundType::Impact] = 0.8f;
    m_categoryVolumes[SoundType::Whoosh] = 0.4f;
    m_categoryVolumes[SoundType::Critical] = 1.0f;
    m_categoryVolumes[SoundType::UI] = 0.6f;
    m_categoryVolumes[SoundType::Ambient] = 0.3f;
    
    // Reserve voice pool
    m_voices.resize(m_config.maxVoices);
}

AudioEngine::~AudioEngine() {
    Shutdown();
}

bool AudioEngine::Initialize() {
    spdlog::info("Initializing audio engine - Sample rate: {}Hz, Buffer size: {}", 
                m_config.sampleRate, m_config.bufferSize);
    
    // TODO: Initialize platform-specific audio system
    // For Quest: AAudio or OpenSL ES
    // For PC: WASAPI or DirectSound
    
    // Pre-generate common sounds for performance
    m_lightImpactSound = CreateProceduralSound(SoundType::Impact, 800.0f, 0.1f);
    m_heavyImpactSound = CreateProceduralSound(SoundType::Impact, 400.0f, 0.2f);
    m_criticalSound = CreateProceduralSound(SoundType::Critical, 1200.0f, 0.3f);
    
    // Generate whoosh sounds at different pitches
    m_whooshSounds[0] = CreateProceduralSound(SoundType::Whoosh, 300.0f, 0.5f);
    m_whooshSounds[1] = CreateProceduralSound(SoundType::Whoosh, 500.0f, 0.4f);
    m_whooshSounds[2] = CreateProceduralSound(SoundType::Whoosh, 800.0f, 0.3f);
    
    spdlog::info("Audio engine initialized with {} pre-generated sounds", m_clips.size());
    return true;
}

void AudioEngine::Shutdown() {
    StopAllSounds();
    m_clips.clear();
    
    // TODO: Cleanup platform audio
    
    spdlog::info("Audio engine shutdown");
}

void AudioEngine::Update(const Vec3& listenerPosition, const Vec3& listenerVelocity, const Quat& listenerOrientation) {
    m_listenerPosition = listenerPosition;
    m_listenerVelocity = listenerVelocity;
    m_listenerOrientation = listenerOrientation;
    
    // Update spatial audio for all active voices
    for (auto& voice : m_voices) {
        if (voice.active) {
            UpdateSpatialAudio(voice.source, listenerPosition, listenerOrientation);
        }
    }
}

uint32_t AudioEngine::CreateProceduralSound(SoundType type, float frequency, float duration) {
    AudioClip clip;
    clip.id = m_nextClipId++;
    clip.sampleRate = m_config.sampleRate;
    clip.channels = 1;  // Mono for procedural sounds
    clip.duration = duration;
    
    size_t sampleCount = static_cast<size_t>(duration * m_config.sampleRate);
    clip.samples.resize(sampleCount, 0.0f);
    
    switch (type) {
        case SoundType::Impact:
            clip = GenerateImpactSound(frequency, 1.0f, duration);
            break;
            
        case SoundType::Whoosh:
            clip = GenerateWhooshSound(frequency, 0.6f, duration);
            break;
            
        case SoundType::Critical:
            // Critical hit: Impact + high-frequency sparkle
            clip = GenerateImpactSound(frequency, 1.0f, duration);
            AddSineWave(clip.samples, frequency * 2.0f, 0.3f);
            AddSineWave(clip.samples, frequency * 3.0f, 0.2f);
            break;
            
        default:
            // Generate simple sine wave
            AddSineWave(clip.samples, frequency, 0.5f);
            break;
    }
    
    // Store the clip
    m_clips[clip.id] = clip;
    return clip.id;
}

AudioEngine::AudioClip AudioEngine::GenerateImpactSound(float pitch, float volume, float duration) {
    AudioClip clip;
    clip.id = m_nextClipId++;
    clip.sampleRate = m_config.sampleRate;
    clip.channels = 1;
    clip.duration = duration;
    
    size_t sampleCount = static_cast<size_t>(duration * m_config.sampleRate);
    clip.samples.resize(sampleCount, 0.0f);
    
    // Layer multiple frequencies for realistic impact
    AddSineWave(clip.samples, pitch, volume * 0.5f);        // Fundamental
    AddSineWave(clip.samples, pitch * 0.5f, volume * 0.3f); // Sub-harmonic (thud)
    AddSineWave(clip.samples, pitch * 2.0f, volume * 0.2f); // Second harmonic (crack)
    
    // Add noise burst for initial impact
    std::vector<float> noiseBuffer(sampleCount / 10, 0.0f);  // Short noise burst
    AddNoise(noiseBuffer, volume * 0.4f);
    
    // Mix noise into beginning of clip
    for (size_t i = 0; i < noiseBuffer.size() && i < clip.samples.size(); i++) {
        clip.samples[i] += noiseBuffer[i];
    }
    
    // Apply envelope: sharp attack, quick decay
    ApplyEnvelope(clip.samples, 0.001f, 0.05f, 0.3f, 0.2f);
    
    return clip;
}

AudioEngine::AudioClip AudioEngine::GenerateWhooshSound(float pitch, float volume, float duration) {
    AudioClip clip;
    clip.id = m_nextClipId++;
    clip.sampleRate = m_config.sampleRate;
    clip.channels = 1;
    clip.duration = duration;
    
    size_t sampleCount = static_cast<size_t>(duration * m_config.sampleRate);
    clip.samples.resize(sampleCount, 0.0f);
    
    // Filtered noise with pitch sweep
    AddNoise(clip.samples, volume);
    
    // Add slight tonal component that sweeps
    for (size_t i = 0; i < sampleCount; i++) {
        float t = static_cast<float>(i) / sampleCount;
        float sweepFreq = pitch * (0.8f + t * 0.4f);  // Sweep up in pitch
        float phase = 2.0f * M_PI * sweepFreq * i / m_config.sampleRate;
        clip.samples[i] += std::sin(phase) * volume * 0.2f;
    }
    
    // Smooth envelope
    ApplyEnvelope(clip.samples, 0.1f, 0.2f, 0.6f, 0.3f);
    
    return clip;
}

void AudioEngine::AddSineWave(std::vector<float>& buffer, float frequency, float amplitude, float phase) {
    for (size_t i = 0; i < buffer.size(); i++) {
        float samplePhase = phase + 2.0f * M_PI * frequency * i / m_config.sampleRate;
        buffer[i] += std::sin(samplePhase) * amplitude;
    }
}

void AudioEngine::AddNoise(std::vector<float>& buffer, float amplitude) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> dis(-1.0f, 1.0f);
    
    for (auto& sample : buffer) {
        sample += dis(gen) * amplitude;
    }
}

void AudioEngine::ApplyEnvelope(std::vector<float>& buffer, float attack, float decay, float sustain, float release) {
    size_t size = buffer.size();
    size_t attackSamples = static_cast<size_t>(attack * m_config.sampleRate);
    size_t decaySamples = static_cast<size_t>(decay * m_config.sampleRate);
    size_t releaseSamples = static_cast<size_t>(release * m_config.sampleRate);
    size_t sustainSamples = size - attackSamples - decaySamples - releaseSamples;
    
    for (size_t i = 0; i < size; i++) {
        float envelope = 1.0f;
        
        if (i < attackSamples) {
            // Attack phase
            envelope = static_cast<float>(i) / attackSamples;
        } else if (i < attackSamples + decaySamples) {
            // Decay phase
            float t = static_cast<float>(i - attackSamples) / decaySamples;
            envelope = 1.0f - t * (1.0f - sustain);
        } else if (i < attackSamples + decaySamples + sustainSamples) {
            // Sustain phase
            envelope = sustain;
        } else {
            // Release phase
            size_t releaseStart = attackSamples + decaySamples + sustainSamples;
            float t = static_cast<float>(i - releaseStart) / releaseSamples;
            envelope = sustain * (1.0f - t);
        }
        
        buffer[i] *= envelope;
    }
}

uint32_t AudioEngine::PlaySoundAtPosition(uint32_t soundId, const Vec3& position, float volume, float pitch) {
    // Find available voice
    uint32_t voiceId = 0;
    for (size_t i = 0; i < m_voices.size(); i++) {
        if (!m_voices[i].active) {
            voiceId = static_cast<uint32_t>(i);
            break;
        }
    }
    
    if (voiceId >= m_voices.size()) {
        spdlog::warn("No available voices for sound playback");
        return 0;
    }
    
    Voice& voice = m_voices[voiceId];
    voice.clipId = soundId;
    voice.playPosition = 0;
    voice.source.position = position;
    voice.source.volume = volume;
    voice.source.pitch = pitch;
    voice.source.playing = true;
    voice.active = true;
    
    // Calculate initial spatial audio
    UpdateSpatialAudio(voice.source, m_listenerPosition, m_listenerOrientation);
    
    return voiceId + 1;  // Return 1-based ID
}

void AudioEngine::PlayPunchSound(const PunchData& punchData, const Vec3& impactPoint) {
    // Select sound based on punch power
    uint32_t soundId;
    if (punchData.power > 0.7f) {
        soundId = m_heavyImpactSound;
    } else {
        soundId = m_lightImpactSound;
    }
    
    // Calculate pitch based on speed
    float pitch = 0.8f + (punchData.speed / 10.0f) * 0.4f;  // 0.8 to 1.2 range
    pitch = std::clamp(pitch, 0.5f, 2.0f);
    
    // Volume based on power
    float volume = 0.5f + punchData.power * 0.5f;
    volume *= m_categoryVolumes[SoundType::Impact];
    
    PlaySoundAtPosition(soundId, impactPoint, volume, pitch);
    
    spdlog::debug("Played punch sound - Power: {:.2f}, Pitch: {:.2f}, Volume: {:.2f}",
                 punchData.power, pitch, volume);
}

void AudioEngine::PlayWhooshSound(const Vec3& handPosition, const Vec3& velocity) {
    float speed = glm::length(velocity);
    if (speed < 1.0f) return;  // Too slow for whoosh
    
    // Select whoosh sound based on speed
    int soundIndex = std::min(2, static_cast<int>(speed / 3.0f));
    uint32_t soundId = m_whooshSounds[soundIndex];
    
    // Pitch based on speed
    float pitch = 0.8f + (speed / 8.0f) * 0.6f;
    pitch = std::clamp(pitch, 0.6f, 1.8f);
    
    // Volume based on speed
    float volume = std::min(speed / 6.0f, 1.0f) * 0.3f;  // Quieter than impacts
    volume *= m_categoryVolumes[SoundType::Whoosh];
    
    PlaySoundAtPosition(soundId, handPosition, volume, pitch);
}

void AudioEngine::PlayCriticalHitSound(const Vec3& position, float intensity) {
    float pitch = 1.0f + intensity * 0.3f;
    float volume = 0.8f + intensity * 0.2f;
    volume *= m_categoryVolumes[SoundType::Critical];
    
    PlaySoundAtPosition(m_criticalSound, position, volume, pitch);
}

void AudioEngine::UpdateSpatialAudio(SpatialAudioSource& source, const Vec3& listenerPos, const Quat& listenerRot) {
    if (!m_config.enable3D) {
        source.volume = 1.0f;
        return;
    }
    
    // Calculate distance attenuation
    float distance = CalculateDistance3D(source.position, listenerPos);
    float attenuation = 1.0f;
    
    if (distance > source.minDistance) {
        attenuation = source.minDistance / std::max(distance, source.minDistance);
        attenuation = std::min(attenuation, 1.0f);
    }
    
    // Calculate stereo positioning
    Vec2 stereoPos = CalculateStereoPosition(source.position, listenerPos, listenerRot);
    
    // Apply to source
    source.volume *= attenuation;
    
    // Store in voice for mixing (simplified)
    // In real implementation, these would be used in the audio mixing callback
}

float AudioEngine::CalculateDistance3D(const Vec3& sourcePos, const Vec3& listenerPos) {
    return glm::length(sourcePos - listenerPos);
}

Vec2 AudioEngine::CalculateStereoPosition(const Vec3& sourcePos, const Vec3& listenerPos, const Quat& listenerRot) {
    // Transform source position to listener space
    Vec3 relativePos = sourcePos - listenerPos;
    
    // Rotate by inverse of listener orientation
    Quat invRot = glm::conjugate(listenerRot);
    Vec3 localPos = invRot * relativePos;
    
    // Calculate stereo position (-1 = full left, +1 = full right)
    float stereoPos = std::clamp(localPos.x, -1.0f, 1.0f);
    
    return Vec2(stereoPos, 0.0f);  // Y component unused for now
}

void AudioEngine::StopAllSounds() {
    for (auto& voice : m_voices) {
        voice.active = false;
        voice.source.playing = false;
    }
}

void AudioEngine::SetMasterVolume(float volume) {
    m_masterVolume = std::clamp(volume, 0.0f, 1.0f);
}

void AudioEngine::SetCategoryVolume(SoundType category, float volume) {
    m_categoryVolumes[category] = std::clamp(volume, 0.0f, 1.0f);
}

} // namespace Quan