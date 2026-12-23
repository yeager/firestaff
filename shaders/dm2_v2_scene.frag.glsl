#version 450
// A direct-light GGX baseline with analytic distance extinction.
// SDL GPU SPIR-V fragment uniforms use set 3, binding 0.
layout(set = 2, binding = 0) uniform sampler2D face_image;
layout(set = 3, binding = 0) uniform MaterialLight {
    vec4 albedo_metallic;
    vec4 roughness_exposure;
    vec4 camera_position;
    vec4 light_position_intensity;
    vec4 light_color;
    vec4 fog_color_density;
    vec4 material_uv_rect;
    ivec4 material_mode_flip;
} scene;
layout(location = 0) in vec3 world_position;
layout(location = 1) in vec3 world_normal;
layout(location = 2) in vec2 face_uv;
layout(location = 0) out vec4 out_color;
const float PI = 3.14159265359;

// ACES-inspired fit for the optional HDR-lit scene. The V1 indexed HUD is
// composited later and must not pass through this display transform.
vec3 tone_map_scene(vec3 color) {
    vec3 x = max(color, vec3(0.0));
    return clamp((x * (2.51 * x + 0.03)) /
                 (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

vec3 encode_srgb(vec3 linear_rgb) {
    vec3 x = clamp(linear_rgb, 0.0, 1.0);
    return mix(x * 12.92, 1.055 * pow(x, vec3(1.0 / 2.4)) - 0.055,
               greaterThan(x, vec3(0.0031308)));
}

void main() {
    vec3 n = normalize(world_normal);
    vec3 v = normalize(scene.camera_position.xyz - world_position);
    vec3 to_light = scene.light_position_intensity.xyz - world_position;
    float distance2 = max(dot(to_light, to_light), 0.01);
    vec3 l = normalize(to_light);
    vec3 h = normalize(v + l);
    float nl = max(dot(n, l), 0.0);
    float nv = max(dot(n, v), 0.001);
    float nh = max(dot(n, h), 0.0);
    float vh = max(dot(v, h), 0.0);
    float metallic = clamp(scene.albedo_metallic.w, 0.0, 1.0);
    float roughness = clamp(scene.roughness_exposure.x, 0.04, 1.0);
    float alpha = roughness * roughness;
    float a2 = alpha * alpha;
    float denom = nh * nh * (a2 - 1.0) + 1.0;
    float d = a2 / max(PI * denom * denom, 0.0001);
    float k = (roughness + 1.0) * (roughness + 1.0) / 8.0;
    float g = nv / (nv * (1.0 - k) + k) *
              nl / (nl * (1.0 - k) + k);
    vec3 albedo = clamp(scene.albedo_metallic.rgb, 0.0, 1.0);
    if (scene.material_mode_flip.x != 0) {
        vec2 uv = face_uv;
        if ((scene.material_mode_flip.y & 1) != 0) uv.x = 1.0 - uv.x;
        if ((scene.material_mode_flip.y & 2) != 0) uv.y = 1.0 - uv.y;
        vec4 source = texture(face_image,
            scene.material_uv_rect.xy + uv * scene.material_uv_rect.zw);
        if (source.a < 0.5) discard;
        // Accepted IMG3 panels already carry source light and palette.
        // The live target is UNORM, so restore display RGB without applying
        // a second GGX light, fog, exposure, or tone curve to these pixels.
        out_color = vec4(encode_srgb(source.rgb), source.a);
        return;
    }
    vec3 f0 = mix(vec3(0.04), albedo, metallic);
    vec3 f = f0 + (1.0 - f0) * pow(1.0 - vh, 5.0);
    vec3 specular = d * g * f / max(4.0 * nv * nl, 0.001);
    vec3 diffuse = (1.0 - f) * (1.0 - metallic) * albedo / PI;
    vec3 radiance = scene.light_color.rgb *
        (scene.light_position_intensity.w / distance2);
    vec3 linear_color = (diffuse + specular) * radiance * nl;
    float distance_to_camera = length(scene.camera_position.xyz - world_position);
    float transmittance = exp(-max(scene.fog_color_density.w, 0.0) *
                              distance_to_camera);
    linear_color = mix(max(scene.fog_color_density.rgb, vec3(0.0)),
                       linear_color, transmittance);
    float exposure = max(scene.roughness_exposure.y, 0.0);
    vec3 mapped = tone_map_scene(linear_color * exposure);
    out_color = vec4(pow(mapped, vec3(1.0 / 2.2)), 1.0);
}
