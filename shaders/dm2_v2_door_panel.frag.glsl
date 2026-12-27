#version 450
// SDL GPU SPIR-V fragment samplers use set 2, binding 0.
layout(set = 2, binding = 0) uniform sampler2D door_image;
layout(set = 3, binding = 0) uniform DoorOutput {
    vec4 flags;
} output_mode;
layout(location = 0) in vec2 panel_uv;
layout(location = 0) out vec4 out_color;

vec3 encode_srgb(vec3 linear_rgb) {
    vec3 x = clamp(linear_rgb, 0.0, 1.0);
    return mix(x * 12.92, 1.055 * pow(x, vec3(1.0 / 2.4)) - 0.055,
               greaterThan(x, vec3(0.0031308)));
}

void main() {
    vec4 source = texture(door_image, panel_uv);
    if (source.a < 0.5) discard;
    /* The preview's UNORM target stores display values directly. */
    if (output_mode.flags.x != 0.0) source.rgb = encode_srgb(source.rgb);
    out_color = source;
}
