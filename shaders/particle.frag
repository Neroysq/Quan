#version 450

// Inputs from vertex shader
layout(location = 0) in vec2 fragTexCoord;
layout(location = 1) in vec4 fragColor;
layout(location = 2) in float fragLife;

// Output
layout(location = 0) out vec4 outColor;

// Uniforms
layout(binding = 0) uniform UniformBufferObject {
    mat4 model;
    mat4 view;
    mat4 proj;
    vec4 lightPos;
    vec4 lightColor;
    vec4 objectColor;
    float time;
    float damageFlash;
    vec2 padding;
} ubo;

void main() {
    // Create circular particle shape
    vec2 center = fragTexCoord - 0.5;
    float dist = length(center);
    
    // Soft circular falloff
    float alpha = 1.0 - smoothstep(0.3, 0.5, dist);
    
    // Add some inner glow
    float innerGlow = 1.0 - smoothstep(0.0, 0.2, dist);
    innerGlow *= innerGlow; // Square for sharper falloff
    
    // Life-based fade out
    float lifeFade = smoothstep(0.0, 0.1, fragLife) * smoothstep(1.0, 0.7, fragLife);
    alpha *= lifeFade;
    
    // Add energy based on life (young particles are brighter)
    float energy = smoothstep(0.0, 0.3, fragLife);
    
    // Color with energy boost
    vec3 color = fragColor.rgb;
    color += vec3(1.0, 0.8, 0.4) * innerGlow * energy * 0.5;
    
    // Add some sparkle effect
    float sparkle = sin(ubo.time * 15.0 + dist * 20.0) * 0.5 + 0.5;
    sparkle *= energy * innerGlow;
    color += vec3(1.0) * sparkle * 0.3;
    
    // Final color with alpha
    outColor = vec4(color, alpha * fragColor.a);
    
    // Discard nearly transparent pixels for performance
    if (outColor.a < 0.01) {
        discard;
    }
}