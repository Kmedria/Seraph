#version 450

layout(binding = 0) uniform UniformBufferObject {
    mat4 proj;
} ubo;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 normal;
layout(location = 2) in uint inColor;

layout(location = 0) out vec4 fragColor;

void main() {
    gl_Position = vec4(inPosition, 1.0f) * ubo.proj;

    float mag = min(max(length(inPosition), 0.1), 100);

    float scale = max(dot(normal, vec3(0.0f, -1.0f, 0.0f)), 0.01)*0.8 + max(0.2 / (mag*mag), 0.2) + 0.01;

    fragColor.r = scale * float((inColor >> 24) & 0xFF) / 255.0;
    fragColor.g = scale * float((inColor >> 16) & 0xFF) / 255.0;
    fragColor.b = scale * float((inColor >> 8) & 0xFF) / 255.0;
    fragColor.a = scale * float(inColor & 0xFF) / 255.0;
}