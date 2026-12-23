#version 450
// SKProject c_gui_vp.cpp::DM2_DRAW_WALL uses the raw color key and then
// the local IMG3 palette. This texture already owns that RGBA conversion.
layout(set = 2, binding = 0) uniform sampler2D wall_image;
layout(set = 3, binding = 0) uniform WallPanelSample {
    ivec4 source_rect;
    ivec4 destination_rect;
    ivec4 flip_flags;
} panel;
layout(location = 0) out vec4 out_color;

vec3 encode_srgb(vec3 linear_rgb) {
    vec3 x = clamp(linear_rgb, 0.0, 1.0);
    return mix(x * 12.92, 1.055 * pow(x, vec3(1.0 / 2.4)) - 0.055,
               greaterThan(x, vec3(0.0031308)));
}

void main() {
    ivec2 pixel = ivec2(gl_FragCoord.xy) - panel.destination_rect.xy;
    int sx = pixel.x * panel.source_rect.z / panel.destination_rect.z;
    int sy = pixel.y * panel.source_rect.w / panel.destination_rect.w;
    if ((panel.flip_flags.x & 1) != 0)
        sx = panel.source_rect.z - 1 - sx;
    if ((panel.flip_flags.x & 2) != 0)
        sy = panel.source_rect.w - 1 - sy;
    ivec2 source = panel.source_rect.xy + ivec2(sx, sy);
    vec4 color = texelFetch(wall_image, source, 0);
    if (color.a < 0.5) discard;
    // The preview target is UNORM; stand-alone panel tests use an sRGB target.
    if (panel.flip_flags.y != 0) color.rgb = encode_srgb(color.rgb);
    out_color = color;
}
