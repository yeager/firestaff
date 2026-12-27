#version 450
// SDL GPU SPIR-V vertex uniforms use set 1, binding 0.
layout(set = 1, binding = 0) uniform DoorPanel {
    mat4 view_projection;
    vec4 center_width;
    vec4 size_height;
    vec4 uv_rect;
} door;
layout(location = 0) out vec2 panel_uv;

void main() {
    const vec2 corners[6] = vec2[6](
        vec2(-0.5, -0.5), vec2(0.5, -0.5), vec2(-0.5, 0.5),
        vec2(-0.5, 0.5), vec2(0.5, -0.5), vec2(0.5, 0.5));
    vec2 corner = corners[gl_VertexIndex];
    vec3 position = door.center_width.xyz +
        vec3(corner.x * door.center_width.w,
             corner.y * door.size_height.x, 0.0);
    panel_uv = vec2(mix(door.uv_rect.x, door.uv_rect.z, corner.x + 0.5),
                    mix(door.uv_rect.w, door.uv_rect.y, corner.y + 0.5));
    gl_Position = door.view_projection * vec4(position, 1.0);
}
