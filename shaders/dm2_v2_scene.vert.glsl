#version 450
// SDL GPU SPIR-V vertex uniforms use set 1, binding 0.
layout(set = 1, binding = 0) uniform Camera {
    mat4 view_projection;
    mat4 model;
    ivec4 selected_face;
} camera;
layout(location = 0) out vec3 world_position;
layout(location = 1) out vec3 world_normal;
layout(location = 2) out vec2 face_uv;
layout(location = 3) out vec3 world_tangent;
layout(location = 4) out vec3 world_bitangent;

void main() {
    const vec3 normal[6] = vec3[6](
        vec3( 1, 0, 0), vec3(-1, 0, 0),
        vec3( 0, 1, 0), vec3( 0,-1, 0),
        vec3( 0, 0, 1), vec3( 0, 0,-1));
    const vec3 tangent[6] = vec3[6](
        vec3( 0, 0,-1), vec3( 0, 0, 1),
        vec3( 1, 0, 0), vec3( 1, 0, 0),
        vec3( 1, 0, 0), vec3(-1, 0, 0));
    const int corner[6] = int[6](0, 1, 2, 2, 1, 3);
    int face = camera.selected_face.x < 0 ?
        gl_VertexIndex / 6 : camera.selected_face.x;
    int id = corner[gl_VertexIndex % 6];
    vec3 n = normal[face];
    vec3 t = tangent[face];
    vec3 b = cross(n, t);
    float u = ((id & 1) != 0) ? 0.5 : -0.5;
    float v = ((id & 2) != 0) ? 0.5 : -0.5;
    world_position = (camera.model * vec4(n * 0.5 + t * u + b * v, 1.0)).xyz;
    world_normal = normalize(mat3(camera.model) * n);
    world_tangent = normalize(mat3(camera.model) * t);
    world_bitangent = normalize(mat3(camera.model) * b);
    face_uv = vec2(u + 0.5, v + 0.5);
    gl_Position = camera.view_projection * vec4(world_position, 1.0);
}
