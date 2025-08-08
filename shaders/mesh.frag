#version 450

// Inputs from vertex shader
layout(location = 0) in vec3 fragPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec2 fragTexCoord;
layout(location = 3) in vec4 fragColor;
layout(location = 4) in vec3 fragLightPos;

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
    // Basic lighting calculation
    vec3 lightDir = normalize(fragLightPos - fragPos);
    vec3 normal = normalize(fragNormal);
    
    // Diffuse lighting
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuse = diff * ubo.lightColor.rgb;
    
    // Ambient lighting
    vec3 ambient = vec3(0.3, 0.3, 0.3);
    
    // Rim lighting for better depth perception in VR
    vec3 viewDir = normalize(-fragPos); // Camera at origin in view space
    float rim = 1.0 - max(dot(viewDir, normal), 0.0);
    rim = pow(rim, 2.0);
    vec3 rimColor = vec3(0.2, 0.3, 0.4) * rim;
    
    // Combine lighting
    vec3 result = (ambient + diffuse + rimColor) * fragColor.rgb;
    
    // Damage flash effect
    if (ubo.damageFlash > 0.0) {
        // Red flash that fades
        vec3 flashColor = vec3(1.0, 0.2, 0.1);
        result = mix(result, flashColor, ubo.damageFlash);
        
        // Add energy pulse
        float pulse = sin(ubo.time * 20.0) * 0.5 + 0.5;
        result += flashColor * pulse * ubo.damageFlash * 0.3;
    }
    
    // Health-based tinting (passed through fragColor alpha)
    float health = fragColor.a;
    if (health < 0.3) {
        // Low health - darker and redder
        result *= vec3(1.0, 0.7, 0.7);
        result *= 0.8;
    }
    
    // Output with full alpha
    outColor = vec4(result, 1.0);
    
    // Add slight glow to edges for better visibility
    float edgeGlow = rim * 0.1;
    outColor.rgb += vec3(edgeGlow);
}