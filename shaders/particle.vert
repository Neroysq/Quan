#version 450

// Vertex attributes (instanced particles)
layout(location = 0) in vec3 inPosition;     // Quad vertex position
layout(location = 1) in vec2 inTexCoord;     // Quad texture coordinates

// Instance attributes
layout(location = 2) in vec3 inParticlePos;  // Particle world position
layout(location = 3) in vec4 inParticleColor; // Particle color and alpha
layout(location = 4) in float inParticleSize; // Particle size
layout(location = 5) in float inParticleLife; // Particle life (0-1)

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
layout(location = 0) out vec2 fragTexCoord;
layout(location = 1) out vec4 fragColor;
layout(location = 2) out float fragLife;

void main() {
    // Calculate billboard matrix (face camera)
    vec3 cameraRight = vec3(ubo.view[0][0], ubo.view[1][0], ubo.view[2][0]);
    vec3 cameraUp = vec3(ubo.view[0][1], ubo.view[1][1], ubo.view[2][1]);
    
    // Scale the quad by particle size
    vec3 vertexPosition = inParticlePos 
                        + cameraRight * inPosition.x * inParticleSize
                        + cameraUp * inPosition.y * inParticleSize;
    
    // Apply some random rotation based on particle position (cheap hash)
    float rotation = fract(sin(dot(inParticlePos.xy, vec2(12.9898, 78.233))) * 43758.5453) * 6.28318;
    float c = cos(rotation);
    float s = sin(rotation);
    
    // Rotate the vertex in billboard space
    vec2 rotatedVertex = vec2(
        inPosition.x * c - inPosition.y * s,
        inPosition.x * s + inPosition.y * c
    );
    
    vertexPosition = inParticlePos 
                   + cameraRight * rotatedVertex.x * inParticleSize
                   + cameraUp * rotatedVertex.y * inParticleSize;
    
    // Transform to clip space
    gl_Position = ubo.proj * ubo.view * vec4(vertexPosition, 1.0);
    
    // Pass data to fragment shader
    fragTexCoord = inTexCoord;
    fragColor = inParticleColor;
    fragLife = inParticleLife;
}