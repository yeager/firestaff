#version 450
// Source RECT_0x2be+cell panel geometry; this does not establish a 3D face.
layout(set = 1, binding = 0) uniform WallPanelRect {
    vec4 destination;
    vec4 viewport;
} panel;

void main() {
    const vec2 corner[6] = vec2[6](
        vec2(0, 0), vec2(1, 0), vec2(0, 1),
        vec2(0, 1), vec2(1, 0), vec2(1, 1));
    vec2 pixel = panel.destination.xy +
        corner[gl_VertexIndex] * panel.destination.zw;
    vec2 clip = vec2(pixel.x * 2.0 / panel.viewport.x - 1.0,
                     1.0 - pixel.y * 2.0 / panel.viewport.y);
    gl_Position = vec4(clip, 0.0, 1.0);
}
