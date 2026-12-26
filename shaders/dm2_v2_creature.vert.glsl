#version 450
// Local mesh coordinates are projected into the source blit's viewport rect.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;
layout(set = 1, binding = 0) uniform CreatureProjection {
    vec4 destination;
    vec4 viewport_and_width;
} projection;
layout(location = 0) out vec3 world_position;
layout(location = 1) out vec3 world_normal;
layout(location = 2) out vec2 face_uv;
layout(location = 3) out vec3 world_tangent;
layout(location = 4) out vec3 world_bitangent;

void main() {
    float x = position.x / projection.viewport_and_width.z + 0.5;
    float y = 1.0 - position.y / 0.9;
    vec2 pixel = projection.destination.xy + vec2(x, y) * projection.destination.zw;
    vec2 clip = vec2(pixel.x * 2.0 / projection.viewport_and_width.x - 1.0,
                     1.0 - pixel.y * 2.0 / projection.viewport_and_width.y);
    gl_Position = vec4(clip, 0.5 - position.z, 1.0);
    world_position = position;
    world_normal = normal;
    face_uv = uv;
    world_tangent = vec3(1, 0, 0);
    world_bitangent = vec3(0, 1, 0);
}
