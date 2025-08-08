#version 450

// Vertex attributes
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in vec4 inColor;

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

// Outputs to fragment shader
layout(location = 0) out vec3 fragPos;
layout(location = 1) out vec3 fragNormal;
layout(location = 2) out vec2 fragTexCoord;
layout(location = 3) out vec4 fragColor;
layout(location = 4) out vec3 fragLightPos;

void main() {
    // Transform position
    vec4 worldPos = ubo.model * vec4(inPosition, 1.0);
    fragPos = worldPos.xyz;
    
    // Apply wobble effect for damage feedback
    if (ubo.damageFlash > 0.0) {
        float wobble = sin(ubo.time * 30.0) * ubo.damageFlash * 0.02;
        worldPos.x += wobble;
        worldPos.z += wobble * 0.5;
    }
    
    // Final position
    gl_Position = ubo.proj * ubo.view * worldPos;
    
    // Transform normal
    mat3 normalMatrix = transpose(inverse(mat3(ubo.model)));
    fragNormal = normalize(normalMatrix * inNormal);
    
    // Pass through other attributes
    fragTexCoord = inTexCoord;
    fragColor = inColor * ubo.objectColor;
    fragLightPos = ubo.lightPos.xyz;
}