#version 450
// SDL GPU SPIR-V fragment samplers use set 2, binding 0.
layout(set = 2, binding = 0) uniform sampler2D door_image;
layout(location = 0) in vec2 panel_uv;
layout(location = 0) out vec4 out_color;

void main() {
    vec4 source = texture(door_image, panel_uv);
    if (source.a < 0.5) discard;
    out_color = source;
}
