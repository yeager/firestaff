/* CSB V2.2 source-scene GPU viewport. It must run in a dedicated current
 * OpenGL 3.3 context; M11's classic SDL renderer owns its own context. */
#include "csb_v22_gl_api.h"
#include <SDL3/SDL.h>

#include "csb_v22_gl_renderer.h"
#include "csb_v22_gl_volume.h"
#include "csb_v22_horizontal_source_mean.h"
#include "csb_v22_actor_detail.h"
#include "csb_v22_brdf_lut.h"
#include "csb_v22_ceiling_pbr.h"
#include "csb_v22_render_extent.h"
#include "csb_v22_wall_ubo.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_wall_contact.h"
#include "csb_v22_torch_wall_mask.h"
#include "csb_v22_focus_budget.h"
#include "csb_v22_shadow_cull.h"
#include "csb_v22_glide.h"
#include "csb_v22_soft_texture.h"

/* SDL_LoadPNG needs SDL 3.4. The packaged builds also use SDL 3.2. */
#define STBI_ONLY_PNG
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include "../../third_party/stb/stb_image.h"
#include <math.h>

_Static_assert(CSB_V22_WIDE_MAX_WALLS == 372, "Update the wall shader bound");
_Static_assert(CSB_V22_WALL_UBO_MAX_MASKS == 186, "Update the mask shader bound");
_Static_assert(CSB_V22_TORCH_MASK_WORDS == 12 &&
               CSB_V22_TORCH_MASK_LIGHTS == 16 &&
               CSB_V22_GL_MAX_ACTORS >= CSB_V22_TORCH_MASK_LIGHTS,
               "Update the torch wall mask shader layout");
_Static_assert(CSB_V22_ENV_PREFILTER_LEVELS == 7,
               "Update the environment roughness shader scale");
_Static_assert(CSB_V22_FOCUS_CAPACITY == 128,
               "Update the focus shader candidate array");
_Static_assert(CSB_V22_GL_MAX_ACTORS == 32,
               "Update the actor contact and shadow shader arrays");
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define CSB_V22_ENV_CACHE_SLOTS 4
#define CSB_V22_HOST_TEXTURE_UNITS 11

typedef struct CSB_V22_GLHostBindings {
    GLint program, vao, array_buffer, uniform_buffer, active_texture;
    GLint texture_2d[CSB_V22_HOST_TEXTURE_UNITS];
    GLint texture_array[CSB_V22_HOST_TEXTURE_UNITS];
    GLint sampler[CSB_V22_HOST_TEXTURE_UNITS];
} CSB_V22_GLHostBindings;

static void capture_host_bindings(CSB_V22_GLHostBindings *host)
{
    int unit;
    glGetIntegerv(GL_CURRENT_PROGRAM, &host->program);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &host->vao);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &host->array_buffer);
    glGetIntegerv(GL_UNIFORM_BUFFER_BINDING, &host->uniform_buffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &host->active_texture);
    for (unit = 0; unit < CSB_V22_HOST_TEXTURE_UNITS; ++unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &host->texture_2d[unit]);
        glGetIntegerv(GL_TEXTURE_BINDING_2D_ARRAY, &host->texture_array[unit]);
        glGetIntegerv(GL_SAMPLER_BINDING, &host->sampler[unit]);
    }
    glActiveTexture(host->active_texture);
}

/* Restore the indexed binding before restoring the generic binding,
 * because both BindBufferBase and BindBufferRange also change the latter. */
static void restore_wall_binding(GLint buffer, GLint64 start, GLint64 size)
{
    if (buffer && size > 0)
        glBindBufferRange(GL_UNIFORM_BUFFER, 0, (GLuint)buffer,
                          (GLintptr)start, (GLsizeiptr)size);
    else
        glBindBufferBase(GL_UNIFORM_BUFFER, 0, (GLuint)buffer);
}

static void restore_host_bindings(const CSB_V22_GLHostBindings *host)
{
    int unit;
    for (unit = 0; unit < CSB_V22_HOST_TEXTURE_UNITS; ++unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, (GLuint)host->texture_2d[unit]);
        glBindTexture(GL_TEXTURE_2D_ARRAY, (GLuint)host->texture_array[unit]);
        glBindSampler((GLuint)unit, (GLuint)host->sampler[unit]);
    }
    glActiveTexture(host->active_texture);
    glUseProgram((GLuint)host->program);
    glBindVertexArray((GLuint)host->vao);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)host->array_buffer);
    glBindBuffer(GL_UNIFORM_BUFFER, (GLuint)host->uniform_buffer);
}

typedef struct CSB_V22_GLActorTexture {
    GLuint id, detail_id;
    uint8_t *rgba, *provided_detail;
    int width, height;
    int has_provided_detail, mipmapped, soft;
    uint64_t texture_id;
    uint64_t used_at;
    int valid;
} CSB_V22_GLActorTexture;

typedef struct { unsigned short index[4]; float normal[3]; } DoorReliefFace;
#include "csb_v22_iron_grate.inc"
#include "csb_v22_timber_door.inc"
#include "csb_v22_riveted_door.inc"
#include "csb_v22_ra_door.inc"
_Static_assert(sizeof(ra_faces) <= sizeof(riveted_faces), "Door vertex capacity");
_Static_assert(sizeof(grate_faces) <= sizeof(riveted_faces), "Door vertex capacity");
_Static_assert(sizeof(timber_faces) <= sizeof(riveted_faces), "Door vertex capacity");
enum { DOOR_VERTEX_COUNT = 6 * (sizeof(riveted_faces) / sizeof(*riveted_faces)) };

typedef struct CSB_V22_GLState {
    float door_vertices[DOOR_VERTEX_COUNT * CSB_V22_DRAW_VERTEX_FLOATS];
    int width, height;
    int scene_width, scene_height;
    float background_rgb[3];
    float atmosphere_density;
    float volumetric_scattering;
    int environment_quarter_turn;
    int horizontal_source_flip;
    int floor_normal_filter, ceiling_normal_filter;
    int horizontal_map_x, horizontal_map_y, horizontal_map_direction;
    float stone_rooms[CSB_V22_GL_MAX_STONE_ROOMS][4];
    int stone_room_count;
    float stone_fittings[2][CSB_V22_GL_MAX_STONE_FITTINGS][4];
    int stone_fitting_count;
    float door_windows[CSB_V22_GL_MAX_DOOR_WINDOWS][8];
    int door_window_count;
    float ceiling_source_mean[3], floor_source_mean[3];
    /* The F31 detail atlas normally uses fixed source-row gradients.
     * Keep an exact upload receipt so palette transitions can retain it. */
    uint8_t uploaded_detail[CSB_V22_F31_ATLAS_RGBA_BYTES];
    int uploaded_detail_valid, uploaded_environment_valid;
    int hdr_lighting;
    float exposure;
    float source_specular_light, source_fog_light;
    float bloom_strength;
    float reflection_blur;
    float diffuse_ibl_strength;
    float integrated_reflection;
    float temporal_weight;
    float motion_blur_strength;
    float contact_occlusion_strength, actor_contact_strength;
    float depth_of_field_strength;
    float planar_height, planar_strength, planar_ripple_amplitude, planar_ripple_phase;
    GLuint planar_fbo, planar_color, planar_depth;
    float torch_shadow_radius, torch_floor_bounce, torch_specular_radius, rough_diffuse_strength, specular_occlusion_strength, wall_vertical_contact_strength;
    int torch_actor_shadows, key_actor_shadows;
    int temporal_aa, history_valid, history_index;
    unsigned int jitter_index;
    float previous_view_projection[16], previous_jitter[2];
    float previous_actor_x[CSB_V22_GL_MAX_ACTORS];
    float previous_actor_y[CSB_V22_GL_MAX_ACTORS];
    float previous_actor_z[CSB_V22_GL_MAX_ACTORS];
    float previous_torch_intensity[CSB_V22_GL_MAX_ACTORS];
    float previous_torch_emission[CSB_V22_GL_MAX_ACTORS];
    uint32_t previous_actor_key[CSB_V22_GL_MAX_ACTORS];
    uint64_t previous_deformation_id[CSB_V22_GL_MAX_ACTORS];
    int previous_deformation_count[CSB_V22_GL_MAX_ACTORS];
    float *previous_positions[CSB_V22_GL_MAX_ACTORS];
    size_t previous_position_capacity[CSB_V22_GL_MAX_ACTORS];
    GLuint previous_position_vbo;
    uint64_t history_signature;
    GLuint scene_program, structure_program, no_torch_structure_program, temporal_program, bloom_program, bloom_resolve_program, contact_program, display_program, native_display_program;
    int shared_output, hdr_frame_valid;
    float hdr_output_headroom;
    GLuint hdr_display_color;
    GLuint vao, vbo, scene_vao, scene_vbo, wall_ubo, index_buffer;
    float *scene_vertices;
    size_t scene_vertex_bytes;
    uint64_t scene_uploads, scene_vertex_hash;
    float *indexed_vertices;
    GLuint albedo, detail, environment, irradiance, brdf_lut;
    GLuint field_sampler;
    GLuint volume_programs[3];
    CSB_V22_GLVolume volumes[CSB_V22_GL_MAX_VOLUMES];
    int volume_count;
    GLuint shared_maps[3];
    GLfloat shared_rects[11][4];
    int shared_ready;
    int shared_resolution;
    GLuint stone_maps;
    float shared_anisotropy;
    CSB_V22_GLActorTexture actor_textures[CSB_V22_GL_MAX_ACTORS];
    uint64_t actor_texture_epoch, actor_texture_uploads;
    GLuint hdr_fbo, hdr_color, hdr_depth, motion_color;
    GLint hdr_filter;
    GLuint temporal_fbo, temporal_color[2], history_depth;
    GLuint display_fbo, display_color, bloom_fbo, bloom_color;
    /* The view behind a wall that Thieves' Eye opens, and its mask. */
    GLuint behind_color, behind_used, hole_mask, hole_program, rim_program;
    uint64_t hole_mask_id;
    int rim_set; /* The wall ahead gets the inside of the tunnel. */
    float rim_box[4], rim_plane, rim_glow[3];
    int behind_hdr;
    GLuint bloom_resolve_fbo, bloom_resolve_color, contact_fbo, contact_color;
    GLuint focus_program, focus_fbo, focus_color;
    uint8_t *readback;
    float environment_cache[CSB_V22_ENV_CACHE_SLOTS][CSB_V22_ENV_FLOATS];
    float irradiance_cache[CSB_V22_ENV_CACHE_SLOTS][CSB_V22_ENV_FLOATS];
    float prefiltered_cache[CSB_V22_ENV_CACHE_SLOTS]
                           [CSB_V22_ENV_PREFILTER_FLOATS];
    int environment_cache_valid[CSB_V22_ENV_CACHE_SLOTS];
    int environment_cache_current;
} CSB_V22_GLState;

/* HDR previews use a camera-mounted lantern with inverse-square falloff.
 * The source-derived environment retains the original preview lighting. */
static int environment_is_hdr(const float *environment)
{
    size_t i;
    for (i = 0; i < CSB_V22_ENV_FLOATS; ++i)
        if (environment[i] > 1.0f) return 1;
    return 0;
}

static const char scene_vertex_source[] =
    "#version 330 core\n"
    "layout(location=0) in vec3 position;\n"
    "layout(location=1) in vec2 texture_uv;\n"
    "layout(location=2) in vec3 surface_normal;\n"
    "layout(location=3) in vec3 previous_position;\n"
    "uniform int deformation_motion;out vec3 previous_world_pos;\n"
    "out vec2 vertex_uv; out vec3 decal_uvq; out vec3 world_pos; out vec3 world_normal;\n"
    "uniform int decal_mode;uniform vec3 decal_normal;\n"
    "uniform mat4 view_projection; uniform vec2 jitter_ndc;\n"
    "uniform int rock_surface;uniform vec2 rock_origin;uniform vec3 rock_basis;"
    "out vec3 golem_yza;"
#include "csb_v22_golem_pose_glsl.inc"
    "void main(){vertex_uv=texture_uv;world_pos=position;"
    "previous_world_pos=deformation_motion!=0?previous_position:position;"
    "decal_uvq=vec3(texture_uv,surface_normal.x);"
    "golem_yza=vec3(0.0);"
    "if(rock_surface==2&&rock_basis.x==1.0)golem_yza.x=texture_uv.x-0.5;"
    "if(rock_surface==2&&rock_basis.x==0.0)golem_yza.xy=texture_uv-vec2(0.01,0.5);"
    "if(rock_surface==3){vec2 xz=position.xz-rock_origin;"
    "golem_yza=golem_rest(vec2(position.y,dot(rock_basis.yx,xz)),texture_uv,rock_basis.x);}"
    "world_normal=decal_mode!=0?decal_normal:surface_normal;"
    "gl_Position=view_projection*vec4(position,1.0);"
    "gl_Position.xy+=jitter_ndc*gl_Position.w;}\n";
static const char scene_fragment_source[] =
    "#version 330 core\n"
    "in vec2 vertex_uv; in vec3 decal_uvq; in vec3 world_pos; in vec3 world_normal;\n"
    "in vec3 previous_world_pos;uniform int deformation_motion;\n"
    "#ifdef CSB_STRUCTURE\nconst int decal_mode=0;\n#else\nuniform int decal_mode;\n#endif\n"
    "layout(location=0) out vec4 result;"
    "layout(location=1) out vec4 motion;\n"
    "#ifdef CSB_STRUCTURE\nconst int field_mode=0;\n#else\nuniform int field_mode;\n#endif\nuniform vec2 field_offset;uniform vec3 field_joined;"
    "uniform sampler2D albedo_atlas; uniform sampler2D shadow_atlas;\n"
    "uniform sampler2D detail_atlas;\n"
    "uniform sampler2D environment_map;\n"
    "uniform sampler2D diffuse_irradiance;\n"
    "uniform sampler2D brdf_lut;\n"
    "uniform sampler2DArray shared_color,shared_normal,shared_orm;\n"
    "uniform float shared_anisotropy;"
    "uniform vec4 shared_rects[11];uniform int shared_enabled;\n"
    /* The openings between the bars of a door window (color 10 of G441 and
     * G445, DUNVIEW.C F0111). Two corners each, in party space. */
    "uniform int door_window_count;uniform vec4 door_windows[24];\n"
    "bool door_window(vec3 p){for(int i=0;i<door_window_count;i++){"
    "vec4 lo=door_windows[2*i];vec3 hi=door_windows[2*i+1].xyz;"
    "if(any(lessThan(p,lo.xyz))||any(greaterThan(p,hi)))continue;"
    "if(lo.w<0.5)return true;"
    "vec3 q=(p-lo.xyz)/(hi-lo.xyz);float side=hi.x-lo.x>hi.z-lo.z?q.x:q.z;"
    "vec2 a=vec2(2.0*side-1.0,max(q.y-0.5,0.0)*1.85);if(dot(a,a)<1.0)return true;}return false;}\n"
    "#ifdef CSB_STRUCTURE\nconst int source_mask=1,actor_detail_mips=0;\n"
    "#else\nuniform int source_mask,actor_detail_mips;\n#endif\n"
    "uniform int floor_normal_filter,ceiling_normal_filter;\n"
    "uniform float material_metallic,emissive_strength,emissive_core; uniform int metallic_bands,emissive_bands;\n"
    "#ifdef CSB_STRUCTURE\nconst int chest_wood=0,sculpt_skin=0;const float sculpt_light=1.0;\n#else\nuniform int chest_wood,sculpt_skin;uniform float sculpt_light,veil_opacity;uniform vec2 veil_hem,fountain;\n"
#include "../engine/dm1_modern_fountain_water_gl.inc"
    "#endif\n"
    "uniform float atmosphere_density,reflection_blur,diffuse_ibl_strength,integrated_reflection;\n"
    "uniform float volumetric_scattering,source_specular_light,source_fog_light;\n"
    "uniform sampler2D planar_map; uniform int planar_pass;\n"
    "uniform float planar_height,planar_strength,planar_ripple_amplitude,planar_ripple_phase;"
    "uniform vec2 scene_extent;uniform vec4 floor_source_rect,ceiling_source_rect;\n"
    "uniform vec3 ceiling_source_mean,floor_source_mean;\n"
    "uniform int horizontal_source_flip;uniform mat4 horizontal_projection;\n"
    "uniform vec3 horizontal_map_pose;\n"
    "uniform float environment_turn;\n"
    "uniform int hdr_lighting;\n"
    "uniform mat4 previous_view_projection; uniform vec2 previous_jitter;\n"
    "uniform vec4 previous_offset_owner;uniform vec3 scene_eye;\n"
    "uniform int actor_contact_count; uniform vec4 actor_contacts[32];\n"
    "uniform float actor_contact_weights[32],actor_contact_strength;\n"
    "uniform int actor_shadow_count,key_actor_shadows; uniform vec4 actor_shadows[32];\n"
    "uniform uint receiver_shadow_bit,receiver_key_bits;\n"
    "uniform uvec4 receiver_torch_masks[4];\n"
    "uniform uvec4 torch_actor_masks[4];\n"
    "uniform float actor_shadow_bottoms[32];\n"
    "#ifdef CSB_NO_TORCHES\nconst int torch_light_count=0;\n"
    "#else\nuniform int torch_light_count;\n#endif\n"
    "uniform vec4 torch_lights[16];\n"
    /* The torch of the party, and the light around it. */
    "uniform vec3 stone_lamp,party_key;\n"
    "uniform vec3 torch_colors[16];\n"
    "uniform uvec4 torch_wall_masks[48];\n"
    "uniform int wall_count;"
    "layout(std140) uniform WallData {vec4 wall_segments[372];"
    "vec4 wall_info[372]; vec4 wall_masks[186];};\n"
    "const float pi=3.14159265359;\n"
    "float cross2(vec2 a,vec2 b){return a.x*b.y-a.y*b.x;}"
    "uniform float torch_shadow_radius,torch_floor_bounce,torch_specular_radius,rough_diffuse_strength,specular_occlusion_strength,wall_vertical_contact_strength;\n"
#include "csb_v22_grate_mask_glsl.inc"
#include "csb_v22_shadow_projection_glsl.inc"
#include "csb_v22_rock_projection_glsl.inc"
    "float torch_wall_occlusion(int j,vec3 light,vec3 point){"
    "vec2 ray=point.xz-light.xz;vec4 wall=wall_segments[j];"
    "vec2 a=wall.xy-light.xz,edge=wall.zw-wall.xy;"
    "float denominator=cross2(ray,edge);"
    "if(abs(denominator)<1e-6)return 0.0;"
    "float t=cross2(a,edge)/denominator,u=cross2(a,ray)/denominator;"
    "if(t<=0.01||t>=0.99)return 0.0;"
    "float y=mix(light.y,point.y,t);vec4 info=wall_info[j];"
    "vec2 height=info.xy;"
    /* Project the finite flame onto solid walls and F0111 door zones.
     * Bound the projected footprint at grazing angles. */
    "float ry=0.0,ru=0.0,correlation=0.0;"
    "if(torch_shadow_radius>0.0){"
    "vec3 footprint=flame_wall_footprint(ray,edge,point.y-light.y,torch_shadow_radius,t);"
    "ru=footprint.x;ry=footprint.y;correlation=footprint.z;}"
    "if(info.z>=0.0){vec4 mask=wall_masks[int(info.z)];"
    "if(u< -ru||u>1.0+ru||y<height.x-ry||y>height.y+ry)return 0.0;"
    "if(cross2(edge,light.xz-wall.xy)<0.0){u=1.0-u;correlation=-correlation;}"
    "float h=max(height.y-height.x,1e-6);"
    "return door_shadow_fraction_projected(shadow_atlas,vec2(u,(y-height.x)/h),"
    "vec2(ru,ry/h),mask,shared_rects[3],correlation);"
    "}if(torch_shadow_radius<=0.0)"
    "return u>=0.0&&u<=1.0&&y>=height.x&&y<=height.y?1.0:0.0;"
    "float horizontal=smoothstep(-ru,ru,min(u,1.0-u));"
    "float vertical=smoothstep(-ry,ry,min(y-height.x,height.y-y));"
    "return horizontal*vertical;}\n"
    "float torch_visibility(int light_index,vec3 point){"
    "vec3 light=torch_lights[light_index].xyz;float occlusion=0.0;"
    "for(int word=0;word<12;word++){if(word*32>=wall_count)break;"
    "uint bits=torch_wall_masks[light_index*3+word/4][word%4];"
    "for(int bit=0;bits!=0u;bit++){uint active_bit=bits&1u;bits>>=1;"
    "if(active_bit==0u)continue;"
    "occlusion+=torch_wall_occlusion(word*32+bit,light,point);"
    "if(occlusion>=1.0)return 0.0;}}"
    "return 1.0-occlusion;}\n"
    /* Body proxies cast onto world surfaces and other creatures.
     * A torch inside its own actor proxy does not shadow its light. */
    "float body_visibility(vec3 light,vec3 point,uint bits,float radius){float visibility=1.0;"
    "for(int j=0;bits!=0u;j++){uint include_body=bits&1u;bits>>=1;"
    "if(include_body==0u)continue;vec4 b=actor_shadows[j];"
    "vec2 margin=vec2(b.z*1.65);"
    "if(any(lessThan(b.xy+margin,min(light.xz,point.xz)))||"
    "any(greaterThan(b.xy-margin,max(light.xz,point.xz))))continue;"
    "vec3 center=vec3(b.x,actor_shadow_bottoms[j]+b.w*0.5,b.y);"
    "vec3 scale=vec3(b.z,b.w*0.5,b.z);"
    "vec3 a=(light-center)/scale,d=(point-light)/scale;"
    "if(dot(a,a)<=1.0)continue;"
    "float t=clamp(-dot(a,d)/max(dot(d,d),1e-8),0.0,1.0);"
    "if(t<=0.01||t>=0.99)continue;"
    "float distance=length(a+t*d);"
    "float penumbra=clamp(radius*(1.0-t)/b.z,0.001,0.65);"
    "visibility*=smoothstep(1.0-penumbra,1.0+penumbra,distance);"
    "if(visibility<=0.001)return 0.0;}return visibility;}\n"
    "float actor_visibility(int index,vec3 point){"
    "return body_visibility(torch_lights[index].xyz,point,"
    "torch_actor_masks[index/4][index%4],torch_shadow_radius);}\n"
#include "csb_v22_pit_lighting_glsl.inc"
#include "csb_v22_atmosphere_glsl.inc"
#include "csb_v22_scatter_sampling_glsl.inc"
    /* Integrate only the ray interval inside each flame's finite light
     * sphere. Six midpoint samples share the surface shadow geometry.
     * Near a flame, angular sampling resolves the inverse-square peak.
     * The Henyey-Greenstein phase favors a restrained forward lobe. */
    "vec3 torch_inscatter(vec3 eye,vec3 point,float distance_to_eye,bool pit_shaft){"
    "if(atmosphere_density<=0.0||volumetric_scattering<=0.0||"
    "torch_light_count==0||distance_to_eye<1e-4)return vec3(0.0);"
    "vec3 ray=(point-eye)/distance_to_eye;vec3 integral=vec3(0.0);"
    "const float g=0.35;"
    "for(int i=0;i<torch_light_count;i++){"
    "vec3 to_light=torch_lights[i].xyz-eye;"
    "float b=dot(to_light,ray),disc=2.25-dot(to_light,to_light)+b*b;"
    "if(disc<=0.0)continue;float root=sqrt(disc);"
    "float lo=max(0.0,b-root),hi=min(distance_to_eye,b+root);"
    "if(hi<=lo)continue;"
    "ScatterInterval interval=scatter_interval(b,max(dot(to_light,to_light)-b*b,0.0),lo,hi);"
    /* A wall blocks a sample only if it lies between that sample and the
     * flame. All samples lie between both ends of the interval. Most walls
     * have the flame and both ends on one side, so one test drops them. */
    "vec3 places[6];float steps[6],distances[6],occlusion[6];"
    "for(int j=0;j<6;j++){distances[j]=scatter_sample(interval,j,steps[j]);"
    "places[j]=eye+ray*distances[j];occlusion[j]=0.0;}"
    "vec2 first=eye.xz+ray.xz*lo,last=eye.xz+ray.xz*hi;"
    "for(int word=0;word<12;word++){if(word*32>=wall_count)break;"
    "uint bits=torch_wall_masks[i*3+word/4][word%4];"
    "for(int bit=0;bits!=0u;bit++){uint active_bit=bits&1u;bits>>=1;"
    "if(active_bit==0u)continue;vec4 wall=wall_segments[word*32+bit];"
    "vec2 edge=wall.zw-wall.xy;float side=cross2(wall.xy-torch_lights[i].xz,edge);"
    "if(side*cross2(wall.xy-first,edge)>0.0&&side*cross2(wall.xy-last,edge)>0.0)continue;"
    "for(int j=0;j<6;j++)if(occlusion[j]<1.0)"
    "occlusion[j]+=torch_wall_occlusion(word*32+bit,torch_lights[i].xyz,places[j]);}}"
    "for(int j=0;j<6;j++){float t=distances[j],step_length=steps[j];"
    "vec3 sample_pos=places[j],delta=torch_lights[i].xyz-sample_pos;"
    "float d2=dot(delta,delta);"
    "float mu=dot(delta,ray)*inversesqrt(max(d2,1e-6));"
    "float inv=inversesqrt(max(1.0+g*g-2.0*g*mu,0.01));"
    "float phase=(1.0-g*g)/(4.0*pi)*inv*inv*inv;"
    "float fade=1.0-smoothstep(0.81,2.25,d2);"
    "float visibility=max(1.0-occlusion[j],0.0);"
    "if(pit_shaft)visibility*=pit_scatter_visibility(sample_pos,torch_lights[i].xyz,"
    "floor(point.xz+vec2(0.5))); "
    /* Match surface lighting: a creature between a flame and a
     * scattering sample also occludes that sample's incident light. */
    "if(actor_shadow_count>0&&visibility>0.0)"
    "visibility*=actor_visibility(i,sample_pos);"
    /* Light traverses the medium on both legs of the scattering path. */
    "integral+=atmospheric_transmission(atmosphere_density,t+sqrt(d2))*torch_lights[i].w*fade*"
    "visibility*phase*step_length/max(d2,0.04)*torch_colors[i];}}"
    "return integral*atmosphere_density*"
    "0.65*volumetric_scattering;}\n"
#include "csb_v22_ggx_glsl.inc"
#include "csb_v22_rough_diffuse_glsl.inc"
#include "csb_v22_specular_occlusion_glsl.inc"
    /* GGX direct lighting for the bounded, world-space flame sources. */
    "vec3 torch_brdf(vec3 n,vec3 v,vec3 l,vec3 albedo,float metal,float rough,float angular_radius){"
    "float nl=max(dot(n,l),0.0),nv=max(dot(n,v),0.001);"
    "vec3 h=normalize(l+v);float nh=max(dot(n,h),0.0),vh=clamp(dot(v,h),0.0,1.0);"
    /* Approximate the finite flame's angular extent in the GGX lobe.
     * Broaden the distribution and masking together, preserving its
     * normalization as the highlight grows. Diffuse remains unchanged. */
    "float a=rough*rough,a2=min(1.0,a*a+0.5*angular_radius*angular_radius);"
    "float denom=nh*nh*(a2-1.0)+1.0;"
    "float d=a2/(pi*denom*denom);"
    "float g=ggx_smith_g(nl,nv,a2);"
    "vec3 f0=mix(vec3(0.04),albedo,metal);"
    "vec3 f=f0+(vec3(1.0)-f0)*pow(1.0-vh,5.0);"
    "vec3 spec=d*g*f/max(4.0*nl*nv,0.001);"
    "return (albedo*(1.0-metal)*(vec3(1.0)-f)/pi*rough_diffuse(n,v,l,rough,rough_diffuse_strength)+spec)*nl;}\n"
#include "csb_v22_normal_filter_glsl.inc"
    "in vec3 golem_yza;"
#include "csb_v22_golem_projection_glsl.inc"
#include "csb_v22_material_tint_glsl.inc"
#include "csb_v22_horizontal_tint_glsl.inc"
    /* Quadratic B-spline on visible source colours only. G248's empty
     * cells store palette 10 (flesh), which must never tint their edges.
     * Coverage uses the source alpha independently of its color. */
    "vec4 grate_tint(sampler2D atlas,vec2 uv,vec4 rect){"
    "vec2 sz=vec2(textureSize(atlas,0));"
    "ivec2 lo=ivec2(rect.xy*sz),hi=ivec2(rect.zw*sz);"
    "ivec2 center=ivec2(uv*sz);vec2 f=uv*sz-vec2(center)-0.5;"
    "vec2 l=0.5*(0.5-f)*(0.5-f),r=0.5*(0.5+f)*(0.5+f);"
    "vec2 w[3]=vec2[](l,1.0-l-r,r);vec4 sum=vec4(0.0);"
    "for(int y=0;y<3;++y)for(int x=0;x<3;++x){"
    "ivec2 p=clamp(center+ivec2(x-1,y-1),lo,hi);"
    "vec4 c=texelFetch(atlas,p,0);sum+=c*(c.a*w[x].x*w[y].y);}"
    "return sum/max(sum.a,0.0001);}"

#include "csb_v22_timber_glsl.inc"
#include "csb_v22_riveted_glsl.inc"
#include "csb_v22_horizontal_map_glsl.inc"
#include "csb_v22_stone_grain_glsl.inc"
#include "csb_v22_wall_contact_glsl.inc"
#include "csb_v22_frame_map_glsl.inc"
    "vec2 env_uv(vec3 d){d=normalize(d);return vec2(atan(d.z,d.x)/"
    "(2.0*pi)+0.5+environment_turn,acos(clamp(d.y,-1.0,1.0))/pi);}\n"
#include "csb_v22_uv_jacobian_glsl.inc"
#include "csb_v22_wall_parallax_glsl.inc"
#include "csb_v22_carved_stone_glsl.inc"
    "\n#ifdef CSB_STRUCTURE\n#define rock_surface 0\n#endif\n"
    "void main(){\n"
    /* Sample the unwrapped coordinates so the implicit derivatives remain
     * continuous across G076/G077 tile boundaries. The field sampler wraps
     * both axes and filters the source mask through its mip chain. */
    "\n#ifdef CSB_STONE\nif(field_mode==3){energy_door(vertex_uv);return;}\n#endif\n"
    "if(field_mode!=0){vec2 fuv=vertex_uv*4.0+field_offset;"
    "vec4 field=texture(albedo_atlas,fuv);"
    /* F0113 draws G076 and F0115 draws G077 at their source square.
     * Modern fields are emissive, but traverse the same medium as the
     * surrounding scene. Preserve source coverage and attenuate only RGB. */
    "float field_cover=field.a*0.42;"
    "\n#ifdef CSB_STONE\n"
    /* Each spark has a bright middle and a halo, and a thin haze of their
     * mixed color lies between them. */
    "float field_lod=log2(float(textureSize(albedo_atlas,0).x))-5.0;"
    "vec2 field_dx=dFdx(fuv),field_dy=dFdy(fuv);"
    "float field_far=max(0.0,4.0+0.5*log2(max(dot(field_dx,field_dx),dot(field_dy,field_dy))+1e-9));"
    "vec4 halo=textureLod(albedo_atlas,fuv,field_lod+1.0+field_far);"
    "vec4 haze=textureLod(albedo_atlas,fuv,field_lod+3.0+field_far);"
    "float field_core=field.a*field.a;"
    /* Slow waves dim the sparks here and there, so that the four by four
     * tiles do not show. The haze thins out toward the edge. */
    "float field_turn=field_offset.y*6.2832;vec2 fw=vertex_uv+vec2(field_joined.z,0.0);"
    "float field_wave=0.72+0.42*sin(fw.x*19.0+field_turn+2.0*sin(fw.y*9.0-field_turn))"
    "*sin(fw.y*15.0+1.7*sin(fw.x*8.0+field_turn));"
    /* Fields in neighbouring squares run on into each other. */
    "fw=vertex_uv;vec2 field_side=smoothstep(vec2(0.0),vec2(0.05),min(fw+vec2(field_joined.x,0.0),1.0-fw+vec2(field_joined.y,0.0)));"
    "float field_edge=field_side.x*field_side.y;"
    "field_cover=0.10*field_edge+0.30*field_core*field_wave;"
    "vec3 field_light=(field.rgb*field_core*(1.4+1.6*field_core)+halo.rgb*halo.a*1.1*field_edge"
    "+vec3(0.5,0.7,0.9)*field_core*field_core*field_core*0.7)*field_wave"
    "+haze.rgb*haze.a*0.30*field_edge;"
    /* G077 is a lattice of dots and bars. Draw the cage as strands of
     * energy in its colors: one lattice in the plane and a dimmer one
     * behind it, with pulses that run along the strands. */
    "if(field_mode==2){vec4 mean=textureLod(albedo_atlas,vec2(0.5),16.0);"
    "vec3 tone=mean.rgb/max(mean.a,0.05);tone/=max(max(tone.r,tone.g),max(tone.b,0.05));"
    "vec3 field_ray=normalize(world_pos-scene_eye);field_light=vec3(0.0);field_cover=0.0;"
    "for(int layer=0;layer<2;layer++){float deep=float(layer);"
    "vec2 p=vertex_uv+vec2(1.0,-1.0)*field_ray.xy*(deep*0.42/max(-field_ray.z,0.3));"
    "vec2 q=p*vec2(6.0,5.0)+deep*0.5+vec2(0.055*sin(p.y*21.0+field_turn*2.0+deep),0.055*sin(p.x*23.0-field_turn*2.0+2.0*deep));"
    "vec2 off=abs(fract(q)-0.5)/vec2(6.0,5.0),wide=max(fwidth(vertex_uv),vec2(0.0001));"
    "vec2 thin=vec2(0.0045)+wide*0.5,core=exp(-off*off/(thin*thin)),glow=thin*thin/(off*off+thin*thin*4.0);"
    "vec2 run=vec2(p.y*2.0+field_offset.y*4.0+0.37*floor(q.x),p.x*2.0-field_offset.y*4.0+0.41*floor(q.y));"
    "vec2 pulse=0.55+0.9*pow(0.5+0.5*cos(6.2832*run),vec2(6.0));"
    "float knot=exp(-dot(off,off)/0.00030);vec2 far_edge=smoothstep(vec2(0.0),vec2(0.12),min(p,1.0-p));"
    "float here=(layer==0?1.0:0.38*far_edge.x*far_edge.y)*mix(0.35,1.0,field_edge);"
    "float hot=dot(core,pulse)+knot,soft=dot(glow,pulse)+0.5*knot;"
    "field_light+=here*(tone*(1.5*soft+0.9*hot)+vec3(1.0,1.0,0.75)*hot*hot*0.55);"
    "field_cover+=here*0.35*min(hot,1.0);}"
    "field_light+=tone*0.035*field_edge*field_edge;field_cover=min(field_cover+0.05*field_edge,0.6);}"
    "\n#else\nvec3 field_light=field.rgb*1.35*field_cover;\n#endif\n"
    "if(atmosphere_density>0.0){"
    "float transmission=atmospheric_transmission(atmosphere_density,"
    "length(scene_eye-world_pos));"
    "vec3 env_fog=texture(environment_map,env_uv(vec3(0.0,0.0,-1.0))).rgb;"
    "vec3 fog_light=mix(env_fog,vec3(0.10,0.16,0.23),0.7)*source_fog_light;"
    "field_light=mix(fog_light*field_cover,field_light,transmission);}"
    "result=vec4(field_light,field_cover);"
    /* The whole field plane is reactive, including transparent texels
     * that may have been opaque in the previous animation frame. */
    "motion=vec4(0.0,0.0,1.0,1.0);return;}"
    "vec2 uv=decal_mode!=0?decal_uvq.xy/max(decal_uvq.z,1e-8):vertex_uv;"
    /* Source mortar gains shallow relief in Modern. Preserve the source
     * mask and avoid decals, actors, doors and reflected passes. */
    "if(door_window_count>0&&source_mask!=0&&decal_mode==0&&door_window(world_pos))discard;"
    "vec2 wall_ux=dFdx(uv),wall_uy=dFdy(uv);"
    "vec3 wall_px=dFdx(world_pos),wall_py=dFdy(world_pos);"
    "\n#ifdef CSB_STONE\n"
    "int stone_kind=stone_surface(uv,wall_px,wall_py);"
    "if(decal_mode==5){wall_text(uv);return;}"
    "if(decal_mode==10){door_wear(uv);return;}"
    "if(stone_kind>=0){carved_stone(uv,stone_kind,wall_px,wall_py);return;}"
    /* Draw_energy_doors adds the lightning later. */
    "vec4 energy;if(source_mask!=0&&decal_mode==0&&planar_pass==0&&energy_rect(uv,energy))discard;"
    "\n#endif\n"
    "if(shared_enabled!=0&&source_mask!=0&&decal_mode==0&&planar_pass==0&&"
    "abs(world_normal.y)<0.05){vec4 wr=shared_rects[2];"
    "if(all(greaterThanEqual(uv,wr.xy))&&all(lessThanEqual(uv,wr.zw)))"
    "uv=wall_parallax_uv(albedo_atlas,uv,wr,world_pos,normalize(world_normal),"
    "scene_eye,wall_px,wall_py,wall_ux,wall_uy);}"
    /* Capture derivatives before material-specific UV remapping. The
     * remap is a translation and must not introduce atlas jumps. */
    "vec2 uv_dx=dFdx(uv),uv_dy=dFdy(uv);"
    "vec4 source=texture(albedo_atlas,uv);float horizontal_weight=1.0;bool projected=false;\n"
    /* Actors use source_mask=0. Preserve tile UVs for world-space PBR,
     * and project only the source tint on horizontal dungeon surfaces.
     * Reflections retain their ordinary UVs in the mirrored pass. */
    "if(source_mask!=0&&planar_pass==0&&abs(world_normal.y)>0.95){"
    "vec4 r=world_normal.y>0.0?floor_source_rect:ceiling_source_rect;"
    "if(all(greaterThanEqual(uv,r.xy-0.000001))&&"
    "all(lessThanEqual(uv,r.zw+0.000001))){"
    "projected=true;vec3 reference=horizontal_reference_frag("
    "world_pos,horizontal_projection,scene_extent);"
    "vec2 tint_uv=horizontal_tint_uv(reference.xy,scene_extent,r,"
    "world_normal.y>0.0?0:1,horizontal_source_flip);"
    "horizontal_weight=reference.z*horizontal_source_weight(reference.xy,scene_extent);"
    /* A projected stipple stretches across nearby ceilings. Retain its
     * palette mean and use world-space PBR for the Modern surface detail. */
    /* At zero weight the shared floor material replaces the tint. Check
     * the exact shared rectangle before skipping the four source samples. */
    "vec4 fr=shared_rects[0];bool skip_tint=shared_enabled!=0&&"
    "horizontal_weight==0.0&&all(greaterThanEqual(uv,fr.xy))&&"
    "all(lessThanEqual(uv,fr.zw));"
    "source=world_normal.y<0.0?vec4(horizontal_ceiling_source_tint("
    "albedo_atlas,tint_uv,r,ceiling_source_mean,horizontal_weight),1.0):"
    "skip_tint?vec4(floor_source_mean,1.0):"
    "source_spline_tint(albedo_atlas,tint_uv,r,true);"
    /* When the canonical camera cannot see this point, retain the native
     * source tile instead of clamping the projected raster behind the eye. */
    "if(shared_enabled==0)source=mix(texture(albedo_atlas,uv),source,reference.z);"
    /* F0098 copies perspective-painted floor and ceiling rasters.
     * Their pixel gradients are not world-space heights. Use the
     * map-space PBR normals for relief on both horizontal surfaces. */
    "}}\n"
    "\n#ifdef CSB_STONE\nfloat moss=0.0,growth=0.0;\n#endif\n"
    /* Preserve source coverage except for the closed set-zero grate.
     * Modern interpolates its alpha contour between native texel centers
     * so diagonal corners do not become large square steps. */
    "float coverage=source.a;"
    "if(decal_mode!=0){ivec2 sz=textureSize(albedo_atlas,0);"
    "ivec2 p=clamp(ivec2(floor(uv*vec2(sz))),ivec2(0),sz-1);"
    "coverage=texelFetch(albedo_atlas,p,0).a;"
    /* A soft mean of the cutout turns the steps of a wall fitting into curves. */
    "\n#ifdef CSB_STONE\nif(decal_mode==1||decal_mode>=6){vec3 paint=vec3(0.0);"
    "float sum=0.0,all_w=0.0;for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){"
    "float w=exp(-0.30*float(i*i+j*j));vec2 q=uv+vec2(i,j)*(decal_mode==8?3.2:2.0)/vec2(sz);"
    "if(any(lessThan(q,vec2(0.0)))||any(greaterThan(q,vec2(1.0))))q=uv;"
    "vec4 part=textureLod(albedo_atlas,q,0.0);paint+=w*part.a*part.rgb;sum+=w*part.a;all_w+=w;}"
    "coverage=sum/all_w;paint/=max(sum,0.001);"
    /* Green on the floor is moss, and so is the dull green that
     * prepare_wide_wall_decals gives the moss on a wall. Its edge follows the
     * grain of the stone, as in DM1 Modern. */
    "float leaf=paint.g/max(paint.r,0.001);"
    /* The beams of a door lose the steps of their shadows as well. Their
     * gray nails stay sharp. */
    "if(decal_mode==8)source=vec4(mix(source.rgb,paint,0.75-0.75*smoothstep(0.04,0.14,min(source.g,source.b)-min(paint.g,paint.b))),1.0);"
    "if(decal_mode==1&&paint.g>0.02&&(world_normal.y>0.5?leaf>1.8&&paint.g>1.2*paint.b:leaf>2.2&&leaf<3.2&&paint.g>2.5*paint.b&&abs(world_normal.y)<0.5)){"
    "vec2 at=moss_plane()*5.3;float tuft=texture(stoneMaps,vec3(at,6.0)).a+0.5*texture(stoneMaps,vec3(at*2.7,6.0)).a-0.75;"
    "float odds=coverage/max(1.0-coverage,0.001)*exp(9.0*tuft);coverage=odds>=1.0?1.0:0.0;"
    "moss=clamp(0.5*log(max(odds,1.0)),0.001,1.0);source=vec4(paint,1.0);}}\n#endif\n"
    "}"
    "if(source_mask!=0){ivec2 sz=textureSize(albedo_atlas,0);"
    "ivec2 p=clamp(ivec2(floor(uv*vec2(sz))),ivec2(0),sz-1);"
    "vec4 grate_rect=shared_rects[3];"
    "if(decal_mode==0&&all(greaterThanEqual(uv,grate_rect.xy))&&"
    "all(lessThanEqual(uv,grate_rect.zw)))"
    "coverage=grate_coverage(albedo_atlas,uv,grate_rect);"
    "else coverage=texelFetch(albedo_atlas,p,0).a;\n"
    /* The hole of a destroyed door, G439, has the steps of its source pixels.
     * A soft mean of the mask and the grain of the door tear it instead:
     * long splinters in timber, short jags in iron. */
    "#ifdef CSB_STONE\n"
    "if(decal_mode==0)for(int i=4;i<=10;i=i==4?8:i+1){vec4 cut=shared_rects[i];"
    "if(any(lessThan(uv,cut.xy))||any(greaterThan(uv,cut.zw)))continue;"
    "vec2 at=(uv-cut.xy)*vec2(sz);float open_=0.0,all_w=0.0,wide=i==4?0.9:0.42;"
    "for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++){vec2 d=vec2(x,y);"
    "vec2 q=clamp(floor(uv*vec2(sz)+d),floor(cut.xy*vec2(sz)),floor(cut.zw*vec2(sz)));"
    "d=q+0.5-uv*vec2(sz);float w=exp(-wide*dot(d,d));"
    "open_+=w*texelFetch(albedo_atlas,ivec2(q),0).a;all_w+=w;}"
    "coverage=open_/all_w;"
    "if(i==8)coverage+=0.34*(wood_noise(at*vec2(1.9,0.16))-0.5)*step(0.02,coverage)*step(coverage,0.98);"
    "else if(i==9)coverage+=0.30*(wood_noise(at*vec2(0.8,0.8))-0.5)*step(0.02,coverage)*step(coverage,0.98);"
    "}\n#endif\n"
    "}"
    "if(coverage<0.5)discard;\n"
    /* F0111 applies G439 as a cutout. After testing the damaged mask,
     * sample the surviving timber, rivets and Ra rays from their intact
     * source material. Do not move the mask, shadow or relief geometry. */
    "if(source_mask!=0&&decal_mode==0){"
    "for(int i=8;i<=10;i++){vec4 cut=shared_rects[i];"
    "if(all(greaterThanEqual(uv,cut.xy))&&all(lessThanEqual(uv,cut.zw))){"
    "uv=shared_rects[i-3].xy+(uv-cut.xy);break;}}}"
    "vec3 albedo=source.rgb;\n"
    /* Fittings of the carved dungeon. Gray stone and plaster take the depth
     * of the rock, and the one brown of the source palette becomes old wood
     * and bronze in place of brick red. */
    "#ifdef CSB_STONE\n"
    "bool painted=decal_mode==1&&abs(texelFetch(albedo_atlas,clamp(ivec2(floor(uv*vec2(textureSize(albedo_atlas,0)))),ivec2(0),textureSize(albedo_atlas,0)-1),0).a*255.0-254.0)<0.5;"
    /* A champion in a mirror is a flat painted picture. The one red and the
     * one yellow of the palette turn into calmer paints for a face. */
    "if(painted){vec3 c=sqrt(source.rgb);float top=max(c.r,max(c.g,c.b)),share=c.g/max(c.r,0.001);"
    "float dull=1.0-smoothstep(0.35,0.6,c.b/max(top,0.001)),red=(1.0-smoothstep(0.15,0.35,share))*dull*smoothstep(0.3,0.6,top);"
    "c=mix(mix(c,top*vec3(0.52,0.115,0.075),red),top*vec3(0.88,0.62,0.36),dull*smoothstep(0.55,0.68,share)*(1.0-smoothstep(0.90,1.05,share)));"
    "c=mix(vec3(dot(c,vec3(0.30,0.59,0.11))),c,0.72);albedo=c*c*mix(0.62,0.42,smoothstep(1.2,1.7,c.g/max(max(c.r,c.b),0.001)));}\n"
    "if(decal_mode==1&&!painted){float top=max(albedo.r,max(albedo.g,albedo.b)),low=min(albedo.r,min(albedo.g,albedo.b));"
    "albedo*=mix(0.55,1.0,smoothstep(0.10,0.45,(top-low)/max(top,0.001)));"
    "float brown=albedo.g/max(albedo.r,0.001);"
    "brown=smoothstep(0.02,0.09,brown)*(1.0-smoothstep(0.45,0.75,brown));"
    "albedo=mix(albedo,dot(albedo,vec3(0.30,0.59,0.11))*vec3(1.65,0.95,0.52),0.85*brown);}\n"
    "#endif\n"
    "vec4 detail=texture(detail_atlas,uv);float normal_length=actor_detail_mips!=0?filtered_normal_length(detail.rgb):1.0;\n"
    "float metal=material_metallic,ao=1.0;"
    "if(metallic_bands!=0){int band=clamp(int(uv.x*4.0),0,3);"
    "metal=(metallic_bands & (1<<band))!=0?(metallic_bands>15?0.4:0.9):0.0;}"
    /* Fittings on a door: 6 gold, 7 iron, 8 timber, 9 black panels. The cutout and the
     * shades of the source picture give their edges and rivets relief. */
    "\n#ifdef CSB_STONE\nif(painted){detail=vec4(0.5,0.5,1.0,0.55);normal_length=1.0;metal=0.0;ao=1.0;}\n"
    "if(decal_mode>=6||(decal_mode==1&&!painted&&abs(world_normal.y)<0.5)){"
    "vec2 e=vec2(3.0)/vec2(textureSize(albedo_atlas,0));"
    "vec4 l4=texture(albedo_atlas,uv-vec2(e.x,0.0)),r4=texture(albedo_atlas,uv+vec2(e.x,0.0));"
    "vec4 u4=texture(albedo_atlas,uv-vec2(0.0,e.y)),d4=texture(albedo_atlas,uv+vec2(0.0,e.y));"
    "const vec3 w=vec3(0.30,0.59,0.11);"
    "float top=max(albedo.r,max(albedo.g,albedo.b)),low=min(albedo.r,min(albedo.g,albedo.b));"
    "float lum=dot(albedo,w),hue=(top-low)/max(top,0.001);"
    "vec2 rise=vec2(l4.a-r4.a,u4.a-d4.a)*1.1;"
    "vec2 tone=vec2(dot(l4.rgb,w)*l4.a-dot(r4.rgb,w)*r4.a,dot(u4.rgb,w)*u4.a-dot(d4.rgb,w)*d4.a)/max(top,0.02);"
    "vec3 slope=vec3(rise+0.35*clamp(tone,-1.0,1.0),1.0);"
    "bool gem=decal_mode!=8&&hue>0.6&&(albedo.g<0.45*albedo.r||albedo.b>1.5*albedo.r);"
    /* Locks, plates and masks on a wall keep their color. */
    /* Gray ones are cut from the rock around them and take its grain. */
    "if(decal_mode==1){float rock=1.0-smoothstep(0.15,0.35,hue);"
    "vec2 at=vec2(abs(world_normal.x)>0.5?world_pos.z:world_pos.x,world_pos.y)*2.2;"
    "vec3 grain=texture(stoneMaps,vec3(at,6.0)).rgb;vec4 dent=texture(stoneMaps,vec3(at,7.0));"
    "slope.xy=(slope.xy-rise*0.65*rock)*mix(0.8,1.3,rock)+(dent.xy*2.0-1.0)*0.55*rock;"
    "albedo*=mix(vec3(1.0),clamp(grain/0.80,0.45,1.4)*1.15,rock);ao*=mix(1.0,dent.w,0.6*rock);"
    "if(hue>0.35&&!gem)metal=0.25;detail.a=mix(0.8,0.42,smoothstep(0.2,0.5,hue));"
    /* The source palette has one yellow, one red and two blues. A yellow
     * plate becomes gold with its red shade as the dark of the metal, and
     * the blue mottles of a lock become polished turquoise. */
    "vec4 around=textureLod(albedo_atlas,uv,2.5);around.rgb/=max(around.a,0.05);"
    "float most=max(around.r,max(around.g,around.b));"
    /* The mean of the plate. The smallest level can miss colors at this size. */
    "vec4 plate=vec4(0.0);for(int k=0;k<16;k++){vec4 part=textureLod(albedo_atlas,(vec2(k%4,k/4)+0.5)/4.0,3.0);plate+=vec4(part.rgb*part.a,part.a);}"
    "float yellow=smoothstep(0.50,0.68,max(around.g/max(around.r,0.001),"
    "step(albedo.g,0.45*albedo.r)*smoothstep(0.26,0.32,plate.g/max(plate.r,0.001))))*smoothstep(0.35,0.6,1.0-around.b/max(most,0.001))"
    "*step(around.g,around.r*1.15)*smoothstep(0.35,0.6,hue)*step(albedo.b,albedo.r);"
    "albedo=mix(albedo,mix(0.22,0.85,smoothstep(0.05,0.60,albedo.g))*vec3(0.90,0.56,0.15),yellow);"
    "metal=mix(metal,0.45,yellow);detail.a=mix(detail.a,0.36,yellow);"
    "if(gem&&albedo.b>1.5*albedo.r&&around.b>1.3*around.r){"
    "albedo=mix(albedo,around.rgb,0.65);float glow=dot(albedo,w);"
    "albedo=(vec3(0.02,0.05,0.05)+mix(vec3(glow),albedo,0.62))*vec3(0.46,0.62,0.60);metal=0.0;detail.a=0.22;"
    /* Thin brown veins and clouds on a whole plate, as in the turquoise
     * of DM1 Modern. The glass of a mirror has a brown frame and no veins. */
    "vec3 web=vec3(at*0.24,6.0);float vein=abs(texture(stoneMaps,web).a-0.5),cloud=texture(stoneMaps,vec3(at*0.13+0.3,6.0)).a-0.5;"
    "float whole=step(3.0*plate.r,plate.b);"
    "albedo*=1.0+0.9*whole*cloud;albedo=mix(albedo,vec3(0.060,0.045,0.030),0.65*whole*(1.0-smoothstep(0.0,0.035,vein)));}"
    /* Keyholes of copper plates are shaded in the same red. The greens of
     * gems become emerald. */
    "float copper=(1.0-yellow)*float(gem&&albedo.r>2.0*albedo.b)*smoothstep(0.35,0.6,1.0-plate.b/max(plate.r,0.001))"
    "*smoothstep(0.08,0.2,plate.g/max(plate.r,0.001));"
    "albedo=mix(albedo,vec3(0.17,0.07,0.03),copper);detail.a=mix(detail.a,0.5,copper);"
    "float emerald=smoothstep(0.25,0.5,albedo.g)*step(1.6*max(albedo.r,albedo.b),albedo.g);"
    /* Green low on a wall is slime, from a drain or in the bowl of a
     * fountain. Gems sit in the locks, higher up. */
    "float slime=(moss>0.0?0.0:1.0-smoothstep(0.42,0.46,world_pos.y))*smoothstep(1.3,1.7,albedo.g/max(max(albedo.r,albedo.b),0.005))*smoothstep(0.01,0.04,albedo.g);"
    "albedo=mix(albedo,vec3(0.01,0.15,0.06)*(0.5+1.2*abs(fract(world_pos.y*5.0)-0.5)),emerald);"
    "albedo=mix(albedo,vec3(0.065,0.135,0.028)*(0.7+0.6*dent.w),slime);"
    "metal*=1.0-emerald;detail.a=mix(detail.a,0.12,emerald);growth=slime;"
    /* White beside a green stone is the light on its upper facet. */
    "vec4 broad=textureLod(albedo_atlas,uv,4.0);"
    "float set=smoothstep(1.05,1.3,plate.g/max(max(plate.r,plate.b),0.001))*step(0.46,world_pos.y)*(moss>0.0?0.0:1.0);"
    "float shine=set*rock*smoothstep(0.24,0.42,low)*smoothstep(1.02,1.2,broad.g/max(max(broad.r,broad.b),0.001));"
    "albedo=mix(albedo,vec3(0.20,0.62,0.44),shine);metal*=1.0-shine;detail.a=mix(detail.a,0.12,shine);ao=mix(ao,1.0,shine);"
    /* The black line around it is the shadow of the hole it sits in. */
    "albedo=max(albedo,set*rock*vec3(0.040,0.034,0.026)*step(top,0.12));"
    "slope.xy=mix(slope.xy,vec2(-0.25,0.30),shine);}"
    /* The red stones on a door are rubies with one bright and one dark side. */
    "else if(gem){metal=0.0;detail.a=0.12;if(albedo.r>2.0*max(albedo.g,albedo.b))"
    "albedo=vec3(0.50,0.012,0.016)*top*(0.45+0.9*smoothstep(-0.03,0.03,fract(world_pos.y*4.0+0.5)-0.5));}"
    "else if(decal_mode==6){albedo=top*vec3(1.0,0.66,0.21);metal=0.45;detail.a=0.36;}"
    "else if(decal_mode==7){float rust=smoothstep(0.3,0.7,hue);"
    "albedo=mix(lum*vec3(0.82,1.04,1.42),lum*vec3(1.6,0.80,0.40),rust);metal=0.40*(1.0-rust);detail.a=mix(0.42,0.8,rust);}"
    "else if(decal_mode==9){albedo=vec3(0.030,0.032,0.036)+lum*vec3(0.9,1.0,1.1);metal=0.30;detail.a=0.40;slope.xy*=1.6;}"
    "else{float wood=smoothstep(0.25,0.7,hue);albedo=mix(lum*vec3(0.45,0.50,0.56),lum*vec3(1.75,1.0,0.52),wood);"
    "metal=0.35*(1.0-wood);detail.a=mix(0.40,0.72,wood);}"
    "detail.xyz=normalize(slope)*0.5+0.5;}\n"
    /* Colored marks in the floor, as in DM1 Modern: blue is a puddle, green
     * slime, and brown the rusty iron of a grate. */
    "if(decal_mode==1&&world_normal.y>0.5){float top=max(albedo.r,max(albedo.g,albedo.b)),low=min(albedo.r,min(albedo.g,albedo.b));"
    "if(top>0.02&&top-low>0.35*top){vec2 at=world_pos.xz*1.6;vec4 rough=texture(stoneMaps,vec3(at,7.0));float grain=texture(stoneMaps,vec3(at,6.0)).r;"
    "float wet=smoothstep(1.2,1.6,max(albedo.g,albedo.b)/max(albedo.r,0.01)),blue=wet*smoothstep(0.9,1.2,albedo.b/max(albedo.g,0.01));"
    "float swell=smoothstep(0.0,0.16,textureLod(stoneMaps,vec3(world_pos.xz*0.55,6.0),3.0).a-0.5);"
    "vec3 rust=mix(vec3(0.085,0.072,0.066),vec3(0.17,0.115,0.082),smoothstep(0.35,0.75,grain))*mix(0.15,1.2,smoothstep(0.02,0.085,dot(albedo,vec3(0.30,0.59,0.11))));"
    "albedo=mix(rust,mix(vec3(0.065,0.135,0.028)*mix(0.5,1.5,rough.w),mix(vec3(0.026,0.048,0.066),vec3(0.075,0.105,0.125),swell),blue),wet);"
    "metal=0.0;detail.a=mix(0.75,mix(0.30,0.12,blue),wet);"
    "detail.xyz=mix(detail.xyz,normalize(vec3((rough.xy*2.0-1.0)*mix(0.45,0.04,blue),1.0))*0.5+0.5,wet);}}"
    /* Moss: small cushions, thin and dark at the edge. */
    "if(moss>0.0){growth=1.0;vec2 at=moss_plane()*12.2;vec4 knob=texture(stoneMaps,vec3(at,7.0)),broad=texture(stoneMaps,vec3(at*0.21,7.0));"
    "float hill=texture(stoneMaps,vec3(at,6.0)).a;"
    "albedo=mix(vec3(0.012,0.016,0.003),vec3(0.072,0.106,0.010),clamp(0.5+7.0*(hill-0.5),0.0,1.0))*mix(0.35,1.0,moss);"
    "metal=0.0;ao=clamp(1.0-4.0*(1.0-knob.w),0.25,1.0)*mix(0.6,1.0,moss);detail.a=0.75;"
    "detail.xyz=normalize(vec3((knob.xy*2.0-1.0)*2.4+(broad.xy*2.0-1.0)*0.8,1.0))*0.5+0.5;}\n#endif\n"
    "int emission_band=clamp(int(uv.x*4.0),0,3);"
    "float emission=(emissive_bands & (1<<emission_band))!=0?emissive_strength:0.0;"
    "if(sculpt_skin!=0){vec2 s=detail.rg*2.0-254.0/255.0;ao=detail.b;"
    "albedo*=sculpt_light;normal_length=1.0;"
    "emission=clamp(2.0-2.0*source.a,0.0,1.0)*1.6/max(sculpt_light,0.1);"
    "detail.rgb=vec3(s,sqrt(max(0.04,1.0-dot(s,s))))*0.5+0.5;}"
    "vec2 map_p=horizontal_map_uv(world_pos,horizontal_map_pose);"
    "vec2 map_gx=dFdx(map_p),map_gy=dFdy(map_p);bool map_active=false;"
    /* Front frame relief follows the wall material with its own source UV and
     * per-face normals. Keep the native alpha test above for cutouts. */
    /* G254 has four inset panels and bright fasteners. The shared door
     * knocker would cover the center joint. Use the authored normals. */
    "vec4 tr=shared_rects[5];vec4 rr=shared_rects[6];vec4 ra=shared_rects[7];"
    /* G257 uses only the gold highlight and transparent cutout indices. */
    "if(source_mask!=0&&decal_mode==0&&all(greaterThanEqual(uv,ra.xy))&&"
    "all(lessThanEqual(uv,ra.zw))){"
    "albedo=texelFetch(albedo_atlas,ivec2(uv*vec2(textureSize(albedo_atlas,0))),0).rgb;"
    "detail=vec4(0.5,0.5,1.0,0.23);metal=0.0;emission=0.20;}"
    "else if(source_mask!=0&&decal_mode==0&&all(greaterThanEqual(uv,rr.xy))&&"
    "all(lessThanEqual(uv,rr.zw))){"
    "riveted_material(uv,rr,uv_dx,uv_dy,albedo,detail);metal=0.64;\n"
    /* Rolled steel, as on the doors of DM1 Modern: nearly flat and cool, with a
     * faint grain along the plates. The last source row of G254 is a broken
     * line of black pixels, its shadow on the floor. */
    "#ifdef CSB_STONE\n"
    "{vec2 plate=(uv-rr.xy)*vec2(textureSize(albedo_atlas,0));"
    "if(uv.y<rr.y+1.0/float(textureSize(albedo_atlas,0).y))discard;"
    "float roll=wood_noise(plate*vec2(0.10,2.2))-0.5;"
    "detail.xy=0.5+(detail.xy-0.5)*0.22;detail.a=clamp(detail.a+0.02,0.2,0.9);"
    "albedo=mix(albedo,dot(albedo,vec3(0.30,0.59,0.11))*vec3(0.80,0.92,1.12),0.85)*(1.0+0.16*roll);}\n"
    "#endif\n"
    "}"
    "else if(source_mask!=0&&decal_mode==0&&all(greaterThanEqual(uv,tr.xy))&&"
    "all(lessThanEqual(uv,tr.zw))){"
    "timber_material(uv,tr,uv_dx,uv_dy,albedo,detail);metal=0.0;\n"
    /* The source palette has one red for wood. The carved dungeon takes
     * most of its hue from old oak, so that it does not look painted. */
    "#ifdef CSB_STONE\n"
    "albedo=mix(albedo,dot(albedo,vec3(0.30,0.59,0.11))*vec3(1.42,0.95,0.60),0.72);\n"
    "#endif\n"
    "}"
    "else if(shared_enabled==0&&source_mask!=0&&decal_mode==0){"
    /* Source-only rendering has no world-space stone map. Never
     * relight the projected G078/G079 using their unrelated tiled
     * gradients. G097 retains both source tint and mortar normals. */
    "vec4 wr=shared_rects[2];"
    "if(projected)detail=vec4(0.5,0.5,1.0,0.90);"
    "else if(abs(world_normal.y)<0.05&&all(greaterThanEqual(uv,wr.xy))&&"
    "all(lessThanEqual(uv,wr.zw))){"
    "albedo=wall_source_tint(albedo_atlas,uv,wr,uv_dx,uv_dy).rgb;"
    "detail=wall_source_tint(detail_atlas,uv,wr,uv_dx,uv_dy);}"
    /* Both G248 slots need alpha-weighted tint. In the G439 slot a
     * transparent source pixel must not color the remaining iron. */
    "for(int i=3;i<=4;i++){vec4 r=shared_rects[i];"
    "if(all(greaterThanEqual(uv,r.xy))&&all(lessThanEqual(uv,r.zw))){"
    "albedo=grate_tint(albedo_atlas,uv,r).rgb;"
    "detail=grate_source_detail(detail,source.a);break;"
    "}}}"
    "else if(decal_mode>=2 && shared_enabled!=0){"
    "vec2 p;frame_map_uv(world_pos,wall_px,wall_py,p,map_gx,map_gy);"
    "map_active=true;"
    "vec3 stone=texture(shared_color,vec3(p,2.0)).rgb;"
    "vec3 orm=texture(shared_orm,vec3(p,2.0)).rgb;"
    "albedo=shared_material_tint(stone,source.rgb,2,1);"
    "detail=vec4(texture(shared_normal,vec3(p,2.0)).rgb,orm.g);"
    "detail.xy=mix(vec2(0.5),detail.xy,0.29);"
    "normal_length=filtered_normal_length(detail.rgb);"
    "ao=orm.r;metal=orm.b;}"
    "else if(shared_enabled!=0){for(int i=0;i<11;i++){vec4 r=shared_rects[i];"
    "if(all(greaterThanEqual(uv,r.xy))&&all(lessThanEqual(uv,r.zw))){"
    /* Filter the wall's alternating source stipple while retaining
     * the original joint positions. Coverage remains unfiltered. */
    "if(i>=2&&source_mask!=0)source=(i==3||i==4)?"
    "grate_tint(albedo_atlas,uv,r):i==2?"
    "wall_source_tint(albedo_atlas,uv,r,uv_dx,uv_dy):source_linear_tint(albedo_atlas,uv,r);"
    "vec2 extent=max(r.zw-r.xy,vec2(0.000001));vec2 p=(uv-r.xy)/extent;"
    "vec2 gx=uv_dx/extent,gy=uv_dy/extent;"
    /* The normal frame and material sampler share the same map-space
     * derivatives across tile boundaries and camera turns. */
    "if(source_mask!=0&&i<2&&abs(world_normal.y)>0.95){"
    "mat2 grain=i==0?floor_grain:ceiling_grain;"
    "p=grain*map_p;map_gx=grain*map_gx;map_gy=grain*map_gy;"
    "gx=map_gx;gy=map_gy;map_active=true;"
    "if(i==0)floor_grain_filter(gx,gy);}"
    /* Set zero is an open grey grate, including its damaged variant.
     * The shared door carries timber and a knocker absent from F31 G248.
     * Only sample fine, neutral grain. Keep rust and highlights from G248. */
    "if(source_mask!=0 && (i==3 || i==4)){"
    "vec2 g=p*2.7;"
    "vec3 grain=textureGrad(shared_color,vec3(g,2),gx*2.7,gy*2.7).rgb;"
    "vec3 gn=textureGrad(shared_normal,vec3(g,2),gx*2.7,gy*2.7).rgb;"
    "float luma=dot(grain,vec3(0.2126,0.7152,0.0722));"
    "albedo=source.rgb*(0.31+0.76*luma);"
    "detail=vec4(mix(vec3(0.5,0.5,1.0),gn,0.24),0.54+0.12*luma);"
    "metal=0.62;break;}"
    "float layer=i<3?float(i):3.0;"
    /* Rotate the seamless wall grain so it does not repeat the ceiling. */
    "if(i==2){p=wall_grain*p+vec2(0.31,0.17);"
    "gx=wall_grain*gx;gy=wall_grain*gy;}"
    "vec3 stone=textureGrad(shared_color,vec3(p,layer),gx,gy).rgb;"
    /* Restrain the fine grain around the linear rock mean so the dark
     * joints of the four original courses remain distinct. */
    "if(i==2&&source_mask!=0)stone=mix(vec3(0.20),stone,0.68);"
    /* F0098 (ReDMCSB DUNVIEW.C:2994-2997) copies the perspective
     * flagstones from G078. Where those joints are visible, reduce
     * the competing seams in the shared floor around its linear mean.
     * Preserve bright mineral highlights for HDR. The shared material
     * keeps full contrast beyond the projected aperture. */
    "bool mapped_floor=i==0&&source_mask!=0&&map_active;"
    "if(mapped_floor){float light=dot(stone,vec3(0.2126,0.7152,0.0722));"
    "float weight=horizontal_weight*(1.0-smoothstep(0.14,0.24,light));"
    "stone=mix(stone,vec3(0.14),0.64*weight);}"
    /* The source palette controls the iron hue as well as masonry.
     * Shared maps retain fine detail and a restrained material tint. */
    "albedo=shared_material_tint(stone,source.rgb,i,source_mask);"
    "if(source_mask!=0&&i<2&&abs(world_normal.y)>0.95)"
    "albedo=mix(stone,albedo,horizontal_weight);"
    /* At grazing angles anisotropic color samples stretch the ceiling
     * grain into horizontal bands. Match the normal filter's footprint
     * and retain the material mean as the grain becomes unresolved. */
    "if(source_mask!=0&&i==1&&world_normal.y< -0.95&&map_active){"
    "float footprint=ceiling_grain_footprint(wall_px,wall_py,min(shared_anisotropy,1.35),"
    "textureSize(shared_color,0).x);"
    "float detail_weight=1.0-smoothstep(0.001,0.008,footprint);"
    "vec3 average=shared_material_tint(vec3(0.20),source.rgb,1,1);"
    "albedo=mix(average,albedo,detail_weight);}"
    "vec3 orm=textureGrad(shared_orm,vec3(p,layer),gx,gy).rgb;"
    /* Disabling the floor normal filter retains the original sampling
     * axes and full slopes. Albedo and occlusion stay independent. */
    "bool raw_floor=mapped_floor&&floor_normal_filter==0;"
    "detail=vec4(textureGrad(shared_normal,vec3(p,layer),"
    "raw_floor?map_gx:gx,raw_floor?map_gy:gy).rgb,orm.g);"
    "if(mapped_floor){"
    "if(!raw_floor)detail.rgb=mix(detail.rgb,vec3(0.5,0.5,1.0),0.46*horizontal_weight);"
    "orm.r=mix(orm.r,0.95,0.5*horizontal_weight);}"
    /* The original wall joints define the large-scale relief. Reconstruct
     * their normals smoothly across native texels. Shared rock grain
     * supplies fine detail without a second set of brick joints. */
    "if(i==2&&source_mask!=0){vec3 grain=detail.rgb*2.0-1.0;"
    "grain.xy=wall_grain_slope(grain.xy);"
    "vec3 joint=wall_source_tint(detail_atlas,uv,r,uv_dx,uv_dy).rgb*2.0-1.0;"
    "vec3 relief=normalize(vec3(grain.xy*0.28+joint.xy,max(grain.z,0.1)));"
    "detail.rgb=relief*0.5+0.5;}"
    "normal_length=filtered_normal_length(detail.rgb);"
    "ao=orm.r;metal=orm.b;break;}}}\n"
    "vec3 n0=decal_mode>=2?normalize(cross(wall_px,wall_py)):normalize(world_normal);\n"
    /* Structural contacts remain in world space in the mirrored pass.
     * Restrict them to ambient light on source horizontal planes. */
    "if(source_mask!=0&&abs(n0.y)>0.95&&"
    "(abs(world_pos.y)<0.001||abs(world_pos.y-1.0)<0.001))"
    "ao*=wall_contact_ao(world_pos.xz);"
    /* The source wall face also meets the horizontal planes. Restrict
     * the ambient term to the masonry atlas, excluding moving doors. */
    "vec4 contact_wall_rect=shared_rects[2];"
    "if(source_mask!=0&&decal_mode==0&&abs(n0.y)<0.05&&"
    "world_pos.y>=0.0&&world_pos.y<=1.0&&"
    "all(greaterThanEqual(uv,contact_wall_rect.xy))&&"
    "all(lessThanEqual(uv,contact_wall_rect.zw)))"
    "ao*=mix(1.0,wall_vertical_contact(world_pos.y),wall_vertical_contact_strength);"
    /* Only the source mesh extends below the floor, along pit shafts.
     * Actors and decals retain their own material lighting. */
    "bool pit_shaft=source_mask!=0&&planar_pass==0&&pit_shaft_surface(world_pos,n0);"
    "float material_ao=ao;"
    "if(pit_shaft)ao*=pit_indirect_visibility(-world_pos.y);"


    "vec3 dpdx=dFdx(world_pos),dpdy=dFdy(world_pos);\n"
    "vec2 dudx=map_active?map_gx:dFdx(uv),dudy=map_active?map_gy:dFdy(uv);\n"
    "float det=dudx.x*dudy.y-dudx.y*dudy.x;\n"
    /* Invert the UV Jacobian before normalizing. Determine handedness
     * from both world-space derivatives so mirrored UVs retain direction. */
    "vec3 n=n0;\n"
    "if(valid_uv_jacobian(dudx,dudy)){"
    "vec3 tangent=(dpdx*dudy.y-dpdy*dudx.y)/det;"
    "vec3 bitangent_ref=(dpdy*dudx.x-dpdx*dudy.x)/det;"
    "tangent-=n0*dot(n0,tangent);"
    "if(dot(tangent,tangent)>1e-12){"
    "tangent=normalize(tangent);"
    "vec3 bitangent=cross(n0,tangent);"
    "bitangent*=dot(bitangent,bitangent_ref)<0.0?-1.0:1.0;"
    "vec3 map_n=normalize(detail.rgb*2.0-1.0);"
    "if(ceiling_normal_filter!=0&&source_mask!=0&&n0.y< -0.95){"
    /* Retain short-axis detail conservatively. Even with 8x texture
     * filtering, steeper normal slopes can streak at grazing angles. */
    "float footprint=map_active?ceiling_grain_footprint(dpdx,dpdy,min(shared_anisotropy,1.35),"
    "textureSize(shared_normal,0).x):"
    "max(length(dpdx),length(dpdy));"
    "map_n=ceiling_filtered_normal(map_n,footprint);}"
    "if(floor_normal_filter!=0&&source_mask!=0&&n0.y>0.95&&map_active&&planar_pass==0){"
    "float footprint=ceiling_pixel_footprint(dpdx,dpdy,min(shared_anisotropy,2.0));"
    "map_n=ceiling_filtered_normal(map_n,footprint);}"
    "n=normalize(mat3(tangent,bitangent,n0)*map_n);}}\n"
    "\n#ifndef CSB_STRUCTURE\nif(fountain.x>0.0){ivec2 maps=textureSize(albedo_atlas,0);"
    /* A page may hold a second square for bare metal beside the first. */
    "vec2 wide=vec2(float(maps.x/maps.y),1.0);if(fountainWater(uv*wide))"
    "albedo=fountainWaterColor(uv*wide,dudx*wide,dudy*wide,dpdx,dpdy,fountain.y,n)*fountain.x*sculpt_light;}\n#endif\n"
    /* The sculpt's UV islands stretch the stone grain across narrow facets.
     * Project only C07 stone in its rigid source pose. Timber, eyes and
     * attack arcs retain their authored UVs and material bands. */
    "if(rock_surface==1&&uv.x<0.25){float rock_rough;"
    "rock_project(world_pos,n0,dpdx,dpdy,albedo,n,rock_rough);"
    "detail.a=rock_rough;normal_length=1.0;}"
    "if(rock_surface>=2)golem_project(world_pos,n0,golem_yza,albedo,n,detail.a,normal_length);"
    /* G498's brown panels are timber. Grain follows each panel's long
     * axis and is filtered at grazing angles to avoid shimmering. */
    "if(chest_wood!=0&&metal<0.5){"
    "bool side=abs(n0.x)>max(abs(n0.z),abs(n0.y));"
    "bool top=abs(n0.y)>max(abs(n0.z),abs(n0.x));"
    "float along=side?world_pos.z:world_pos.x;"
    "float across=top?world_pos.z:world_pos.y;"
    "float phase=310.0*across+2.8*sin(19.0*along+8.0*across);"
    "float fade=1.0-smoothstep(0.7,2.4,fwidth(phase));"
    "float grain=(sin(phase)+0.35*sin(2.1*phase))*fade;"
    "albedo*=1.0+0.055*grain;"
    "detail.a=clamp(detail.a+0.035*grain,0.08,1.0);"
    "vec3 axis=top?vec3(0,0,1):vec3(0,1,0);"
    "axis-=n0*dot(axis,n0);"
    "n=normalize(n+axis*(0.045*grain));}\n"
    /* ORM/actor detail alpha is perceptual roughness. Metalness changes
     * the diffuse/F0 split, not the authored microfacet distribution. */
    "float rough=clamp(detail.a,0.08,1.0);"
    "rough=filtered_roughness(rough,normal_length);\n"
    "if(planar_pass!=0 && world_pos.y<=planar_height+0.001) discard;"
    "vec3 eye=scene_eye;if(planar_pass!=0)eye.y=2.0*planar_height-eye.y;"
    "\n#ifdef CSB_STONE\nvec3 light_delta=stone_lamp-world_pos;"
    "\n#else\nvec3 light_delta=party_key-world_pos;\n#endif\n"
    "vec3 v=normalize(eye-world_pos);"
    "vec3 l=normalize(light_delta);"
    "vec3 h=normalize(l+v);\n"
    "float nl=max(dot(n,l),0.0),nv=max(dot(n,v),0.001);\n"
    "float nh=max(dot(n,h),0.0),vh=clamp(dot(v,h),0.0,1.0);\n"
    "float a=rough*rough,a2=a*a;\n"
    "float denom=nh*nh*(a2-1.0)+1.0;\n"
    "float d=a2/(pi*denom*denom);\n"
    "float g=ggx_smith_g(nl,nv,a2);\n"
    "vec3 f0=mix(vec3(0.04),albedo,metal);"
    "vec3 f=f0+(vec3(1.0)-f0)*pow(1.0-vh,5.0);\n"
    "vec3 spec=d*g*f/max(4.0*nl*nv,0.001);\n"
    "float intensity=hdr_lighting!=0?5.0/max(dot(light_delta,light_delta),0.25):5.0;\n"
    /* The carried torch reaches as far on creatures and items as in DM1
     * Modern. The inverse square left them black two squares away. */
    "\n#ifdef CSB_STONE\nif(source_mask==0&&decal_mode==0)"
    "intensity=max(intensity,mix(11.0,7.0,smoothstep(0.8,3.5,length(light_delta))));\n#endif\n"
    "float pit_direct=pit_shaft?pit_light_visibility(world_pos,party_key):1.0;"
    /* A creature receives shadows from other creatures, excluding its own
     * proxy. Equipment has no reliable owner and remains unchanged. */
    "float key_visibility=1.0;"
    "if(nl>0.0&&key_actor_shadows!=0&&receiver_shadow_bit!=0u){"
    "uint bits=receiver_key_bits;"
    "if(bits!=0u)key_visibility=body_visibility(party_key,world_pos,bits,0.045);"
    /* The bodies are coarse, and F0115 (DUNVIEW.C) draws every creature of
     * a group equally light. The one behind must not become a black shape. */
    "\n#ifdef CSB_STONE\nkey_visibility=mix(0.40,1.0,key_visibility);\n#endif\n}"
    /* The camera key is a fill approximation. Its coarse body proxy
     * grounds actors on horizontal surfaces, but projects conspicuous
     * circles onto walls. Wall and wall-decal shadows use actual torch
     * positions in the separate visibility path below. */
    "else if(nl>0.0&&key_actor_shadows!=0&&actor_shadow_count>0&&((source_mask!=0&&decal_mode==0)||decal_mode!=0)&&"
    "((abs(world_pos.y)<0.015&&n0.y>0.85)||"
    "(abs(world_pos.y-1.0)<0.001&&n0.y< -0.95))){"
    "uint bits=actor_shadow_count==32?0xffffffffu:((1u<<uint(actor_shadow_count))-1u);"
    "key_visibility=body_visibility(party_key,world_pos,bits,0.045);}"
    "float diffuse_response=rough_diffuse(n,v,l,rough,rough_diffuse_strength);"
    "vec3 radiance=(albedo*(1.0-metal)*(vec3(1.0)-f)/pi*diffuse_response+spec*source_specular_light)*nl*intensity*pit_direct*key_visibility;\n"
    "#ifdef CSB_STONE\nradiance*=stone_key*source_fog_light;\n#endif\n"
    "radiance+=albedo*(1.0-metal)*0.12*ao;\n"
    "\n#ifdef CSB_STONE\nif(source_mask==0&&decal_mode==0)radiance+=albedo*(1.0-metal)*stone_key*(0.55*source_fog_light*ao);\n#endif\n"
    /* G248/G439 retain a bright painted iron grid in the source light
     * row. Approximate its diffuse fill while preserving metalness,
     * source coverage and the direct-light response of the relief. */
    "if(source_mask!=0&&shared_enabled!=0&&decal_mode==0&&"
    "(all(greaterThanEqual(uv,shared_rects[3].xy))&&all(lessThanEqual(uv,shared_rects[3].zw))||"
    "all(greaterThanEqual(uv,shared_rects[4].xy))&&all(lessThanEqual(uv,shared_rects[4].zw))))"
    "radiance+=albedo*(1.0-metal)*2.50*source_fog_light*ao;"

    /* F31 draws the floor with the active light row across the view.
     * Preserve near flagstone light and approximate distant diffuse fill
     * as the local key falls off. Stair treads share the floor atlas. */
    "if(source_mask!=0&&shared_enabled!=0&&decal_mode==0&&n0.y>0.95&&"
    "all(greaterThanEqual(uv,shared_rects[0].xy))&&"
    "all(lessThanEqual(uv,shared_rects[0].zw)))"
    "radiance+=albedo*(1.0-metal)*(0.45+3.5*smoothstep(0.7,1.6,length(light_delta))*source_fog_light"
    "+source_floor_near_bounce(-world_pos.z,source_fog_light)"
    "+source_floor_far_bounce(-world_pos.z,source_fog_light))*ao;"
    /* Approximate diffuse stone bounce on grazing faces and on the
     * camera-facing masonry. The latter keeps the D1C G97 wall legible
     * under inverse-square lighting. The source light row controls it. */
    "if(source_mask!=0&&shared_enabled!=0&&decal_mode==0&&!pit_shaft&&abs(n0.y)<0.05&&"
    "all(greaterThanEqual(uv,shared_rects[2].xy))&&all(lessThanEqual(uv,shared_rects[2].zw)))"
    "radiance+=albedo*(1.0-metal)*ao*(source_masonry_grazing_bounce(dot(n0,l),source_fog_light)"
    "+source_masonry_front_bounce(-world_pos.z,source_fog_light)*max(n0.z,0.0)"
    "+source_masonry_side_bounce(-world_pos.z,source_fog_light)*abs(n0.x));"
    /* The source ceiling is also indirectly lit at grazing angles. */
    "if(source_mask!=0&&shared_enabled!=0&&decal_mode==0&&n0.y< -0.95&&"
    "abs(world_pos.y-1.0)<0.001&&all(greaterThanEqual(uv,shared_rects[1].xy))&&"
    "all(lessThanEqual(uv,shared_rects[1].zw)))"
    "radiance+=albedo*(1.0-metal)*ao*source_masonry_ceiling_bounce(dot(n0,l),source_fog_light)"
    "*source_ceiling_bounce_spread(length(light_delta))"
    "+albedo*(1.0-metal)*ao*source_ceiling_depth_bounce(-world_pos.z,source_fog_light);"
    /* The near G86 track faces away from the source key light. A neutral
     * stone bounce keeps it consistent with the surrounding masonry. */
    "if(decal_mode==3)radiance+=albedo*0.35*ao;"
    /* Smooth finite range avoids a visible boundary as torches move.
     * The minimum distance bounds the inverse-square singularity. */
    "for(int i=0;i<torch_light_count;i++){"
    "vec3 delta=torch_lights[i].xyz-world_pos;float d2=dot(delta,delta);"
    "if(d2<2.25&&d2>1e-8){"
    "float visibility=torch_visibility(i,world_pos);"
    "if(pit_shaft)visibility*=pit_light_visibility(world_pos,torch_lights[i].xyz);"
    /* ReDMCSB PANEL.C F0337:373-433 selects the dungeon palette.
     * Modern adds local light. G079 ceiling triangles, floor, walls
     * and ornaments (DUNVIEW.C F0107:3502) share the same shadow.
     * Limit the ceiling test to the downward-facing source plane. */
    "if(visibility>0.0&&receiver_shadow_bit!=0u){"
    "uint bits=receiver_torch_masks[i/4][i%4];"
    "if(bits!=0u)visibility*=body_visibility(torch_lights[i].xyz,world_pos,bits,torch_shadow_radius);}"
    "else if(visibility>0.0&&actor_shadow_count>0&&"
    "((abs(world_pos.y)<0.015&&n0.y>0.85)||"
    "(source_mask!=0&&abs(world_pos.y-1.0)<0.001&&n0.y< -0.95)||"
    "((source_mask!=0||decal_mode!=0)&&abs(n0.y)<0.05)))"
    "visibility*=actor_visibility(i,world_pos);"
    "if(visibility<=0.0)continue;"
    "float fade=1.0-smoothstep(0.81,2.25,d2);"
    "float power=torch_lights[i].w*fade*visibility/max(d2,0.04)*"
    "atmospheric_transmission(atmosphere_density,sqrt(d2));"
    "float angular_radius=min(1.0,torch_specular_radius*inversesqrt(max(d2,0.04)));"
    "radiance+=torch_brdf(n,v,delta*inversesqrt(d2),albedo,metal,rough,angular_radius)"
    "*torch_colors[i]*power;"
    /* Approximate diffuse floor bounce with a virtual source below the
     * floor. Reuse the direct visibility conservatively at wall openings.
     * The floor itself and pit shafts do not receive this term. */
    "if(torch_floor_bounce>0.0&&!pit_shaft&&world_pos.y>0.015&&n0.y<0.95){"
    "vec3 bounce_delta=delta;bounce_delta.y=-torch_lights[i].y-world_pos.y;"
    "float bd2=max(dot(bounce_delta,bounce_delta),0.04);"
    "float cosine=max(dot(n,bounce_delta*inversesqrt(bd2)),0.0);"
    "float bounce_power=torch_lights[i].w*fade*visibility/ bd2*"
    "atmospheric_transmission(atmosphere_density,sqrt(bd2));"
    "radiance+=albedo*(1.0-metal)*torch_colors[i]*(torch_floor_bounce/pi)*"
    "cosine*bounce_power;}}}\n"
    "vec3 env_d=texture(diffuse_irradiance,env_uv(n)).rgb;\n"
    "vec3 env_s=textureLod(environment_map,env_uv(reflect(-v,n)),"
    "rough*6.0*reflection_blur).rgb;\n"
    /* The source-derived environment includes warm floor samples. Limit
     * their cast on neutral source masonry and horizontal surfaces. Direct
     * torches and colored source surfaces retain their own colors. */
    "vec4 wall_rect=shared_rects[2],floor_rect=shared_rects[0];"
    "bool neutral_wall=abs(n0.y)<0.05&&all(greaterThanEqual(uv,wall_rect.xy))&&"
    "all(lessThanEqual(uv,wall_rect.zw));"
    "bool neutral_floor=n0.y>0.95&&abs(world_pos.y)<0.001&&"
    "all(greaterThanEqual(uv,floor_rect.xy))&&all(lessThanEqual(uv,floor_rect.zw));"
    "vec4 ceiling_rect=shared_rects[1];"
    "bool neutral_ceiling=n0.y< -0.95&&abs(world_pos.y-1.0)<0.001&&"
    "all(greaterThanEqual(uv,ceiling_rect.xy))&&all(lessThanEqual(uv,ceiling_rect.zw));"
    "if(source_mask!=0&&shared_enabled!=0&&decal_mode==0&&"
    "(neutral_wall||neutral_floor||neutral_ceiling)){"
    "env_d=source_masonry_indirect(source.rgb,env_d);"
    "env_s=source_masonry_indirect(source.rgb,env_s);}"
    "\n#ifdef CSB_STONE\nenv_d=stone_ambient(env_d);env_s=stone_ambient(env_s);\n#endif\n"
    "vec2 brdf=texture(brdf_lut,vec2(nv,rough)).rg;\n"
    "vec3 env_f=mix(f,f0*brdf.x+brdf.y,integrated_reflection);\n"
    /* Pit visibility is already applied to the reflection separately. */
    "float env_visibility=mix(1.0,specular_occlusion(nv,material_ao,rough),"
    "specular_occlusion_strength);"
    "radiance+=albedo*(1.0-metal)*0.96*env_d*diffuse_ibl_strength*ao+"
    "env_f*env_s*source_specular_light*env_visibility*"
    "(pit_shaft?pit_indirect_visibility(-world_pos.y):1.0);\n"
    /* Creatures, items and fittings stand in the same torch light as the stone. */
    "\n#ifdef CSB_STONE\nif(source_mask==0)radiance*=decal_mode!=0?vec3(0.64,0.53,0.41):vec3(0.84,0.76,0.66);\n"
    /* Levers, locks and plates stay visible two and three squares away, but
     * slime and moss must not glow there. */
    "if(decal_mode==1&&abs(world_normal.y)<0.5){float top=max(albedo.r,max(albedo.g,albedo.b));"
    "float hue=(top-min(albedo.r,min(albedo.g,albedo.b)))/max(top,0.001);"
    "radiance*=1.0+smoothstep(0.3,0.6,hue)*3.5*(1.0-0.85*growth)*clamp(length(world_pos.xz)-1.6,0.0,2.4);}\n#endif\n"
    "float facing=max(dot(n,v),0.0);float core=emissive_core*facing*facing;"
    "radiance+=mix(albedo,vec3(1.0,0.88,0.62),core)*emission;\n"
    /* G86 is a monochrome stone track in F31. Restrain the warm indirect
     * cast on this near surface so it reads with the adjacent masonry. */
    "if(decal_mode==3){float luma=dot(radiance,vec3(0.2126,0.7152,0.0722));"
    "radiance=mix(radiance,vec3(luma),0.82);}\n"
    /* Contact ellipses belong to the floor and its decals. A G503/G582
     * coin is thinner than the floor tolerance and would shade itself. */
    "if(actor_contact_strength>0.0&&(source_mask!=0||decal_mode!=0)&&actor_contact_count>0&&"
    "abs(world_pos.y)<0.015&&n0.y>0.85){"
    "float shade=0.0;"
    "for(int i=0;i<actor_contact_count;i++){"
    "vec4 c=actor_contacts[i];"
    "vec2 delta=abs(world_pos.xz-c.xy);"
    "if(delta.x<c.z&&delta.y<c.w){"
    "vec2 q=(world_pos.xz-c.xy)/c.zw;"
    "float r2=dot(q,q);"
    "float profile=0.65*(1.0-smoothstep(0.0,0.65,r2))+"
    "0.35*(1.0-smoothstep(0.0,1.0,r2));"
    "shade=max(shade,actor_contact_weights[i]*profile);}}"
    "radiance*=1.0-actor_contact_strength*shade;}\n"
    "float distance_to_eye=length(eye-world_pos);"
    "float transmission=atmospheric_transmission(atmosphere_density,distance_to_eye);"
    /* Extinction removes chroma with distance. A cool, low-energy
     * ambient term represents suspended dust in the unlit dungeon. */
    "float haze=1.0-transmission;"
    "float luminance=dot(radiance,vec3(0.2126,0.7152,0.0722));"
    "radiance=mix(radiance,vec3(luminance),0.35*haze);"
    "vec3 env_fog=texture(environment_map,env_uv(vec3(0.0,0.0,-1.0))).rgb;"
    "vec3 fog_light=mix(env_fog,vec3(0.10,0.16,0.23),0.7)*source_fog_light;"
    "\n#ifdef CSB_STONE\nfog_light=stone_dark;"
    "transmission*=stone_far(distance_to_eye);\n#endif\n"
    "vec3 scattered=torch_inscatter(eye,world_pos,distance_to_eye,pit_shaft);"
    "radiance=mix(fog_light,radiance,transmission)+scattered;"
    "\n#ifdef CSB_STONE\nradiance*=stone_night(distance_to_eye);\n#endif\n"
    "bool ripple_pixel=false;"
    /* Only the structural source floor receives the optional reflection.
     * Floor ornaments and upward-facing actor triangles have their own
     * materials even when they lie on the same plane. */
    "if(planar_pass==0&&planar_strength>0.0&&source_mask!=0&&decal_mode==0&&"
    "all(greaterThanEqual(uv,floor_source_rect.xy))&&"
    "all(lessThanEqual(uv,floor_source_rect.zw))&&"
    "abs(world_pos.y-planar_height)<0.002&&n0.y>0.95){"
    "vec2 ruv=gl_FragCoord.xy/scene_extent;"
    "if(planar_ripple_amplitude>0.0){"
    "vec2 p=world_pos.xz;float t=planar_ripple_phase;"
    "float a=sin(dot(p,vec2(8.0,3.0))+t);"
    "float b=sin(dot(p,vec2(-4.0,11.0))-2.0*t);"
    "float c=sin(dot(p,vec2(15.0,-7.0))+t);"
    "vec2 wave=vec2(0.65*a+0.35*c,0.65*b+0.35*c)*0.70710678;"
    "float edge=min(min(ruv.x,1.0-ruv.x),min(ruv.y,1.0-ruv.y));"
    "ruv+=wave*planar_ripple_amplitude*smoothstep(0.0,0.02,edge);"
    "ripple_pixel=true;}"
    "vec3 reflected=texture(planar_map,ruv).rgb;"
    "float fresnel=0.02+0.98*pow(1.0-clamp(dot(n0,v),0.0,1.0),5.0);"
    "radiance=mix(radiance,reflected,planar_strength*fresnel);}"
    /* The source view ends at D4. Fade horizontal surfaces into the
     * unlit background before their geometry ends, including reflections. */
    "if(source_mask!=0&&abs(n0.y)>0.95&&"
    "(abs(world_pos.y)<0.001||abs(world_pos.y-1.0)<0.001))"
    "radiance*=source_horizon_visibility(-world_pos.z);"
    /* History alpha is private to the single-sample scene and resolve.
     * Scene geometry owns 1, each actor has a distinct negative integer
     * and changing water or field coverage owns 0 (never reusable). */
    "result=vec4(radiance,ripple_pixel?0.0:previous_offset_owner.w);"
    /* Thin cloth and wings are clearest where they face the camera. */
    "\n#ifndef CSB_STRUCTURE\nif(veil_opacity>0.0){float edge=1.0-abs(dot(n,v));"
    "result.a=smoothstep(veil_hem.x,veil_hem.y,world_pos.y)*"
    "max(mix(veil_opacity,0.9,edge*edge*edge),clamp(emission,0.0,1.0));"
    /* Clear glass shows its shine and little else. */
    "if(veil_hem.x<-2500.0)result.a=clamp(mix(veil_opacity,0.80,edge*edge)+"
    "2.5*max(dot(radiance,vec3(0.3))-0.1,0.0),0.0,1.0);}\n#endif\n"
    "vec4 old=previous_view_projection*"
    "vec4(deformation_motion!=0?previous_world_pos:"
    "world_pos+previous_offset_owner.xyz,1.0);"
    "vec3 ndc=old.xyz/max(old.w,0.00001);"
    "vec2 old_uv=(ndc.xy+previous_jitter)*0.5+0.5;"
    /* Store displacement, not absolute UVs. Half-float absolute UVs
     * quantize to nearly two pixels at 4K, creating false motion on a
     * stationary camera. Small displacements retain subpixel precision. */
    /* Store the complement of depth in the half-float motion target.
     * Values close to one otherwise lose more precision than the
     * temporal depth tolerance permits on distant surfaces. */
    "motion=vec4(old_uv-gl_FragCoord.xy/scene_extent,"
    "(1.0-ndc.z)*0.5,old.w>0.0&&!ripple_pixel?1.0:0.0);}\n";
static const char temporal_fragment_source[] =
#include "csb_v22_temporal_glsl.inc"
    ;
static const char focus_fragment_source[] =
#include "csb_v22_focus_glsl.inc"
    ;
static const char display_vertex_source[] =
    "#version 330 core\n"
    "out vec2 uv;\n"
    "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
    "uv=p;gl_Position=vec4(p*2.0-1.0,0.0,1.0);}\n";
/* Extract bright radiance before downsampling so small highlights survive
 * the quarter-resolution bloom pyramid. */
static const char bloom_fragment_source[] =
#include "csb_v22_bloom_glsl.inc"
    ;
static const char bloom_resolve_fragment_source[] =
#include "csb_v22_bloom_resolve_glsl.inc"
    ;
/* Cache the neighborhood at scene resolution when upscaling. Store depth
 * alongside it so the display pass can recompute across depth boundaries. */
static const char contact_fragment_source[] =
    "#version 330 core\n"
    "in vec2 uv;out vec2 result;uniform sampler2D scene_depth;"
#include "csb_v22_post_glsl.inc"
#include "csb_v22_contact_glsl.inc"
    "void main(){result=contact_sample(scene_depth,uv);}";
static const char display_fragment_source[] =
    "#version 330 core\n"
    "in vec2 uv; out vec4 result; uniform sampler2D hdr_scene;\n"
    "uniform sampler2D motion_map,scene_depth,bloom_scene,contact_scene,focus_scene;\n"
    "#ifdef CSB_NATIVE_DISPLAY\nconst float use_contact_map=0.0;\n"
    "#else\nuniform float use_contact_map;\n#endif\n"
    "uniform float exposure,bloom_strength,motion_blur_strength,contact_occlusion_strength;\n"
    "#ifdef CSB_NATIVE_DISPLAY\nconst float history_ready=0.0;\n"
    "#else\nuniform float history_ready;\n#endif\n"
    "uniform float hdr_headroom;"
    "uniform float dof_strength,dof_has_focus;\n"
    "#ifdef CSB_NATIVE_DISPLAY\nconst bool dof_linear=false;\n"
    "#else\nuniform bool dof_linear;\n#endif\n"
    "uniform vec4 dof_projection_z;uniform float dof_pixels_per_unit;"
    "uniform vec2 jitter_delta_uv,jitter_uv,display_extent;\n"
#include "csb_v22_dof_glsl.inc"
#include "csb_v22_post_glsl.inc"
#include "csb_v22_blur_glsl.inc"
#include "csb_v22_contact_glsl.inc"
    /* Geometry and temporal history stay on the jittered scene grid.
     * Sample that grid at the projected location of each stable output
     * pixel. Otherwise the Halton offset moves the displayed image. */
    "void main(){\n"
    "#ifdef CSB_NATIVE_DISPLAY\n"
    "vec2 sample_uv=vec2(uv.x,1.0-uv.y);"
    "vec3 radiance=texture(hdr_scene,sample_uv).rgb;\n"
    "#else\n"
    "vec2 sample_uv=vec2(uv.x,1.0-uv.y)+jitter_uv;"
    "vec3 radiance=post_spatial_resolve(hdr_scene,sample_uv,display_extent,jitter_uv);\n"
    "#endif\n"
    /* Motion and aperture gathers use the same scene cell and depth.
     * Reuse the plane stencil when both gathers run on this pixel. */
    "vec2 shared_slope=vec2(0.0);bool slope_ready=false;"
    "if(motion_blur_strength>0.0&&history_ready>0.5){"
    "vec4 motion=texture(motion_map,sample_uv);"
    "if(motion.w>0.999){"
    "vec2 px=1.0/display_extent;"
    "vec2 extent=display_extent;"
    "vec2 velocity=post_blur_velocity((-motion.xy-jitter_delta_uv)*"
    "motion_blur_strength,extent);"
    "float pixels=length(velocity/px);if(pixels>0.75){"
    "ivec2 ds=textureSize(scene_depth,0);"
    "ivec2 dc=clamp(ivec2(sample_uv*vec2(ds)),ivec2(0),ds-1);"
    "float center_depth=texelFetch(scene_depth,dc,0).r;"
    "float owner=texelFetch(hdr_scene,dc,0).a;"
    "vec2 slope=post_depth_plane(scene_depth,dc,ds,center_depth);"
    "shared_slope=slope;slope_ready=true;"
    "vec4 total=vec4(radiance,1.0);"
    "vec3 kernel=post_motion_kernel(pixels);"
    "for(int k=1;k<=8;k++){if(k>int(kernel.x))break;"
    "vec2 tap=post_motion_tap(kernel,k);vec2 p=sample_uv-velocity*tap.x;"
    "if(all(greaterThanEqual(p,vec2(0.0)))&&all(lessThanEqual(p,vec2(1.0)))){"
    "total+=post_blur_tap(hdr_scene,scene_depth,p,ds,dc,center_depth,slope,false,owner)*tap.y;}}"
    "radiance=mix(radiance,total.rgb/total.a,post_motion_gain(pixels));}}}\n"
    /* Gather a depth-compatible disc using a bounded thin-lens
     * approximation. The focus is the visible upper-body proxy. */
    "if(dof_strength>0.0&&dof_has_focus>0.5){"
    "float dof_focus_depth=texelFetch(focus_scene,ivec2(0),0).r;"
    "if(dof_focus_depth>=0.0){"
    "ivec2 ds=textureSize(scene_depth,0);"
    "ivec2 dc=clamp(ivec2(sample_uv*vec2(ds)),ivec2(0),ds-1);"
    "float depth=texelFetch(scene_depth,dc,0).r;"
    "float distance_to_eye=dof_distance(depth,dof_projection_z);"
    "float focus=dof_distance(dof_focus_depth,dof_projection_z);"
    "float radius=min(post_dof_limit(display_extent.y),"
    "dof_radius(distance_to_eye,focus,"
    "dof_pixels_per_unit,dof_strength));"
    /* Fade with the continuous circle of confusion. Only nearest
     * gathers need a quantized sample location for stable texel ties. */
    "if(radius>0.75){vec2 px=1.0/display_extent;"
    "float sample_radius=post_dof_sample_radius(radius,dof_linear);"
    "vec2 slope=slope_ready?shared_slope:post_depth_plane(scene_depth,dc,ds,depth);"
    "vec4 sum=vec4(radiance,1.0)*2.0;"
    "int taps=radius>4.0?16:8;float fade=post_bokeh_fade(radius);"
    "for(int k=0;k<16;k++){if(k>=taps)break;"
    "vec2 p=sample_uv+post_bokeh_offset(k)*px*sample_radius;"
    "if(all(greaterThanEqual(p,vec2(0.0)))&&all(lessThanEqual(p,vec2(1.0)))){"
    "float weight=post_bokeh_weight(k,fade);"
    "if(dof_linear){sum+=post_blur_tap(hdr_scene,scene_depth,p,ds,dc,depth,slope,true,0.0)*weight;}"
    /* Native non-temporal color uses nearest filtering. Read the same
     * texel as depth, resolving boundary ties consistently. */
    "else{ivec2 sc=clamp(ivec2((p+px*0.001)*vec2(ds)),ivec2(0),ds-1);"
    "float sd=texelFetch(scene_depth,sc,0).r;"
    "float w=post_depth_weight(sd,depth,slope,vec2(sc-dc));"
    "sum+=vec4(texelFetch(hdr_scene,sc,0).rgb,1)*(w*weight);}}}"
    "radiance=mix(radiance,sum.rgb/sum.a,smoothstep(0.75,1.5,radius));}}}\n"
    "if(contact_occlusion_strength>0.0){"
    "float occlusion=contact_resolve(scene_depth,contact_scene,sample_uv,use_contact_map>0.5);"
    "radiance*=1.0-contact_occlusion_strength*occlusion*0.35;}\n"
    "if(bloom_strength>0.0){"
    "radiance+=texture(bloom_scene,sample_uv).rgb*bloom_strength;}\n"
    "radiance*=exposure;\n"
    "vec3 mapped=(radiance*(2.51*radiance+0.03))/"
    "(radiance*(2.43*radiance+0.59)+0.14);\n"
    /* ReDMCSB VIDEODRV.C G8151..G8156 supplies RGB6 source colors. V2.2
     * shades their decoded sRGB material in linear light and encodes the
     * tone-mapped display value with the matching sRGB transfer curve. */
    "mapped=clamp(mapped,0.0,1.0);"
    /* SDL's linear HDR output accepts SDR-white-relative Rec.709 values.
     * Preserve the SDR shoulder below white and recover bright highlights
     * within the display's available headroom. The compositor owns PQ and
     * the output gamut conversion. */
    "if(hdr_headroom>0.0){float peak=max(max(radiance.r,radiance.g),radiance.b);"
    "float room=hdr_headroom-1.0;float extra=room>0.0?"
    "room*(1.0-exp(-max(peak-1.0,0.0)/room)):0.0;"
    "float base=max(max(mapped.r,mapped.g),mapped.b);"
    "if(base>0.00001)mapped*=min(hdr_headroom,base+extra)/base;"
    "result=vec4(mapped,1.0);return;}"
    "vec3 low=12.92*mapped;"
    "vec3 high=1.055*pow(mapped,vec3(1.0/2.4))-0.055;"
    "result=vec4(mix(high,low,lessThanEqual(mapped,vec3(0.0031308))),1.0);}\n";

static GLuint compile_shader(GLenum kind, const char *source)
{
    GLuint shader = glCreateShader(kind);
    GLint compiled = 0;
    if (!shader) return 0;
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char log[2048];
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "CSB shader compilation failed: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

static GLuint link_program(const char *vertex, const char *fragment)
{
    GLuint v = compile_shader(GL_VERTEX_SHADER, vertex);
    GLuint f = compile_shader(GL_FRAGMENT_SHADER, fragment);
    GLuint program = 0;
    GLint linked = 0;
    if (v && f) {
        program = glCreateProgram();
        if (program) {
            glAttachShader(program, v);
            glAttachShader(program, f);
            glLinkProgram(program);
            glGetProgramiv(program, GL_LINK_STATUS, &linked);
            if (!linked) {
                char log[2048];
                glGetProgramInfoLog(program, sizeof(log), NULL, log);
                fprintf(stderr, "CSB shader link failed: %s\n", log);
            }
        }
    }
    if (v) glDeleteShader(v);
    if (f) glDeleteShader(f);
    if (!linked && program) {
        glDeleteProgram(program);
        program = 0;
    }
    return program;
}

/* Insert a compile-time mode after the GLSL version directive. Optional
 * variants fall back to their general program if compilation fails. */
static GLuint link_defined_program(const char *vertex, const char *fragment,
                                   const char *define)
{
    static const char version[] = "#version 330 core\n";
    const size_t v = sizeof(version) - 1, d = strlen(define);
    size_t n = strlen(fragment);
    char *source;
    GLuint program;
    if (n < v || memcmp(fragment, version, v)) return 0;
    source = malloc(n + d + 1);
    if (!source) return 0;
    memcpy(source, version, v);
    memcpy(source + v, define, d);
    memcpy(source + v + d, fragment + v, n - v + 1);
    program = link_program(vertex, source);
    free(source);
    return program;
}

/* The wall block must match its C layout. The zero-torch variant may
 * optimize it away entirely. Returns zero when the program is unusable. */
static int bind_wall_block(GLuint program, int optional)
{
    GLuint block = program ? glGetUniformBlockIndex(program, "WallData") : GL_INVALID_INDEX;
    GLint size = 0;
    if (!program) return 0;
    if (block == GL_INVALID_INDEX) return optional;
    glGetActiveUniformBlockiv(program, block, GL_UNIFORM_BLOCK_DATA_SIZE, &size);
    if (size != (GLint)sizeof(CSB_V22_WallUBO)) return 0;
    glUniformBlockBinding(program, block, 0);
    return 1;
}

/* Read only the bounded, generated 2048px study. Smaller uploads reduce
 * the cost of the three mipmapped texture arrays. */
static SDL_Surface *shared_map_surface(const char *directory, const char *name,
                                       const char *channel, int resolution)
{
    char path[2048];
    uint8_t header[24];
    FILE *file;
    long length;
    SDL_Surface *source, *scaled;
    stbi_uc *pixels;
    int width, height, components;
    int n = snprintf(path, sizeof(path), "%s/%s_%s.png", directory, name, channel);
    if (n < 0 || (size_t)n >= sizeof(path) || !(file = fopen(path, "rb")))
        return NULL;
    if (fseek(file, 0, SEEK_END) || (length = ftell(file)) < 24 ||
        length > 16 * 1024 * 1024 || fseek(file, 0, SEEK_SET) ||
        fread(header, 1, sizeof(header), file) != sizeof(header)) {
        fclose(file);
        return NULL;
    }
    fclose(file);
    if (memcmp(header, "\x89PNG\r\n\x1a\n", 8) ||
        memcmp(header + 12, "IHDR", 4) ||
        memcmp(header + 16, "\0\0\x08\0\0\0\x08\0", 8)) return NULL;
    pixels = stbi_load(path, &width, &height, &components, 4);
    if (!pixels) return NULL;
    /* The surface borrows the pixels, so they are freed after it. */
    source = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGBA32, pixels, width * 4);
    scaled = SDL_CreateSurface(resolution, resolution, SDL_PIXELFORMAT_RGBA32);
    if (!source || !scaled || !SDL_SetSurfaceBlendMode(source, SDL_BLENDMODE_NONE) ||
        !SDL_BlitSurfaceScaled(source, NULL, scaled, NULL, SDL_SCALEMODE_LINEAR)) {
        SDL_DestroySurface(scaled);
        SDL_DestroySurface(source);
        stbi_image_free(pixels);
        return NULL;
    }
    SDL_DestroySurface(source);
    stbi_image_free(pixels);
    return scaled;
}

static int load_shared_dungeon_sized(
    CSB_V22_GLRenderer *renderer, const char *directory,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT], int resolution)
{
    static const char *names[] = {"floor", "ceiling", "wall", "iron-door"};
    static const char *channels[] = {"basecolor", "normal_opengl", "orm"};
    static const int surfaces[] = {CSB_V22_F31_FLOOR_SET0,
        CSB_V22_F31_CEILING_SET0, CSB_V22_F31_WALL_D1C_SET0,
        CSB_V22_F31_DOOR_D1C_SET0, CSB_V22_F31_DOOR_DESTROYED_D1C_SET0,
        CSB_V22_F31_DOOR_D1C_SET1, CSB_V22_F31_DOOR_D1C_SET2,
        CSB_V22_F31_DOOR_D1C_SET3, CSB_V22_F31_DOOR_DESTROYED_D1C_SET1,
        CSB_V22_F31_DOOR_DESTROYED_D1C_SET2, CSB_V22_F31_DOOR_DESTROYED_D1C_SET3};
    CSB_V22_GLState *state;
    uint8_t *ceiling = NULL;
    const size_t ceiling_bytes = (size_t)resolution * resolution * 4u;
    CSB_V22_GLHostBindings host;
    GLuint maps[3] = {0};
    GLfloat bounds[11][4];
    GLint alignment, row_length, skip_rows, skip_pixels, unpack_buffer;
    GLfloat anisotropy = 1.0f;
    int ok = 0;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !directory || !directory[0] || !rects) return 0;
    for (int i = 0; i < 11; ++i) {
        const CSB_V22_AtlasRect *r = &rects[surfaces[i]];
        if (!(r->u0 >= 0 && r->v0 >= 0 && r->u1 > r->u0 &&
              r->v1 > r->v0 && r->u1 <= 1 && r->v1 <= 1)) return 0;
        bounds[i][0] = r->u0;
        bounds[i][1] = r->v0;
        bounds[i][2] = r->u1;
        bounds[i][3] = r->v1;
    }
    /* The F31 ceiling is granular rock. Keep its relief independent of
     * the shared masonry map used by other surfaces and games. */
    ceiling = malloc(ceiling_bytes * 3u);
    if (ceiling && !csb_v22_ceiling_pbr_build(resolution, ceiling,
            ceiling + ceiling_bytes, ceiling + 2u*ceiling_bytes, ceiling_bytes)) {
        free(ceiling);
        ceiling = NULL;
    }
    if (!ceiling) return 0;
    capture_host_bindings(&host);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &row_length);
    glGetIntegerv(GL_UNPACK_SKIP_ROWS, &skip_rows);
    glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &skip_pixels);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack_buffer);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glGenTextures(3, maps);
    if (SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic") ||
        SDL_GL_ExtensionSupported("GL_ARB_texture_filter_anisotropic")) {
        GLfloat maximum = 1.0f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maximum);
        if (maximum > 1.0f) anisotropy = maximum < 8.0f ? maximum : 8.0f;
    }
    for (int channel = 0; channel < 3; ++channel) {
        glActiveTexture(GL_TEXTURE0 + 5 + channel);
        glBindTexture(GL_TEXTURE_2D_ARRAY, maps[channel]);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0,
            channel == 0 ? GL_SRGB8_ALPHA8 : GL_RGBA8,
            resolution, resolution, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER,
                        GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
        if (anisotropy > 1.0f)
            glTexParameterf(GL_TEXTURE_2D_ARRAY,
                            GL_TEXTURE_MAX_ANISOTROPY_EXT, anisotropy);
        for (int layer = 0; layer < 4; ++layer) {
            if ((layer == 1 || layer == 2) && ceiling) {
                glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
                glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer,
                    resolution, resolution, 1, GL_RGBA, GL_UNSIGNED_BYTE,
                    ceiling + (size_t)channel*ceiling_bytes);
                continue;
            }
            SDL_Surface *image = shared_map_surface(directory, names[layer],
                                                     channels[channel], resolution);
            if (!image) goto cleanup;
            glPixelStorei(GL_UNPACK_ROW_LENGTH, image->pitch / 4);
            glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer,
                resolution, resolution, 1, GL_RGBA, GL_UNSIGNED_BYTE, image->pixels);
            SDL_DestroySurface(image);
        }
        glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    }
    if (glGetError() != GL_NO_ERROR) goto cleanup;
    glDeleteTextures(3, state->shared_maps);
    memcpy(state->shared_maps, maps, sizeof(maps));
    memcpy(state->shared_rects, bounds, sizeof(bounds));
    state->shared_ready = 1;
    state->shared_resolution = resolution;
    state->shared_anisotropy = anisotropy;
    state->history_valid = 0;
    memset(maps, 0, sizeof(maps));
    ok = 1;
cleanup:
    free(ceiling);
    glDeleteTextures(3, maps);
    glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, row_length);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, skip_rows);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, skip_pixels);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)unpack_buffer);
    restore_host_bindings(&host);
    return ok;
}

static const char stone_bake_source[] =
    "#version 330 core\n"
#include "../engine/dm1_modern_stone_gl.inc"
    ;

/* Carve the wall, floor, ceiling and close-up rock on the GPU, with the
 * shader of DM1 Modern. The first pass writes the raw height fields and the
 * second derives pigment, slopes, roughness and occlusion from them. Bands
 * keep each draw below the time limit some drivers put on one command. */
static GLuint bake_stone(CSB_V22_GLState *state, int side)
{
    enum { KINDS = 4, BANDS = 16 };
    static const GLenum targets[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    GLuint maps = 0, raw = 0, fbo = 0, program = link_program(display_vertex_source, stone_bake_source);
    GLfloat anisotropy = 1.0f;
    int ok = 0;
    if (!program) return 0;
    glGenTextures(1, &maps);
    glGenTextures(1, &raw);
    glGenFramebuffers(1, &fbo);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D_ARRAY, raw);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA16F, side, side, 2, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D_ARRAY, maps);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, side, side, 2 * KINDS, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glDrawBuffers(2, targets);
    glBindVertexArray(state->vao);
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "raw"), 0);
    glUniform1i(glGetUniformLocation(program, "side"), side);
    for (int kind = 0; kind < KINDS; ++kind) {
        glUniform1i(glGetUniformLocation(program, "kind"), kind);
        for (int pass = 0; pass < 2; ++pass) {
            glBindTexture(GL_TEXTURE_2D_ARRAY, pass ? raw : 0);
            for (int i = 0; i < 2; ++i)
                glFramebufferTextureLayer(GL_FRAMEBUFFER, targets[i],
                    pass ? maps : raw, 0, pass ? 2 * kind + i : i);
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) goto done;
            glUniform1i(glGetUniformLocation(program, "derive"), pass);
            for (int band = 0; band < BANDS; ++band) {
                glViewport(0, side * band / BANDS, side, side / BANDS);
                glDrawArrays(GL_TRIANGLES, 0, 3);
            }
            if (!pass) {
                glBindTexture(GL_TEXTURE_2D_ARRAY, raw);
                glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
            }
        }
    }
    glBindTexture(GL_TEXTURE_2D_ARRAY, maps);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    if (SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic") ||
        SDL_GL_ExtensionSupported("GL_ARB_texture_filter_anisotropic")) {
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &anisotropy);
        if (anisotropy > 1.0f)
            glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT,
                            anisotropy < 8.0f ? anisotropy : 8.0f);
    }
    ok = glGetError() == GL_NO_ERROR;
done:
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &raw);
    glDeleteProgram(program);
    if (!ok) glDeleteTextures(1, &maps);
    return ok ? maps : 0;
}

int csb_v22_gl_renderer_set_carved_stone(CSB_V22_GLRenderer *renderer, int side)
{
    CSB_V22_GLState *state;
    CSB_V22_GLHostBindings host;
    GLuint maps = 0, programs[3] = {0};
    static const GLenum switches[] = {GL_DEPTH_TEST, GL_BLEND, GL_CULL_FACE, GL_SCISSOR_TEST};
    GLboolean enabled[4];
    GLint draw_fbo, read_fbo, area[4];
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) || state->stone_maps ||
        side < 256 || side > 4096 || (side & (side - 1))) return 0;
    while (glGetError() != GL_NO_ERROR) {}
    capture_host_bindings(&host);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);
    glGetIntegerv(GL_VIEWPORT, area);
    for (int i = 0; i < 4; ++i) {
        enabled[i] = glIsEnabled(switches[i]);
        glDisable(switches[i]);
    }
    maps = bake_stone(state, side);
    if (maps) {
        programs[0] = link_defined_program(scene_vertex_source, scene_fragment_source,
                                           "#define CSB_STONE\n");
        programs[1] = link_defined_program(scene_vertex_source, scene_fragment_source,
                                           "#define CSB_STONE\n#define CSB_STRUCTURE\n");
        programs[2] = link_defined_program(scene_vertex_source, scene_fragment_source,
            "#define CSB_STONE\n#define CSB_STRUCTURE\n#define CSB_NO_TORCHES\n");
    }
    for (int i = 1; i < 3; ++i)
        if (programs[i] && !bind_wall_block(programs[i], i == 2)) {
            glDeleteProgram(programs[i]);
            programs[i] = 0;
        }
    if (bind_wall_block(programs[0], 0)) {
        glDeleteProgram(state->scene_program);
        if (state->structure_program) glDeleteProgram(state->structure_program);
        if (state->no_torch_structure_program) glDeleteProgram(state->no_torch_structure_program);
        state->scene_program = programs[0];
        state->structure_program = programs[1];
        state->no_torch_structure_program = programs[1] ? programs[2] : 0;
        if (!programs[1] && programs[2]) glDeleteProgram(programs[2]);
        state->stone_maps = maps;
        state->history_valid = 0;
    } else {
        for (int i = 0; i < 3; ++i)
            if (programs[i]) glDeleteProgram(programs[i]);
        if (maps) glDeleteTextures(1, &maps);
    }
    for (int i = 0; i < 4; ++i)
        if (enabled[i]) glEnable(switches[i]);
    glViewport(area[0], area[1], area[2], area[3]);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)draw_fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)read_fbo);
    restore_host_bindings(&host);
    return state->stone_maps != 0;
}

int csb_v22_gl_renderer_load_shared_dungeon(
    CSB_V22_GLRenderer *renderer, const char *directory,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT])
{
    CSB_V22_GLState *state;
    GLint maximum = 0;
    const char *request = getenv("FIRESTAFF_CSB_PBR_RESOLUTION");
    int high;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !directory || !directory[0] || !rects) return 0;
    high = request && !strcmp(request, "2048") ? 1 :
           request && !strcmp(request, "1024") ? 0 :
           state->width >= 3840 || state->height >= 2160;
    if (high) {
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maximum);
        if (maximum >= 2048 && load_shared_dungeon_sized(renderer, directory, rects, 2048))
            return 1;
        /* A failed large allocation must not leave the smaller retry
         * poisoned by pending GL errors. */
        while (glGetError() != GL_NO_ERROR) {}
    }
    return load_shared_dungeon_sized(renderer, directory, rects, 1024);
}

int csb_v22_gl_renderer_shared_resolution(const CSB_V22_GLRenderer *renderer)
{
    const CSB_V22_GLState *state = renderer ? (const CSB_V22_GLState *)renderer->state : NULL;
    return state && state->shared_ready ? state->shared_resolution : 0;
}

void csb_v22_gl_renderer_unload_shared_dungeon(CSB_V22_GLRenderer *renderer)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || !state->shared_ready) return;
    glDeleteTextures(3, state->shared_maps);
    memset(state->shared_maps, 0, sizeof(state->shared_maps));
    state->shared_ready = 0;
    state->history_valid = 0;
}

void csb_v22_gl_renderer_set_volumes(CSB_V22_GLRenderer *renderer,
                                     const CSB_V22_GLVolume *volumes, int count)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || (count > 0 && !volumes)) return;
    state->volume_count = count < 0 ? 0 : count > CSB_V22_GL_MAX_VOLUMES
        ? CSB_V22_GL_MAX_VOLUMES : count;
    memcpy(state->volumes, volumes, (size_t)state->volume_count * sizeof(*volumes));
}

void csb_v22_gl_renderer_destroy(CSB_V22_GLRenderer *renderer)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state)) return;
    if (state->scene_program) glDeleteProgram(state->scene_program);
    if (state->structure_program) glDeleteProgram(state->structure_program);
    if (state->no_torch_structure_program) glDeleteProgram(state->no_torch_structure_program);
    if (state->temporal_program) glDeleteProgram(state->temporal_program);
    if (state->display_program) glDeleteProgram(state->display_program);
    if (state->native_display_program) glDeleteProgram(state->native_display_program);
    if (state->bloom_program) glDeleteProgram(state->bloom_program);
    if (state->bloom_resolve_program) glDeleteProgram(state->bloom_resolve_program);
    if (state->contact_program) glDeleteProgram(state->contact_program);
    if (state->focus_program) glDeleteProgram(state->focus_program);
    for (int i = 0; i < 3; ++i)
        if (state->volume_programs[i]) glDeleteProgram(state->volume_programs[i]);
    if (state->previous_position_vbo) glDeleteBuffers(1, &state->previous_position_vbo);
    for (int i = 0; i < CSB_V22_GL_MAX_ACTORS; ++i)
        free(state->previous_positions[i]);
    if (state->vbo) glDeleteBuffers(1, &state->vbo);
    if (state->scene_vbo) glDeleteBuffers(1, &state->scene_vbo);
    if (state->scene_vao) glDeleteVertexArrays(1, &state->scene_vao);
    free(state->scene_vertices);
    if (state->index_buffer) glDeleteBuffers(1, &state->index_buffer);
    free(state->indexed_vertices);
    if (state->wall_ubo) glDeleteBuffers(1, &state->wall_ubo);
    if (state->vao) glDeleteVertexArrays(1, &state->vao);
    if (state->albedo) glDeleteTextures(1, &state->albedo);
    if (state->detail) glDeleteTextures(1, &state->detail);
    if (state->environment) glDeleteTextures(1, &state->environment);
    if (state->irradiance) glDeleteTextures(1, &state->irradiance);
    if (state->brdf_lut) glDeleteTextures(1, &state->brdf_lut);
    if (state->field_sampler) glDeleteSamplers(1, &state->field_sampler);
    glDeleteTextures(3, state->shared_maps);
    if (state->stone_maps) glDeleteTextures(1, &state->stone_maps);
    for (int i = 0; i < CSB_V22_GL_MAX_ACTORS; ++i) {
        free(state->actor_textures[i].rgba);
        free(state->actor_textures[i].provided_detail);
        if (state->actor_textures[i].id)
            glDeleteTextures(1, &state->actor_textures[i].id);
        if (state->actor_textures[i].detail_id)
            glDeleteTextures(1, &state->actor_textures[i].detail_id);
    }
    if (state->planar_fbo) glDeleteFramebuffers(1, &state->planar_fbo);
    if (state->planar_color) glDeleteTextures(1, &state->planar_color);
    if (state->planar_depth) glDeleteTextures(1, &state->planar_depth);
    if (state->hdr_color) glDeleteTextures(1, &state->hdr_color);
    if (state->motion_color) glDeleteTextures(1, &state->motion_color);
    if (state->hdr_depth) glDeleteTextures(1, &state->hdr_depth);
    if (state->history_depth) glDeleteTextures(1, &state->history_depth);
    for (int i = 0; i < 2; ++i)
        if (state->temporal_color[i])
            glDeleteTextures(1, &state->temporal_color[i]);
    if (state->hdr_display_color) glDeleteTextures(1, &state->hdr_display_color);
    if (state->display_color) glDeleteTextures(1, &state->display_color);
    if (state->behind_color) glDeleteTextures(1, &state->behind_color);
    if (state->hole_mask) glDeleteTextures(1, &state->hole_mask);
    if (state->hole_program) glDeleteProgram(state->hole_program);
    if (state->rim_program) glDeleteProgram(state->rim_program);
    if (state->bloom_color) glDeleteTextures(1, &state->bloom_color);
    if (state->bloom_resolve_color) glDeleteTextures(1, &state->bloom_resolve_color);
    if (state->contact_color) glDeleteTextures(1, &state->contact_color);
    if (state->focus_color) glDeleteTextures(1, &state->focus_color);
    if (state->hdr_fbo) glDeleteFramebuffers(1, &state->hdr_fbo);
    if (state->temporal_fbo) glDeleteFramebuffers(1, &state->temporal_fbo);
    if (state->display_fbo) glDeleteFramebuffers(1, &state->display_fbo);
    if (state->bloom_fbo) glDeleteFramebuffers(1, &state->bloom_fbo);
    if (state->bloom_resolve_fbo) glDeleteFramebuffers(1, &state->bloom_resolve_fbo);
    if (state->contact_fbo) glDeleteFramebuffers(1, &state->contact_fbo);
    if (state->focus_fbo) glDeleteFramebuffers(1, &state->focus_fbo);
    free(state->readback);
    free(state);
    renderer->state = NULL;
}

static void upload_texture(GLuint texture, GLenum format, int width,
                           int height, GLenum source_format,
                           GLenum source_type, const void *pixels,
                           GLint filtering, GLint wrapping)
{
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0,
                 source_format, source_type, pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filtering);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filtering);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapping);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

static void upload_environment_levels(const float *pixels, int allocate)
{
    size_t offset = 0;
    int level;
    for (level = 0; level < CSB_V22_ENV_PREFILTER_LEVELS; ++level) {
        int width = CSB_V22_ENV_WIDTH >> level;
        int height = CSB_V22_ENV_HEIGHT >> level;
        if (allocate)
            glTexImage2D(GL_TEXTURE_2D, level, GL_RGB16F, width, height,
                         0, GL_RGB, GL_FLOAT, pixels + offset);
        else
            glTexSubImage2D(GL_TEXTURE_2D, level, 0, 0, width, height,
                            GL_RGB, GL_FLOAT, pixels + offset);
        offset += (size_t)width * height * 3u;
    }
}

int csb_v22_gl_renderer_create_scaled(
    CSB_V22_GLRenderer *renderer, int width, int height, float scene_scale,
    const uint8_t *albedo_rgba, size_t albedo_size,
    const uint8_t *detail_rgba, size_t detail_size,
    const float *environment_rgb, size_t environment_count)
{
    CSB_V22_GLState *state;
    GLuint textures[12 + 2 * CSB_V22_GL_MAX_ACTORS], framebuffers[3];
    const GLenum hdr_attachments[2] = {
        GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    float irradiance[CSB_V22_ENV_FLOATS];
    float prefiltered[CSB_V22_ENV_PREFILTER_FLOATS];
    float brdf_lut[CSB_V22_BRDF_LUT_FLOATS];
    CSB_V22_GLHostBindings host_bindings;
    GLint host_draw_fbo, host_read_fbo;
    GLint host_unpack_alignment, host_unpack_row_length;
    GLint host_unpack_skip_rows, host_unpack_skip_pixels, host_unpack_buffer;
    GLint max_texture_size = 0;
    const uint8_t empty_actor[4] = {0,0,0,0};
    const uint8_t flat_detail[4] = {128,128,255,230};
    if (!renderer || renderer->state || !csb_v22_gl_api_load() ||
        !glGetString(GL_VERSION) ||
        !csb_v22_render_extent_valid(width, height) ||
        !isfinite(scene_scale) || scene_scale < 0.5f || scene_scale > 1.0f ||
        !albedo_rgba || albedo_size < CSB_V22_F31_ATLAS_RGBA_BYTES ||
        !detail_rgba || detail_size < CSB_V22_F31_ATLAS_RGBA_BYTES ||
        !environment_rgb || environment_count < CSB_V22_ENV_FLOATS ||
        !csb_v22_source_environment_irradiance(
            environment_rgb, environment_count, irradiance,
            CSB_V22_ENV_FLOATS) ||
        !csb_v22_source_environment_prefilter(
            environment_rgb, environment_count, prefiltered,
            CSB_V22_ENV_PREFILTER_FLOATS) ||
        !csb_v22_brdf_lut_build(brdf_lut, CSB_V22_BRDF_LUT_FLOATS)) return 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max_texture_size);
    if (width > max_texture_size || height > max_texture_size) return 0;
    state = (CSB_V22_GLState *)calloc(1, sizeof(*state));
    if (state) {
        state->background_rgb[0] = 0.02f;
        state->background_rgb[1] = 0.03f;
        state->background_rgb[2] = 0.05f;
    }
    if (!state) return 0;
    renderer->state = state;
    capture_host_bindings(&host_bindings);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &host_draw_fbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &host_read_fbo);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &host_unpack_alignment);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &host_unpack_row_length);
    glGetIntegerv(GL_UNPACK_SKIP_ROWS, &host_unpack_skip_rows);
    glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &host_unpack_skip_pixels);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &host_unpack_buffer);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    memcpy(state->environment_cache[0], environment_rgb,
           sizeof(state->environment_cache[0]));
    memcpy(state->irradiance_cache[0], irradiance,
           sizeof(state->irradiance_cache[0]));
    memcpy(state->prefiltered_cache[0], prefiltered,
           sizeof(state->prefiltered_cache[0]));
    state->environment_cache_valid[0] = 1;
    state->hdr_lighting = environment_is_hdr(environment_rgb);
    state->width = width;
    state->height = height;
    state->scene_width = csb_v22_scaled_dimension(width, scene_scale);
    state->scene_height = csb_v22_scaled_dimension(height, scene_scale);
    state->exposure = 0.45f;
    state->source_specular_light = 1.0f;
    state->source_fog_light = 1.0f;
    state->bloom_strength = 0.04f;
    state->reflection_blur = 1.0f;
    state->diffuse_ibl_strength = 1.0f;
    state->integrated_reflection = 1.0f;
    state->temporal_weight = 0.85f;
    state->contact_occlusion_strength = 0.3f;
    state->actor_contact_strength = 0.34f;
    state->floor_normal_filter = 1;
    state->ceiling_normal_filter = 1;
    state->volumetric_scattering = 1.0f;
    state->torch_shadow_radius = 0.04f;
    state->torch_floor_bounce = 0.18f;
    state->torch_specular_radius = 0.04f;
    state->rough_diffuse_strength = 0.65f;
    state->specular_occlusion_strength = 1.0f;
    state->wall_vertical_contact_strength = 1.0f;
    state->torch_actor_shadows = 1;
    state->key_actor_shadows = 1;
    state->scene_program = link_program(scene_vertex_source,
                                        scene_fragment_source);
    state->structure_program = link_defined_program(scene_vertex_source,
        scene_fragment_source, "#define CSB_STRUCTURE\n");
    if (state->structure_program)
        state->no_torch_structure_program = link_defined_program(scene_vertex_source,
            scene_fragment_source, "#define CSB_STRUCTURE\n#define CSB_NO_TORCHES\n");
    state->temporal_program = link_program(display_vertex_source,
                                           temporal_fragment_source);
    state->display_program = link_program(display_vertex_source,
                                          display_fragment_source);
    state->native_display_program = link_defined_program(display_vertex_source,
        display_fragment_source, "#define CSB_NATIVE_DISPLAY\n");
    state->bloom_program = link_program(display_vertex_source,
                                        bloom_fragment_source);
    state->bloom_resolve_program = link_program(display_vertex_source,
                                               bloom_resolve_fragment_source);
    state->contact_program = link_program(display_vertex_source, contact_fragment_source);
    state->focus_program = link_program(display_vertex_source, focus_fragment_source);
    if (!state->focus_program || !state->contact_program || !state->scene_program ||
        !state->temporal_program || !state->display_program || !state->bloom_program ||
        !state->bloom_resolve_program)
        goto failed;
    {
        GLuint block = glGetUniformBlockIndex(state->scene_program, "WallData");
        GLint block_size = 0, max_block_size = 0;
        if (block == GL_INVALID_INDEX) goto failed;
        glGetActiveUniformBlockiv(state->scene_program, block,
                                  GL_UNIFORM_BLOCK_DATA_SIZE, &block_size);
        glGetIntegerv(GL_MAX_UNIFORM_BLOCK_SIZE, &max_block_size);
        if (block_size != (GLint)sizeof(CSB_V22_WallUBO) ||
            max_block_size < block_size) goto failed;
        glUniformBlockBinding(state->scene_program, block, 0);
        if (state->structure_program) {
            GLuint structure_block = glGetUniformBlockIndex(state->structure_program, "WallData");
            GLint structure_size = 0;
            if (structure_block != GL_INVALID_INDEX)
                glGetActiveUniformBlockiv(state->structure_program, structure_block,
                                          GL_UNIFORM_BLOCK_DATA_SIZE, &structure_size);
            if (structure_size != block_size) {
                glDeleteProgram(state->structure_program);
                state->structure_program = 0;
            } else {
                glUniformBlockBinding(state->structure_program, structure_block, 0);
            }
        }
        if (state->no_torch_structure_program) {
            /* The zero-torch variant may optimize away WallData entirely. */
            GLuint block = glGetUniformBlockIndex(state->no_torch_structure_program, "WallData");
            GLint size = 0;
            if (block != GL_INVALID_INDEX) {
                glGetActiveUniformBlockiv(state->no_torch_structure_program, block,
                                          GL_UNIFORM_BLOCK_DATA_SIZE, &size);
                if (size == block_size)
                    glUniformBlockBinding(state->no_torch_structure_program, block, 0);
                else {
                    glDeleteProgram(state->no_torch_structure_program);
                    state->no_torch_structure_program = 0;
                }
            }
        }
        glGenBuffers(1, &state->wall_ubo);
        glBindBuffer(GL_UNIFORM_BUFFER, state->wall_ubo);
        glBufferData(GL_UNIFORM_BUFFER, sizeof(CSB_V22_WallUBO),
                     NULL, GL_DYNAMIC_DRAW);
    }
    glGenVertexArrays(1, &state->vao);
    glBindVertexArray(state->vao);
    glGenBuffers(1, &state->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 (GLsizeiptr)CSB_V22_DRAW_MAX_VERTICES *
                     CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float),
                 NULL, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float), NULL);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
                          CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float),
                          (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE,
                          CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float),
                          (void *)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);
    /* Scene geometry survives the dynamic actor, decal and relief uploads. */
    glGenVertexArrays(1, &state->scene_vao);
    glBindVertexArray(state->scene_vao);
    glGenBuffers(1, &state->scene_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, state->scene_vbo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float), NULL);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
                          CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float),
                          (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE,
                          CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float),
                          (void *)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(state->vao);
    glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
    glGenTextures(12 + 2 * CSB_V22_GL_MAX_ACTORS, textures);
    state->albedo = textures[0];
    state->detail = textures[1];
    state->environment = textures[2];
    state->hdr_color = textures[3];
    state->display_color = textures[4];
    state->irradiance = textures[5 + 2 * CSB_V22_GL_MAX_ACTORS];
    state->brdf_lut = textures[6 + 2 * CSB_V22_GL_MAX_ACTORS];
    state->hdr_depth = textures[7 + 2 * CSB_V22_GL_MAX_ACTORS];
    state->history_depth = textures[8 + 2 * CSB_V22_GL_MAX_ACTORS];
    state->motion_color = textures[9 + 2 * CSB_V22_GL_MAX_ACTORS];
    state->temporal_color[0] = textures[10 + 2 * CSB_V22_GL_MAX_ACTORS];
    state->temporal_color[1] = textures[11 + 2 * CSB_V22_GL_MAX_ACTORS];
    for (int i = 0; i < CSB_V22_GL_MAX_ACTORS; ++i) {
        state->actor_textures[i].id = textures[5 + i];
        state->actor_textures[i].detail_id =
            textures[5 + CSB_V22_GL_MAX_ACTORS + i];
    }
    glActiveTexture(GL_TEXTURE0);
    upload_texture(state->albedo, GL_SRGB8_ALPHA8,
                   CSB_V22_F31_ATLAS_WIDTH, CSB_V22_F31_ATLAS_HEIGHT,
                   GL_RGBA, GL_UNSIGNED_BYTE, albedo_rgba,
                   GL_LINEAR, GL_CLAMP_TO_EDGE);
    csb_v22_ceiling_source_mean(albedo_rgba, state->ceiling_source_mean);
    csb_v22_floor_source_mean(albedo_rgba, state->floor_source_mean);
    glActiveTexture(GL_TEXTURE1);
    upload_texture(state->detail, GL_RGBA8,
                   CSB_V22_F31_ATLAS_WIDTH, CSB_V22_F31_ATLAS_HEIGHT,
                   GL_RGBA, GL_UNSIGNED_BYTE, detail_rgba,
                   GL_LINEAR, GL_CLAMP_TO_EDGE);
    memcpy(state->uploaded_detail, detail_rgba, sizeof(state->uploaded_detail));
    state->uploaded_detail_valid = 1;
    state->uploaded_environment_valid = 1;
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, state->environment);
    upload_environment_levels(prefiltered, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, CSB_V22_ENV_PREFILTER_LEVELS - 1);
    glActiveTexture(GL_TEXTURE3);
    upload_texture(state->irradiance, GL_RGB16F,
                   CSB_V22_ENV_WIDTH, CSB_V22_ENV_HEIGHT,
                   GL_RGB, GL_FLOAT, irradiance,
                   GL_LINEAR, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glActiveTexture(GL_TEXTURE4);
    upload_texture(state->brdf_lut, GL_RG16F,
                   CSB_V22_BRDF_LUT_SIZE, CSB_V22_BRDF_LUT_SIZE,
                   GL_RG, GL_FLOAT, brdf_lut,
                   GL_LINEAR, GL_CLAMP_TO_EDGE);
    glActiveTexture(GL_TEXTURE0);
    state->hdr_filter = scene_scale < 1.0f ? GL_LINEAR : GL_NEAREST;
    upload_texture(state->hdr_color, GL_RGBA16F, state->scene_width, state->scene_height,
                   GL_RGBA, GL_FLOAT, NULL,
                   state->hdr_filter, GL_CLAMP_TO_EDGE);
    upload_texture(state->display_color, GL_RGBA8, width, height,
                   GL_RGBA, GL_UNSIGNED_BYTE, NULL,
                   GL_NEAREST, GL_CLAMP_TO_EDGE);
    upload_texture(state->motion_color, GL_RGBA16F, state->scene_width, state->scene_height,
                   GL_RGBA, GL_FLOAT, NULL,
                   GL_NEAREST, GL_CLAMP_TO_EDGE);
    for (int i = 0; i < 2; ++i)
        upload_texture(state->temporal_color[i], GL_RGBA16F, state->scene_width, state->scene_height,
                       GL_RGBA, GL_FLOAT, NULL,
                       GL_LINEAR, GL_CLAMP_TO_EDGE);
    upload_texture(state->hdr_depth, GL_DEPTH_COMPONENT24, state->scene_width, state->scene_height,
                   GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, NULL,
                   GL_NEAREST, GL_CLAMP_TO_EDGE);
    upload_texture(state->history_depth, GL_DEPTH_COMPONENT24, state->scene_width, state->scene_height,
                   GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, NULL,
                   GL_NEAREST, GL_CLAMP_TO_EDGE);
    for (int i = 0; i < CSB_V22_GL_MAX_ACTORS; ++i) {
        upload_texture(state->actor_textures[i].id, GL_SRGB8_ALPHA8, 1, 1,
                       GL_RGBA, GL_UNSIGNED_BYTE, empty_actor,
                       GL_LINEAR, GL_CLAMP_TO_EDGE);
        upload_texture(state->actor_textures[i].detail_id, GL_RGBA8, 1, 1,
                       GL_RGBA, GL_UNSIGNED_BYTE, flat_detail,
                       GL_LINEAR, GL_CLAMP_TO_EDGE);
    }
    glGenTextures(1, &state->bloom_color);
    upload_texture(state->bloom_color, GL_RGBA16F, (state->scene_width+3)/4,
                   (state->scene_height+3)/4,
                   GL_RGBA, GL_FLOAT, NULL, GL_LINEAR,
                   GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &state->bloom_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, state->bloom_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, state->bloom_color, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        goto failed;
    glGenTextures(1, &state->bloom_resolve_color);
    upload_texture(state->bloom_resolve_color, GL_RGBA16F, (state->scene_width+3)/4,
                   (state->scene_height+3)/4, GL_RGBA, GL_FLOAT, NULL,
                   GL_LINEAR, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &state->bloom_resolve_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, state->bloom_resolve_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, state->bloom_resolve_color, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        goto failed;
    glGenTextures(1, &state->contact_color);
    upload_texture(state->contact_color, GL_RG32F,
                   csb_v22_contact_cache_needed(state->width, state->height,
                       state->scene_width, state->scene_height)
                       ? state->scene_width : 1,
                   csb_v22_contact_cache_needed(state->width, state->height,
                       state->scene_width, state->scene_height)
                       ? state->scene_height : 1,
                   GL_RG, GL_FLOAT, NULL, GL_LINEAR, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &state->contact_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, state->contact_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, state->contact_color, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        goto failed;
    glGenTextures(1, &state->focus_color);
    upload_texture(state->focus_color, GL_R32F, 1, 1, GL_RED, GL_FLOAT,
                   NULL, GL_NEAREST, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &state->focus_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, state->focus_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, state->focus_color, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        goto failed;
    glGenFramebuffers(3, framebuffers);
    state->hdr_fbo = framebuffers[0];
    state->display_fbo = framebuffers[1];
    state->temporal_fbo = framebuffers[2];
    glBindFramebuffer(GL_FRAMEBUFFER, state->hdr_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, state->hdr_color, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1,
                           GL_TEXTURE_2D, state->motion_color, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                           GL_TEXTURE_2D, state->hdr_depth, 0);
    glDrawBuffers(2, hdr_attachments);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        goto failed;
    glBindFramebuffer(GL_FRAMEBUFFER, state->temporal_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, state->temporal_color[0], 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        goto failed;
    glBindFramebuffer(GL_FRAMEBUFFER, state->display_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, state->display_color, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        goto failed;
    if (glGetError() != GL_NO_ERROR) goto failed;
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)host_draw_fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)host_read_fbo);
    restore_host_bindings(&host_bindings);
    glPixelStorei(GL_UNPACK_ALIGNMENT, host_unpack_alignment);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, host_unpack_row_length);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, host_unpack_skip_rows);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, host_unpack_skip_pixels);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)host_unpack_buffer);
    return 1;
failed:
    csb_v22_gl_renderer_destroy(renderer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)host_draw_fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)host_read_fbo);
    restore_host_bindings(&host_bindings);
    glPixelStorei(GL_UNPACK_ALIGNMENT, host_unpack_alignment);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, host_unpack_row_length);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, host_unpack_skip_rows);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, host_unpack_skip_pixels);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)host_unpack_buffer);
    return 0;
}

/* Allocate only when explicitly requested. The target follows the output
 * extent at half resolution, independently of dynamic scene scale. */
int csb_v22_gl_renderer_set_planar_reflection(
    CSB_V22_GLRenderer *renderer, float height, float strength)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    CSB_V22_GLHostBindings bindings;
    GLint draw_fbo, read_fbo, unpack;
    GLuint fbo = 0, textures[2] = {0, 0};
    int ok;
    if (!state || !isfinite(height) || !isfinite(strength) ||
        height < -100.0f || height > 100.0f || strength < 0.0f || strength > 1.0f)
        return 0;
    if (strength > 0.0f && !state->planar_fbo) {
        capture_host_bindings(&bindings);
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fbo);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        glActiveTexture(GL_TEXTURE0);
        glGenTextures(2, textures);
        glGenFramebuffers(1, &fbo);
        upload_texture(textures[0], GL_RGBA16F, (state->width+1)/2,
                       (state->height+1)/2, GL_RGBA, GL_FLOAT, NULL,
                       GL_LINEAR, GL_CLAMP_TO_EDGE);
        upload_texture(textures[1], GL_DEPTH_COMPONENT24, (state->width+1)/2,
                       (state->height+1)/2, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT,
                       NULL, GL_NEAREST, GL_CLAMP_TO_EDGE);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, textures[0], 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                               GL_TEXTURE_2D, textures[1], 0);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        ok = fbo && textures[0] && textures[1] &&
             glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)draw_fbo);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)read_fbo);
        restore_host_bindings(&bindings);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)unpack);
        if (!ok) {
            glDeleteFramebuffers(1, &fbo);
            glDeleteTextures(2, textures);
            return 0;
        }
        state->planar_fbo = fbo;
        state->planar_color = textures[0];
        state->planar_depth = textures[1];
    }
    if (state->planar_height != height || state->planar_strength != strength) {
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    state->planar_height = height;
    state->planar_strength = strength;
    return 1;
}

int csb_v22_gl_renderer_set_planar_ripples(
    CSB_V22_GLRenderer *renderer, float amplitude, float phase)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || !isfinite(amplitude) || !isfinite(phase) ||
        amplitude < 0.0f || amplitude > 0.01f) return 0;
    if (state->planar_ripple_amplitude != amplitude) {
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    state->planar_ripple_amplitude = amplitude;
    state->planar_ripple_phase = fmodf(phase, 6.28318530718f);
    return 1;
}

int csb_v22_gl_renderer_set_scene_scale(
    CSB_V22_GLRenderer *renderer, float scene_scale)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    CSB_V22_GLHostBindings bindings;
    GLuint textures[9] = {0}, fbos[5] = {0};
    GLuint old_textures[9], old_fbos[5];
    GLint draw_fbo, read_fbo, unpack_buffer;
    const GLenum attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    int width, height, ok = 0;
    GLint hdr_filter = scene_scale < 1.0f ? GL_LINEAR : GL_NEAREST;
    if (!state || !isfinite(scene_scale) ||
        scene_scale < 0.5f || scene_scale > 1.0f) return 0;
    width = csb_v22_scaled_dimension(state->width, scene_scale);
    height = csb_v22_scaled_dimension(state->height, scene_scale);
    if (width == state->scene_width && height == state->scene_height) return 1;
    capture_host_bindings(&bindings);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack_buffer);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    glActiveTexture(GL_TEXTURE0);
    glGenTextures(9, textures);
    glGenFramebuffers(5, fbos);
    /* HDR color, motion, scene depth, history depth, two history colors,
     * and the quarter-resolution bloom pyramid. */
    upload_texture(textures[0], GL_RGBA16F, width, height,
                   GL_RGBA, GL_FLOAT, NULL, hdr_filter,
                   GL_CLAMP_TO_EDGE);
    upload_texture(textures[1], GL_RGBA16F, width, height,
                   GL_RGBA, GL_FLOAT, NULL, GL_NEAREST, GL_CLAMP_TO_EDGE);
    for (int j = 2; j < 4; ++j)
        upload_texture(textures[j], GL_DEPTH_COMPONENT24, width, height,
                       GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, NULL,
                       GL_NEAREST, GL_CLAMP_TO_EDGE);
    for (int j = 4; j < 6; ++j)
        upload_texture(textures[j], GL_RGBA16F, width, height,
                       GL_RGBA, GL_FLOAT, NULL, GL_LINEAR, GL_CLAMP_TO_EDGE);
    upload_texture(textures[6], GL_RGBA16F, (width+3)/4, (height+3)/4,
                   GL_RGBA, GL_FLOAT, NULL, GL_LINEAR, GL_CLAMP_TO_EDGE);
    upload_texture(textures[7], GL_RGBA16F, (width+3)/4, (height+3)/4,
                   GL_RGBA, GL_FLOAT, NULL, GL_LINEAR, GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, fbos[3]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[7], 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) goto done;
    upload_texture(textures[8], GL_RG32F,
                   csb_v22_contact_cache_needed(state->width, state->height, width, height)
                       ? width : 1,
                   csb_v22_contact_cache_needed(state->width, state->height, width, height)
                       ? height : 1,
                   GL_RG, GL_FLOAT,
                   NULL, GL_LINEAR, GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, fbos[4]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[8], 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) goto done;
    glBindFramebuffer(GL_FRAMEBUFFER, fbos[0]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[0], 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, textures[1], 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, textures[2], 0);
    glDrawBuffers(2, attachments);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) goto done;
    glBindFramebuffer(GL_FRAMEBUFFER, fbos[1]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[4], 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) goto done;
    glBindFramebuffer(GL_FRAMEBUFFER, fbos[2]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[6], 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE ||
        glGetError() != GL_NO_ERROR) goto done;
    old_textures[0] = state->hdr_color; old_textures[1] = state->motion_color;
    old_textures[2] = state->hdr_depth; old_textures[3] = state->history_depth;
    old_textures[4] = state->temporal_color[0]; old_textures[5] = state->temporal_color[1];
    old_textures[6] = state->bloom_color; old_textures[7] = state->bloom_resolve_color;
    old_fbos[0] = state->hdr_fbo; old_fbos[1] = state->temporal_fbo; old_fbos[2] = state->bloom_fbo;
    old_fbos[3] = state->bloom_resolve_fbo;
    old_textures[8] = state->contact_color; old_fbos[4] = state->contact_fbo;
    state->hdr_color = textures[0]; state->motion_color = textures[1];
    state->hdr_depth = textures[2]; state->history_depth = textures[3];
    state->temporal_color[0] = textures[4]; state->temporal_color[1] = textures[5];
    state->bloom_color = textures[6]; state->bloom_resolve_color = textures[7];
    state->hdr_fbo = fbos[0]; state->temporal_fbo = fbos[1]; state->bloom_fbo = fbos[2];
    state->bloom_resolve_fbo = fbos[3];
    state->contact_color = textures[8]; state->contact_fbo = fbos[4];
    state->scene_width = width; state->scene_height = height;
    state->hdr_filter = hdr_filter;
    state->history_valid = 0; state->history_index = 0; state->jitter_index = 0;
    ok = 1;
done:
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)draw_fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)read_fbo);
    restore_host_bindings(&bindings);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)unpack_buffer);
    if (ok) {
        glDeleteTextures(9, old_textures);
        glDeleteFramebuffers(5, old_fbos);
    } else {
        glDeleteTextures(9, textures);
        glDeleteFramebuffers(5, fbos);
        /* Allocation errors must not poison the next draw on the old targets. */
        for (int i = 0; i < 8 && glGetError() != GL_NO_ERROR; ++i) {}
    }
    return ok;
}

int csb_v22_gl_renderer_create(
    CSB_V22_GLRenderer *renderer, int width, int height,
    const uint8_t *albedo_rgba, size_t albedo_size,
    const uint8_t *detail_rgba, size_t detail_size,
    const float *environment_rgb, size_t environment_count)
{
    return csb_v22_gl_renderer_create_scaled(renderer, width, height, 1.0f,
        albedo_rgba, albedo_size, detail_rgba, detail_size,
        environment_rgb, environment_count);
}

int csb_v22_gl_renderer_update_materials(
    CSB_V22_GLRenderer *renderer,
    const uint8_t *albedo_rgba, size_t albedo_size,
    const uint8_t *detail_rgba, size_t detail_size,
    const float *environment_rgb, size_t environment_count)
{
    CSB_V22_GLState *state;
    float irradiance[CSB_V22_ENV_FLOATS];
    float prefiltered[CSB_V22_ENV_PREFILTER_FLOATS];
    const float *irradiance_data, *prefiltered_data;
    CSB_V22_GLHostBindings host_bindings;
    GLenum upload_error;
    GLint host_unpack_alignment;
    GLint host_unpack_row_length, host_unpack_skip_rows, host_unpack_skip_pixels;
    GLint host_unpack_buffer;
    int cache_slot = -1, slot, detail_changed, environment_changed;
    size_t i;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !albedo_rgba || albedo_size < CSB_V22_F31_ATLAS_RGBA_BYTES ||
        !detail_rgba || detail_size < CSB_V22_F31_ATLAS_RGBA_BYTES ||
        !environment_rgb || environment_count < CSB_V22_ENV_FLOATS)
        return 0;
    for (i = 0; i < CSB_V22_ENV_FLOATS; ++i)
        if (!isfinite(environment_rgb[i]) || environment_rgb[i] < 0.0f ||
            environment_rgb[i] > CSB_V22_ENV_MAX_RADIANCE) return 0;
    for (slot = 0; slot < CSB_V22_ENV_CACHE_SLOTS; ++slot)
        if (state->environment_cache_valid[slot] &&
            memcmp(state->environment_cache[slot], environment_rgb,
                   sizeof(state->environment_cache[slot])) == 0) {
            cache_slot = slot;
            break;
        }
    if (cache_slot >= 0) {
        irradiance_data = state->irradiance_cache[cache_slot];
        prefiltered_data = state->prefiltered_cache[cache_slot];
    } else {
        if (!csb_v22_source_environment_irradiance(
                environment_rgb, environment_count, irradiance,
                CSB_V22_ENV_FLOATS) ||
            !csb_v22_source_environment_prefilter(
                environment_rgb, environment_count, prefiltered,
                CSB_V22_ENV_PREFILTER_FLOATS)) return 0;
        irradiance_data = irradiance;
        prefiltered_data = prefiltered;
    }
    detail_changed = !state->uploaded_detail_valid ||
        memcmp(state->uploaded_detail, detail_rgba, sizeof(state->uploaded_detail)) != 0;
    environment_changed = !state->uploaded_environment_valid || cache_slot < 0 ||
        cache_slot != state->environment_cache_current;
    /* ReDMCSB DUNVIEW.C F0093:1996-2020 and F0128:2805-2814 change the
     * active dungeon palette. The CPU builder regenerates source pixels;
     * keep the four GPU samplers in sync before the next scene draw. */
    capture_host_bindings(&host_bindings);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &host_unpack_alignment);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &host_unpack_row_length);
    glGetIntegerv(GL_UNPACK_SKIP_ROWS, &host_unpack_skip_rows);
    glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &host_unpack_skip_pixels);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &host_unpack_buffer);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, state->albedo);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
                    CSB_V22_F31_ATLAS_WIDTH, CSB_V22_F31_ATLAS_HEIGHT,
                    GL_RGBA, GL_UNSIGNED_BYTE, albedo_rgba);
    if (detail_changed) {
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, state->detail);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
                        CSB_V22_F31_ATLAS_WIDTH, CSB_V22_F31_ATLAS_HEIGHT,
                        GL_RGBA, GL_UNSIGNED_BYTE, detail_rgba);
    }
    if (environment_changed) {
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, state->environment);
        upload_environment_levels(prefiltered_data, 0);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, state->irradiance);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
                        CSB_V22_ENV_WIDTH, CSB_V22_ENV_HEIGHT,
                        GL_RGB, GL_FLOAT, irradiance_data);
    }
    upload_error = glGetError();
    glPixelStorei(GL_UNPACK_ALIGNMENT, host_unpack_alignment);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, host_unpack_row_length);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, host_unpack_skip_rows);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, host_unpack_skip_pixels);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)host_unpack_buffer);
    restore_host_bindings(&host_bindings);
    if (upload_error != GL_NO_ERROR || glGetError() != GL_NO_ERROR) {
        /* A partial upload must never be treated as an exact cache hit. */
        state->uploaded_detail_valid = 0;
        state->uploaded_environment_valid = 0;
        return 0;
    }
    if (detail_changed)
        memcpy(state->uploaded_detail, detail_rgba, sizeof(state->uploaded_detail));
    state->uploaded_detail_valid = 1;
    state->uploaded_environment_valid = 1;
    csb_v22_ceiling_source_mean(albedo_rgba, state->ceiling_source_mean);
    csb_v22_floor_source_mean(albedo_rgba, state->floor_source_mean);
    if (cache_slot < 0) {
        for (cache_slot = 0; cache_slot < CSB_V22_ENV_CACHE_SLOTS;
             ++cache_slot)
            if (!state->environment_cache_valid[cache_slot]) break;
        if (cache_slot == CSB_V22_ENV_CACHE_SLOTS)
            cache_slot = (state->environment_cache_current + 1) %
                CSB_V22_ENV_CACHE_SLOTS;
        memcpy(state->environment_cache[cache_slot], environment_rgb,
               sizeof(state->environment_cache[cache_slot]));
        memcpy(state->irradiance_cache[cache_slot], irradiance,
               sizeof(state->irradiance_cache[cache_slot]));
        memcpy(state->prefiltered_cache[cache_slot], prefiltered,
               sizeof(state->prefiltered_cache[cache_slot]));
        state->environment_cache_valid[cache_slot] = 1;
    }
    state->environment_cache_current = cache_slot;
    state->hdr_lighting = environment_is_hdr(environment_rgb);
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_horizontal_source_flip(
    CSB_V22_GLRenderer *renderer, int flipped)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || (flipped != 0 && flipped != 1)) return 0;
    if (state->horizontal_source_flip != flipped) {
        state->horizontal_source_flip = flipped;
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    return 1;
}

int csb_v22_gl_renderer_set_stone_rooms(CSB_V22_GLRenderer *renderer,
                                        const float (*rooms)[4], int count)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || count < 0 || count > CSB_V22_GL_MAX_STONE_ROOMS || (count && !rooms)) return 0;
    if (state->stone_room_count != count ||
        (count && memcmp(state->stone_rooms, rooms, (size_t)count * sizeof(*rooms)))) {
        state->stone_room_count = count;
        if (count) memcpy(state->stone_rooms, rooms, (size_t)count * sizeof(*rooms));
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    return 1;
}

int csb_v22_gl_renderer_set_stone_fittings(CSB_V22_GLRenderer *renderer,
                                           const float (*fittings)[8], int count)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    float next[2][CSB_V22_GL_MAX_STONE_FITTINGS][4] = {{{0}}};
    if (!state || count < 0 || count > CSB_V22_GL_MAX_STONE_FITTINGS || (count && !fittings))
        return 0;
    for (int i = 0; i < count; ++i)
        for (int half = 0; half < 2; ++half)
            memcpy(next[half][i], fittings[i] + 4 * half, sizeof(next[half][i]));
    if (state->stone_fitting_count != count ||
        memcmp(state->stone_fittings, next, sizeof(next))) {
        state->stone_fitting_count = count;
        memcpy(state->stone_fittings, next, sizeof(next));
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    return 1;
}

int csb_v22_gl_renderer_set_door_windows(CSB_V22_GLRenderer *renderer,
                                         const float (*windows)[8], int count)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || count < 0 || count > CSB_V22_GL_MAX_DOOR_WINDOWS || (count && !windows))
        return 0;
    for (int i = 0; i < count; ++i)
        for (int k = 0; k < 8; ++k)
            if (!isfinite(windows[i][k])) return 0;
    if (state->door_window_count != count ||
        (count && memcmp(state->door_windows, windows, (size_t)count * sizeof(*windows)))) {
        state->door_window_count = count;
        if (count) memcpy(state->door_windows, windows, (size_t)count * sizeof(*windows));
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    return 1;
}

int csb_v22_gl_renderer_set_horizontal_map_pose(
    CSB_V22_GLRenderer *renderer, int map_x, int map_y, int direction)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || map_x < 0 || map_x > 31 || map_y < 0 || map_y > 31 ||
        direction < 0 || direction > 3) return 0;
    if (state->horizontal_map_x != map_x || state->horizontal_map_y != map_y ||
        state->horizontal_map_direction != direction) {
        state->horizontal_map_x = map_x;
        state->horizontal_map_y = map_y;
        state->horizontal_map_direction = direction;
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    return 1;
}

int csb_v22_gl_renderer_set_environment_quarter_turn(
    CSB_V22_GLRenderer *renderer, int direction)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || direction < 0 || direction > 3) return 0;
    if (state->environment_quarter_turn != direction) {
        state->environment_quarter_turn = direction;
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    return 1;
}

int csb_v22_gl_renderer_set_background(
    CSB_V22_GLRenderer *renderer, float red, float green, float blue)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(red) || !isfinite(green) || !isfinite(blue) ||
        red < 0 || red > 1 || green < 0 || green > 1 || blue < 0 || blue > 1)
        return 0;
    state->background_rgb[0] = red;
    state->background_rgb[1] = green;
    state->background_rgb[2] = blue;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_atmosphere(
    CSB_V22_GLRenderer *renderer, float density)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(density) || density < 0.0f || density > 1.0f) return 0;
    state->atmosphere_density = density;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_volumetric_scattering(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(strength) || strength < 0.0f || strength > 2.0f) return 0;
    state->volumetric_scattering = strength;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_source_specular_light(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(strength) || strength < 0.0f || strength > 1.0f) return 0;
    if (state->source_specular_light != strength) {
        state->source_specular_light = strength;
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    return 1;
}

int csb_v22_gl_renderer_set_source_fog_light(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(strength) || strength < 0.0f || strength > 1.0f) return 0;
    if (state->source_fog_light != strength) {
        state->source_fog_light = strength;
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    return 1;
}

int csb_v22_gl_renderer_set_exposure(
    CSB_V22_GLRenderer *renderer, float exposure)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(exposure) || exposure < 0.1f || exposure > 4.0f) return 0;
    state->exposure = exposure;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_bloom(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(strength) || strength < 0.0f || strength > 0.25f)
        return 0;
    state->bloom_strength = strength;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_reflection_blur(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return 0;
    state->reflection_blur = strength;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_diffuse_ibl(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return 0;
    state->diffuse_ibl_strength = strength;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_integrated_reflection(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return 0;
    state->integrated_reflection = strength;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_temporal_aa(
    CSB_V22_GLRenderer *renderer, int enabled)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        (enabled != 0 && enabled != 1)) return 0;
    if (state->temporal_aa != enabled) {
        state->temporal_aa = enabled;
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    return 1;
}

int csb_v22_gl_renderer_reset_temporal_aa(CSB_V22_GLRenderer *renderer)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state)) return 0;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_temporal_weight(
    CSB_V22_GLRenderer *renderer, float weight)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(weight) || weight < 0.0f || weight > 0.95f) return 0;
    state->temporal_weight = weight;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_motion_blur(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return 0;
    state->motion_blur_strength = strength;
    return 1;
}

int csb_v22_gl_renderer_set_depth_of_field(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return 0;
    state->depth_of_field_strength = strength;
    return 1;
}

int csb_v22_gl_renderer_set_wall_vertical_contact(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return 0;
    state->wall_vertical_contact_strength = strength;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_specular_occlusion(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return 0;
    state->specular_occlusion_strength = strength;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_rough_diffuse(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return 0;
    state->rough_diffuse_strength = strength;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_torch_specular_radius(
    CSB_V22_GLRenderer *renderer, float radius)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || !isfinite(radius) || radius < 0.0f || radius > 0.1f)
        return 0;
    state->torch_specular_radius = radius;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_torch_floor_bounce(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return 0;
    state->torch_floor_bounce = strength;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_torch_shadow_radius(
    CSB_V22_GLRenderer *renderer, float radius)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || !isfinite(radius) || radius < 0.0f || radius > 0.1f) return 0;
    state->torch_shadow_radius = radius;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_torch_actor_shadows(
    CSB_V22_GLRenderer *renderer, int enabled)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || (enabled != 0 && enabled != 1)) return 0;
    state->torch_actor_shadows = enabled;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_key_actor_shadows(
    CSB_V22_GLRenderer *renderer, int enabled)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || (enabled != 0 && enabled != 1)) return 0;
    state->key_actor_shadows = enabled;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_actor_contact_strength(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return 0;
    state->actor_contact_strength = strength;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_contact_occlusion(
    CSB_V22_GLRenderer *renderer, float strength)
{
    CSB_V22_GLState *state;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !isfinite(strength) || strength < 0.0f || strength > 1.0f)
        return 0;
    state->contact_occlusion_strength = strength;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

/* Allocate the linear display target only for an HDR presenter. The SDR
 * attachment stays intact and is restored when HDR is disabled. */
int csb_v22_gl_renderer_set_hdr_output(CSB_V22_GLRenderer *renderer, float headroom)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    GLint draw_fbo, read_fbo, texture, unpack;
    GLuint previous, next;
    int ok;
    if (!state || !isfinite(headroom) ||
        (headroom != 0.0f && (headroom < 1.0f || headroom > 16.0f))) return 0;
    if (headroom == state->hdr_output_headroom) return 1;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack);
    previous = state->hdr_output_headroom > 0.0f
        ? state->hdr_display_color : state->display_color;
    if (headroom > 0.0f && !state->hdr_display_color) {
        glGenTextures(1, &state->hdr_display_color);
        glBindTexture(GL_TEXTURE_2D, state->hdr_display_color);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, state->width, state->height,
                     0, GL_RGBA, GL_FLOAT, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    next = headroom > 0.0f ? state->hdr_display_color : state->display_color;
    glBindFramebuffer(GL_FRAMEBUFFER, state->display_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, next, 0);
    ok = next && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    if (glGetError() != GL_NO_ERROR) ok = 0;
    if (!ok)
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, previous, 0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)draw_fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)read_fbo);
    glBindTexture(GL_TEXTURE_2D, (GLuint)texture);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)unpack);
    if (!ok) {
        if (state->hdr_display_color && previous != state->hdr_display_color) {
            glDeleteTextures(1, &state->hdr_display_color);
            state->hdr_display_color = 0;
        }
        return 0;
    }
    state->hdr_output_headroom = headroom;
    state->hdr_frame_valid = 0;
    return 1;
}

/* Read the last successful linear HDR display frame. The display shader
 * flips the source vertically, so GL's first read row is the top image row. */
static int read_hdr(CSB_V22_GLRenderer *renderer, void *rgba, size_t count, GLenum type)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    GLint fbo, buffer, alignment, row_length, skip_rows, skip_pixels, swap_bytes;
    size_t needed;
    int ok;
    if (!state || !rgba || !state->hdr_frame_valid ||
        state->hdr_output_headroom <= 0.0f) return 0;
    needed = (size_t)state->width * (size_t)state->height * 4u;
    if (count < needed) return 0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &fbo);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &buffer);
    glGetIntegerv(GL_PACK_ALIGNMENT, &alignment);
    glGetIntegerv(GL_PACK_ROW_LENGTH, &row_length);
    glGetIntegerv(GL_PACK_SKIP_ROWS, &skip_rows);
    glGetIntegerv(GL_PACK_SKIP_PIXELS, &skip_pixels);
    glGetIntegerv(GL_PACK_SWAP_BYTES, &swap_bytes);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, state->display_fbo);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_PACK_SWAP_BYTES, GL_FALSE);
    glReadPixels(0, 0, state->width, state->height, GL_RGBA, type, rgba);
    ok = glGetError() == GL_NO_ERROR;
    glPixelStorei(GL_PACK_ALIGNMENT, alignment);
    glPixelStorei(GL_PACK_ROW_LENGTH, row_length);
    glPixelStorei(GL_PACK_SKIP_ROWS, skip_rows);
    glPixelStorei(GL_PACK_SKIP_PIXELS, skip_pixels);
    glPixelStorei(GL_PACK_SWAP_BYTES, swap_bytes);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)buffer);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)fbo);
    return ok;
}

/* Attach one color texture to the display framebuffer. */
static int attach_display(CSB_V22_GLState *state, GLuint texture)
{
    GLint draw_fbo, read_fbo;
    int ok;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, state->display_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, texture, 0);
    ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)draw_fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)read_fbo);
    return ok && glGetError() == GL_NO_ERROR;
}

static GLuint display_texture(const CSB_V22_GLState *state)
{
    return state->hdr_output_headroom > 0.0f
        ? state->hdr_display_color : state->display_color;
}

/* DUNVIEW.C F0124 C00 puts the view behind the wall aside before it draws
 * the wall. Between begin and end, frames go to a texture of their own. */
int csb_v22_gl_renderer_begin_behind(CSB_V22_GLRenderer *renderer)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    const int hdr = state && state->hdr_output_headroom > 0.0f;
    if (!state || state->behind_used) return 0;
    if (!state->behind_color || state->behind_hdr != hdr) {
        GLint texture, unpack;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack);
        if (!state->behind_color) glGenTextures(1, &state->behind_color);
        glBindTexture(GL_TEXTURE_2D, state->behind_color);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        glTexImage2D(GL_TEXTURE_2D, 0, hdr ? GL_RGBA16F : GL_RGBA8,
                     state->width, state->height, 0, GL_RGBA,
                     hdr ? GL_FLOAT : GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, (GLuint)texture);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)unpack);
        if (glGetError() != GL_NO_ERROR) return 0;
        state->behind_hdr = hdr;
    }
    if (!attach_display(state, state->behind_color)) {
        (void)attach_display(state, display_texture(state));
        return 0;
    }
    state->behind_used = 1;
    state->history_valid = 0;
    return 1;
}

int csb_v22_gl_renderer_end_behind(CSB_V22_GLRenderer *renderer)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || !state->behind_used) return 0;
    state->behind_used = 0;
    state->history_valid = 0;
    return attach_display(state, display_texture(state));
}

#define HOLE_QUAD(more) \
    "#version 330 core\n" more \
    "uniform mat4 view_projection;uniform vec4 hole_box,hole_cut;uniform float hole_plane;out vec2 hole_uv;\n" \
    "void main(){vec2 at=vec2(gl_VertexID&1,gl_VertexID>>1);hole_uv=mix(hole_cut.xy,hole_cut.zw,at);" \
    "gl_Position=view_projection*vec4(mix(hole_box.xy,hole_box.zw,at),hole_plane,1.0);"
/* The display framebuffer holds the top row first. */
static const char hole_vertex_source[] = HOLE_QUAD("")
    "gl_Position.y=-gl_Position.y;gl_Position.z=0.0;}\n";
static const char hole_fragment_source[] =
    "#version 330 core\n"
    "uniform sampler2D behind,hole_mask;in vec2 hole_uv;out vec4 color;\n"
    "void main(){float open=texture(hole_mask,hole_uv).r;"
    "color=vec4(texelFetch(behind,ivec2(gl_FragCoord.xy),0).rgb*open,1.0-open);}\n";
/* The tunnel lies in the wall, under whatever is in front of the wall. Its
 * depth is taken a little nearer the viewer than the rough stone. The scene
 * is linear and the mask is not. */
static const char rim_vertex_source[] = HOLE_QUAD("uniform vec2 jitter_ndc;")
    "vec4 front=view_projection*vec4(0.0,0.5,hole_plane+0.05,1.0);"
    "gl_Position.z=front.z/front.w*gl_Position.w;"
    "gl_Position.xy+=jitter_ndc*gl_Position.w;}\n";
static const char rim_fragment_source[] =
    "#version 330 core\n"
    "uniform sampler2D hole_mask;uniform vec3 glow;in vec2 hole_uv;"
    "layout(location=0) out vec4 color;layout(location=1) out vec4 motion;\n"
    "void main(){vec3 mask=texture(hole_mask,hole_uv).rgb;"
    "float ring=mask.b*(1.0-mask.r);"
    "color=vec4(0.5*ring*pow(glow,vec3(2.2)),pow(mask.g,1.5)*(1.0-0.5*ring));"
    "motion=vec4(0.0,0.0,0.0,1.0);}\n";

static void upload_hole_mask(CSB_V22_GLState *state, const uint8_t *mask_rgba,
                             int mask_width, int mask_height, uint64_t mask_id)
{
    GLint unpack, row_length, skip_rows, skip_pixels, alignment;
    if (state->hole_mask_id == mask_id) return;
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &row_length);
    glGetIntegerv(GL_UNPACK_SKIP_ROWS, &skip_rows);
    glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &skip_pixels);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    if (!state->hole_mask) glGenTextures(1, &state->hole_mask);
    upload_texture(state->hole_mask, GL_RGBA8, mask_width, mask_height,
                   GL_RGBA, GL_UNSIGNED_BYTE, mask_rgba, GL_LINEAR, GL_CLAMP_TO_EDGE);
    state->hole_mask_id = mask_id;
    glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, row_length);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, skip_rows);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, skip_pixels);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)unpack);
}

static void hole_quad(GLuint program, const float view_projection[16],
                      const float box[4], const float cut[4], float plane)
{
    glUniformMatrix4fv(glGetUniformLocation(program, "view_projection"),
                       1, GL_FALSE, view_projection);
    glUniform4fv(glGetUniformLocation(program, "hole_box"), 1, box);
    glUniform4fv(glGetUniformLocation(program, "hole_cut"), 1, cut);
    glUniform1f(glGetUniformLocation(program, "hole_plane"), plane);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

int csb_v22_gl_renderer_set_hole_rim(CSB_V22_GLRenderer *renderer,
    const uint8_t *mask_rgba, int mask_width, int mask_height, uint64_t mask_id,
    const float glow[3], const float box[4], float plane)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    CSB_V22_GLHostBindings host;
    if (!state || !mask_rgba || mask_width <= 0 || mask_height <= 0 || !mask_id ||
        !glow || !box) return 0;
    capture_host_bindings(&host);
    if (!state->rim_program)
        state->rim_program = link_program(rim_vertex_source, rim_fragment_source);
    if (state->rim_program) {
        glActiveTexture(GL_TEXTURE0);
        upload_hole_mask(state, mask_rgba, mask_width, mask_height, mask_id);
    }
    restore_host_bindings(&host);
    if (!state->rim_program || glGetError() != GL_NO_ERROR) return 0;
    memcpy(state->rim_box, box, sizeof(state->rim_box));
    memcpy(state->rim_glow, glow, sizeof(state->rim_glow));
    state->rim_plane = plane;
    state->rim_set = 1;
    return 1;
}

/* Inside the scene pass, after the solid things and before the clouds. */
static void draw_hole_rim(CSB_V22_GLState *state, const float view_projection[16],
                          const float jitter[2])
{
    static const float whole[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    GLint blend[4], texture, sampler;
    glGetIntegerv(GL_BLEND_SRC_RGB, &blend[0]);
    glGetIntegerv(GL_BLEND_DST_RGB, &blend[1]);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &blend[2]);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &blend[3]);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
    glGetIntegerv(GL_SAMPLER_BINDING, &sampler);
    glBindSampler(0, 0);
    glBindTexture(GL_TEXTURE_2D, state->hole_mask);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE, GL_SRC_ALPHA, GL_ZERO, GL_ONE);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glUseProgram(state->rim_program);
    glUniform1i(glGetUniformLocation(state->rim_program, "hole_mask"), 0);
    glUniform2fv(glGetUniformLocation(state->rim_program, "jitter_ndc"), 1, jitter);
    glUniform3fv(glGetUniformLocation(state->rim_program, "glow"), 1, state->rim_glow);
    hole_quad(state->rim_program, view_projection, state->rim_box, whole, state->rim_plane);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glBlendFuncSeparate((GLenum)blend[0], (GLenum)blend[1], (GLenum)blend[2], (GLenum)blend[3]);
    glBindTexture(GL_TEXTURE_2D, (GLuint)texture);
    glBindSampler(0, (GLuint)sampler);
    glUseProgram(state->scene_program);
}

/* F0124 C00 then brings that view back over the finished wall, inside C041.
 * mask holds the opening in red, top row first. box is left, top, right and
 * bottom on the wall plane, and cut the part of the mask that lies there. */
int csb_v22_gl_renderer_open_hole(CSB_V22_GLRenderer *renderer,
    const uint8_t *mask_rgba, int mask_width, int mask_height, uint64_t mask_id,
    const float view_projection[16], const float box[4], const float cut[4], float plane)
{
    static const GLenum caps[] = {GL_SCISSOR_TEST, GL_DEPTH_TEST, GL_CULL_FACE,
        GL_STENCIL_TEST, GL_RASTERIZER_DISCARD, GL_FRAMEBUFFER_SRGB, GL_BLEND};
    enum { CAPS = (int)(sizeof(caps) / sizeof(caps[0])) };
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    CSB_V22_GLHostBindings host;
    GLint draw_fbo, read_fbo, viewport[4], blend[4];
    GLboolean color_mask[4], enabled[CAPS];
    int ok;
    if (!state || !state->behind_color || state->behind_used || !mask_rgba ||
        mask_width <= 0 || mask_height <= 0 || !mask_id || !view_projection || !box || !cut) return 0;
    if (!state->hole_program &&
        !(state->hole_program = link_program(hole_vertex_source, hole_fragment_source)))
        return 0;
    capture_host_bindings(&host);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw_fbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read_fbo);
    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetIntegerv(GL_BLEND_SRC_RGB, &blend[0]);
    glGetIntegerv(GL_BLEND_DST_RGB, &blend[1]);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &blend[2]);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &blend[3]);
    glGetBooleanv(GL_COLOR_WRITEMASK, color_mask);
    for (int i = 0; i < CAPS; ++i) {
        enabled[i] = glIsEnabled(caps[i]);
        glDisable(caps[i]);
    }
    glActiveTexture(GL_TEXTURE1);
    glBindSampler(1, 0);
    upload_hole_mask(state, mask_rgba, mask_width, mask_height, mask_id);
    glBindTexture(GL_TEXTURE_2D, state->hole_mask);
    glActiveTexture(GL_TEXTURE0);
    glBindSampler(0, 0);
    glBindTexture(GL_TEXTURE_2D, state->behind_color);
    glBindFramebuffer(GL_FRAMEBUFFER, state->display_fbo);
    glViewport(0, 0, state->width, state->height);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE, GL_SRC_ALPHA, GL_ZERO, GL_ONE);
    glBindVertexArray(state->vao);
    glUseProgram(state->hole_program);
    glUniform1i(glGetUniformLocation(state->hole_program, "behind"), 0);
    glUniform1i(glGetUniformLocation(state->hole_program, "hole_mask"), 1);
    hole_quad(state->hole_program, view_projection, box, cut, plane);
    ok = glGetError() == GL_NO_ERROR;
    for (int i = 0; i < CAPS; ++i)
        if (enabled[i]) glEnable(caps[i]); else glDisable(caps[i]);
    glBlendFuncSeparate((GLenum)blend[0], (GLenum)blend[1], (GLenum)blend[2], (GLenum)blend[3]);
    glColorMask(color_mask[0], color_mask[1], color_mask[2], color_mask[3]);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)draw_fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)read_fbo);
    restore_host_bindings(&host);
    return ok;
}

/* Read the finished display frame, top row first. */
int csb_v22_gl_renderer_read_display(CSB_V22_GLRenderer *renderer,
                                     uint8_t *rgba, size_t size, int stride)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    GLint fbo, buffer, alignment, row_length, skip_rows, skip_pixels;
    size_t row;
    if (!state || !rgba) return 0;
    row = (size_t)state->width * 4u;
    if (stride < 0 || (size_t)stride < row || size < row ||
        (size - row) / (size_t)stride < (size_t)(state->height - 1)) return 0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &fbo);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &buffer);
    glGetIntegerv(GL_PACK_ALIGNMENT, &alignment);
    glGetIntegerv(GL_PACK_ROW_LENGTH, &row_length);
    glGetIntegerv(GL_PACK_SKIP_ROWS, &skip_rows);
    glGetIntegerv(GL_PACK_SKIP_PIXELS, &skip_pixels);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, state->display_fbo);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    if ((size_t)stride == row)
        glReadPixels(0, 0, state->width, state->height, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    else for (int y = 0; y < state->height; ++y)
        glReadPixels(0, y, state->width, 1, GL_RGBA, GL_UNSIGNED_BYTE,
                     rgba + (size_t)y * (size_t)stride);
    glPixelStorei(GL_PACK_ALIGNMENT, alignment);
    glPixelStorei(GL_PACK_ROW_LENGTH, row_length);
    glPixelStorei(GL_PACK_SKIP_ROWS, skip_rows);
    glPixelStorei(GL_PACK_SKIP_PIXELS, skip_pixels);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)buffer);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)fbo);
    return glGetError() == GL_NO_ERROR;
}

int csb_v22_gl_renderer_read_hdr(CSB_V22_GLRenderer *renderer, float *rgba, size_t count)
{
    return read_hdr(renderer, rgba, count, GL_FLOAT);
}

int csb_v22_gl_renderer_read_hdr_half(CSB_V22_GLRenderer *renderer, uint16_t *rgba, size_t count)
{
    return read_hdr(renderer, rgba, count, GL_HALF_FLOAT);
}

int csb_v22_gl_renderer_set_floor_normal_filter(
    CSB_V22_GLRenderer *renderer, int enabled)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || (enabled != 0 && enabled != 1)) return 0;
    state->floor_normal_filter = enabled;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

int csb_v22_gl_renderer_set_ceiling_normal_filter(
    CSB_V22_GLRenderer *renderer, int enabled)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state || (enabled != 0 && enabled != 1)) return 0;
    state->ceiling_normal_filter = enabled;
    state->history_valid = 0;
    state->jitter_index = 0;
    return 1;
}

static GLuint actor_texture_for_draw(CSB_V22_GLState *state,
                                      const CSB_V22_GLActorDraw *actor,
                                      int soft, GLuint *detail_id)
{
    CSB_V22_GLActorTexture *chosen = NULL;
    uint8_t *scratch, *detail, *filtered, *copy;
    size_t bytes = (size_t)actor->width * actor->height * 4u;
    int slot, scale = 1;
    /* The carved dungeon does not show the pixels of ornaments and fields.
     * Large bitmaps are Modern artwork already. */
    if (!state->stone_maps || actor->width > 160) soft = CSB_V22_SOFT_NONE;
    if (!detail_id || !csb_v22_actor_texture_size_valid(actor->width, actor->height)) return 0;
    for (slot = 0; slot < CSB_V22_GL_MAX_ACTORS; ++slot) {
        CSB_V22_GLActorTexture *entry = &state->actor_textures[slot];
        if (entry->valid && entry->width == actor->width &&
            entry->height == actor->height && entry->soft == soft &&
            entry->has_provided_detail == (actor->detail_rgba != NULL) &&
            (actor->texture_id
                ? entry->texture_id == actor->texture_id
                : !entry->texture_id && memcmp(entry->rgba, actor->rgba, bytes) == 0 &&
                  (!actor->detail_rgba || memcmp(entry->provided_detail, actor->detail_rgba, bytes) == 0))) {
            entry->used_at = ++state->actor_texture_epoch;
            *detail_id = entry->detail_id;
            return entry->id;
        }
        if (!chosen || (!entry->valid && chosen->valid) ||
            (entry->valid == chosen->valid &&
             entry->used_at < chosen->used_at)) chosen = entry;
    }
    if (!chosen) return 0;
    chosen->valid = 0;
    if (actor->sculpt_skin) {
        /* The pages are complete and named, so they need neither a border
         * nor a second copy for comparison. */
        const GLuint names[2] = {chosen->id, chosen->detail_id};
        for (int page = 0; page < 2; ++page) {
            glBindTexture(GL_TEXTURE_2D, names[page]);
            glTexImage2D(GL_TEXTURE_2D, 0, page ? GL_RGBA8 : GL_SRGB8_ALPHA8,
                         actor->width, actor->height, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                         page ? actor->detail_rgba : actor->rgba);
            glGenerateMipmap(GL_TEXTURE_2D);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            if (glGetError() != GL_NO_ERROR) return 0;
        }
        chosen->has_provided_detail = chosen->mipmapped = 1;
        goto ready;
    }
    scratch = (uint8_t *)malloc(bytes * 2);
    if (!scratch) return 0;
    copy = (uint8_t *)realloc(chosen->rgba, bytes);
    if (!copy) { free(scratch); return 0; }
    chosen->rgba = copy;
    detail = scratch;
    filtered = scratch + bytes;
    if (actor->detail_rgba) {
        uint8_t *provided_detail = (uint8_t *)realloc(chosen->provided_detail, bytes);
        if (!provided_detail) goto failed;
        chosen->provided_detail = provided_detail;
        memcpy(provided_detail, actor->detail_rgba, bytes);
        memcpy(detail, provided_detail, bytes);
    } else if (!csb_v22_actor_detail_build(actor->rgba, actor->rgba_size,
                                           actor->width, actor->height,
                                           detail, bytes)) goto failed;
    chosen->has_provided_detail = actor->detail_rgba != NULL;
    chosen->mipmapped = actor->width > 160 || soft;
    memcpy(filtered, actor->rgba, bytes);
    if (!csb_v22_actor_detail_extend_border(
            filtered, bytes, actor->width, actor->height,
            detail, bytes)) goto failed;
    uint8_t *smooth = soft ? csb_v22_soft_texture(filtered, actor->width,
                                                  actor->height, soft) : NULL;
    if (soft && !smooth) goto failed;
    if (smooth) scale = CSB_V22_SOFT_SCALE;
    glBindTexture(GL_TEXTURE_2D, chosen->id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8,
                 actor->width * scale, actor->height * scale, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, smooth ? smooth : filtered);
    free(smooth);
    if (actor->width > 160 || scale > 1) {
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    } else {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    }
    if (glGetError() != GL_NO_ERROR) goto failed;
    glBindTexture(GL_TEXTURE_2D, chosen->detail_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                 actor->width, actor->height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, detail);
    if (actor->width > 160) {
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    } else {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    }
    if (glGetError() != GL_NO_ERROR) goto failed;
    memcpy(chosen->rgba, actor->rgba, bytes);
    free(scratch);
ready:
    chosen->width = actor->width;
    chosen->height = actor->height;
    chosen->texture_id = actor->texture_id;
    chosen->soft = soft;
    chosen->used_at = ++state->actor_texture_epoch;
    chosen->valid = 1;
    ++state->actor_texture_uploads;
    *detail_id = chosen->detail_id;
    return chosen->id;
failed:
    free(scratch);
    return 0;
}

/* The field tiles repeat in both directions. Keep their sampling policy
 * separate from actor sprites that may reuse the same texture cache slot. */
static int prepare_field_texture(CSB_V22_GLState *state, GLuint texture)
{
    if (!state->field_sampler) {
        GLuint sampler = 0;
        glGenSamplers(1, &sampler);
        if (!sampler) return 0;
        glSamplerParameteri(sampler, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glSamplerParameteri(sampler, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glSamplerParameteri(sampler, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glSamplerParameteri(sampler, GL_TEXTURE_WRAP_T, GL_REPEAT);
        if (glGetError() != GL_NO_ERROR) {
            glDeleteSamplers(1, &sampler);
            return 0;
        }
        state->field_sampler = sampler;
    }
    for (int i = 0; i < CSB_V22_GL_MAX_ACTORS; ++i) {
        CSB_V22_GLActorTexture *entry = &state->actor_textures[i];
        if (entry->id != texture || !entry->valid) continue;
        if (!entry->mipmapped) {
            glBindTexture(GL_TEXTURE_2D, texture);
            glGenerateMipmap(GL_TEXTURE_2D);
            if (glGetError() != GL_NO_ERROR) return 0;
            entry->mipmapped = 1;
        }
        return 1;
    }
    return 0;
}

uint64_t csb_v22_gl_renderer_actor_upload_count(
    const CSB_V22_GLRenderer *renderer)
{
    const CSB_V22_GLState *state = renderer
        ? (const CSB_V22_GLState *)renderer->state : NULL;
    return state ? state->actor_texture_uploads : 0;
}

uint64_t csb_v22_gl_renderer_scene_upload_count(
    const CSB_V22_GLRenderer *renderer)
{
    const CSB_V22_GLState *state = renderer
        ? (const CSB_V22_GLState *)renderer->state : NULL;
    return state ? state->scene_uploads : 0;
}

static uint64_t hash_bytes(uint64_t hash, const void *bytes, size_t count)
{
    const uint8_t *data = (const uint8_t *)bytes;
    size_t i;
    for (i = 0; i < count; ++i)
        hash = (hash ^ data[i]) * UINT64_C(1099511628211);
    return hash;
}

static uint64_t hash_actor_shape(uint64_t hash,
                                 const CSB_V22_ActorPacket *packet)
{
    float origin_x = csb_v22_actor_packet_vertices(packet)[0];
    float origin_y = csb_v22_actor_packet_vertices(packet)[1];
    float origin_z = csb_v22_actor_packet_vertices(packet)[2];
    int vertex;
    if (packet->extended_shape_id)
        return hash_bytes(hash, &packet->extended_shape_id,
                          sizeof(packet->extended_shape_id));
    /* ReDMCSB DUNVIEW.C F0115:5220-5257 reads live group cells and
     * 5319-5394 chooses the aspect. Keep temporal history across only a
     * translated source actor; an aspect/mesh change invalidates it. */
    for (vertex = 0; vertex < packet->vertex_count; ++vertex) {
        const float *point = csb_v22_actor_packet_vertices(packet) +
            vertex * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
        int32_t x = (int32_t)lroundf((point[0] - origin_x) * 4096.0f);
        int32_t y = (int32_t)lroundf((point[1] - origin_y) * 4096.0f);
        int32_t z = (int32_t)lroundf((point[2] - origin_z) * 4096.0f);
        hash = hash_bytes(hash, &x, sizeof(x));
        hash = hash_bytes(hash, &y, sizeof(y));
        hash = hash_bytes(hash, &z, sizeof(z));
        hash = hash_bytes(hash, &point[3], 5u * sizeof(float));
    }
    return hash;
}

/* Keep one world-space position per expanded corner. The caller guarantees
 * correspondence through deformation_id; UVs and normals stay in the current
 * packet. Snapshots are written only after all passes have consumed them. */
static int save_deformation_positions(CSB_V22_GLState *state, int slot,
                                      const CSB_V22_GLActorDraw *actor, int keyed)
{
    const int count = actor->packet->vertex_count;
    const float *source = csb_v22_actor_packet_vertices(actor->packet);
    state->previous_deformation_id[slot] = 0;
    state->previous_deformation_count[slot] = 0;
    if (!keyed || !actor->deformation_id) return 1;
    const size_t needed = (size_t)count * 3u;
    if (needed > state->previous_position_capacity[slot]) {
        float *positions = realloc(state->previous_positions[slot],
                                   needed * sizeof(float));
        if (!positions) return 0;
        state->previous_positions[slot] = positions;
        state->previous_position_capacity[slot] = needed;
    }
    for (int i = 0; i < count; ++i)
        memcpy(state->previous_positions[slot] + (size_t)i * 3u,
               source + (size_t)i * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS,
               3u * sizeof(float));
    state->previous_deformation_id[slot] = actor->deformation_id;
    state->previous_deformation_count[slot] = count;
    return 1;
}

static int bind_deformation_positions(CSB_V22_GLState *state, int prior,
                                      const CSB_V22_GLActorDraw *actor)
{
    if (!state->history_valid || prior < 0 || !actor->actor_key ||
        !actor->deformation_id ||
        state->previous_deformation_id[prior] != actor->deformation_id ||
        state->previous_deformation_count[prior] != actor->packet->vertex_count ||
        !state->previous_positions[prior]) return 0;
    if (!state->previous_position_vbo) {
        glGenBuffers(1, &state->previous_position_vbo);
        if (!state->previous_position_vbo) return 0;
    }
    glBindBuffer(GL_ARRAY_BUFFER, state->previous_position_vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)actor->packet->vertex_count *
                 3u * sizeof(float)), state->previous_positions[prior], GL_DYNAMIC_DRAW);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), NULL);
    glEnableVertexAttribArray(3);
    glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
    return 1;
}

static int previous_actor_slot(const CSB_V22_GLState *state,
                               const CSB_V22_GLActorDraw *actor,
                               int current_slot, int keyed)
{
    int prior;
    if (!keyed) return current_slot;
    for (prior = 0; prior < CSB_V22_GL_MAX_ACTORS; ++prior)
        if (state->previous_actor_key[prior] == actor->actor_key)
            return prior;
    return -1;
}

static float halton(unsigned int index, unsigned int base)
{
    float result = 0.0f, fraction = 1.0f / base;
    while (index) {
        result += fraction * (index % base);
        index /= base;
        fraction /= base;
    }
    return result;
}

static int creature_focus_pixel(float q[3][3], int width, int height, float out[4])
{
    float x = (q[0][0]+q[1][0]+q[2][0])/3.0f;
    float y = (q[0][1]+q[1][1]+q[2][1])/3.0f;
    float z = (q[0][2]+q[1][2]+q[2][2])/3.0f;
    if (!isfinite(x) || !isfinite(y) || !isfinite(z) ||
        x <= 0 || x >= 1 || y <= 0 || y >= 1 || z <= 0 || z >= 1)
        return 0;
    float ux = (q[1][0]-q[0][0])*width, uy = (q[1][1]-q[0][1])*height;
    float vx = (q[2][0]-q[0][0])*width, vy = (q[2][1]-q[0][1])*height;
    float uz = q[1][2]-q[0][2], vz = q[2][2]-q[0][2];
    float det = ux*vy-uy*vx;
    if (!isfinite(det) || fabsf(det) <= 0.00001f) return 0;
    /* The depth buffer stores pixel-center samples. Select the
     * closest covered center around the centroid, then evaluate
     * the projected plane there. A sloping facet must not give
     * an occluder a wide depth tolerance. */
    float cx = x*width, cy = y*height;
    int left = (int)floorf(cx-0.5f), bottom_row = (int)floorf(cy-0.5f);
    float best = 2.0f;
    int found = 0;
    for (int j = 0; j < 4; ++j) {
        int px = left + (j&1), py = bottom_row + (j>>1);
        if (px < 0 || px >= width || py < 0 || py >= height) continue;
        float ox = px+0.5f-cx, oy = py+0.5f-cy;
        float distance = ox*ox+oy*oy;
        if (distance >= best) continue;
        /* Barycentric weights at this pixel test coverage and interpolate
         * depth in screen space, independent of the triangle winding. */
        float rx = px+0.5f-q[0][0]*width, ry = py+0.5f-q[0][1]*height;
        float a = (rx*vy-ry*vx)/det, b = (ux*ry-uy*rx)/det;
        if (a < 0 || b < 0 || a+b > 1) continue;
        float depth = q[0][2]+a*uz+b*vz;
        if (!isfinite(depth) || depth <= 0 || depth >= 1) continue;
        best = distance;
        found = 1;
        out[0] = (px+0.5f)/width;
        out[1] = (py+0.5f)/height;
        out[2] = depth;
        out[3] = 0.00003f;
    }
    return found;
}

/* The authored iris occupies one atlas cell on the Flying Eye. */
static int focus_triangle_matches(const float *v, float low, float high,
                                  int eye_slot, int eye)
{
    const int stride=CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
    if (eye) {
        float u=(v[3]+v[stride+3]+v[2*stride+3])/3.0f;
        float t=(v[4]+v[stride+4]+v[2*stride+4])/3.0f;
        if (!isfinite(u)||!isfinite(t)||u<0||u>=1||t<0||t>=1) return 0;
        if (eye_slot<0) return (int)(u*4)+1 == -eye_slot;
        return (int)(t*3)*4+(int)(u*4)+1 == eye_slot;
    }
    float y=(v[1]+v[stride+1]+v[2*stride+1])/3.0f;
    return y>=low && y<=high;
}

/* Project triangle interiors and check their depth on the GPU. An
 * occluded iris falls back to the same actor's upper-body samples. */
static int creature_focus_candidates(const CSB_V22_GLActorDraw *actors, int count,
                                     const float vp[16], const float jitter[2],
                                     const float *bottoms, const float *tops,
                                     int width, int height,
                                     float out[CSB_V22_FOCUS_CAPACITY][4])
{
    int written=0, subjects=0;
    for (int a=0;a<count;++a) if (actors[a].dof_subject) ++subjects;
    int budget=csb_v22_focus_samples_per_subject(subjects);
    for (int a=0;a<count;++a) {
        const CSB_V22_ActorPacket *packet=actors[a].packet;
        const float *vertices;
        if (!actors[a].dof_subject || !packet || packet->vertex_count<3 ||
            packet->vertex_count>CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES ||
            !(vertices=csb_v22_actor_packet_vertices(packet))) continue;
        float bottom=bottoms[a], top=tops[a];
        if (!isfinite(bottom)||!isfinite(top)||top<=bottom) continue;
        float low=bottom+(top-bottom)*0.65f, high=bottom+(top-bottom)*0.92f;
        int slot=actors[a].dof_eye_slot;
        int has_eye=((slot>=1 && slot<=12)||(slot>=-4 && slot<=-1)) && budget>=2;
        if (has_eye) {
            has_eye=0;
            for (int i=0;i+2<packet->vertex_count;i+=3) {
                const float *v=vertices+i*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                if (focus_triangle_matches(v,low,high,actors[a].dof_eye_slot,1)) {
                    has_eye=1; break;
                }
            }
        }
        for (int pass=has_eye ? 1 : 0;pass>=0;--pass) {
            int limit=has_eye ? (pass ? budget/2 : budget-budget/2) : budget;
            int eligible=0, ordinal=0, sample=0;
            for (int i=0;i+2<packet->vertex_count;i+=3) {
                const float *v=vertices+i*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                if (focus_triangle_matches(v,low,high,actors[a].dof_eye_slot,pass))
                    ++eligible;
            }
            int samples=eligible<limit ? eligible : limit;
            for (int i=0;i+2<packet->vertex_count && sample<samples;i+=3) {
                const float *v=vertices+i*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                if (!focus_triangle_matches(v,low,high,actors[a].dof_eye_slot,pass))
                    continue;
                if (ordinal++ != ((2*sample+1)*eligible)/(2*samples)) continue;
                ++sample;
                float q[3][3];
                int valid=1;
                for (int k=0;k<3;++k) {
                    const float *u=v+k*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
                    float w=vp[3]*u[0]+vp[7]*u[1]+vp[11]*u[2]+vp[15];
                    if (!isfinite(w)||w<=0.00001f) { valid=0; break; }
                    for (int c=0;c<3;++c)
                        q[k][c]=(vp[c]*u[0]+vp[4+c]*u[1]+vp[8+c]*u[2]+vp[12+c])/w;
                    q[k][0]=(q[k][0]+jitter[0])*0.5f+0.5f;
                    q[k][1]=(q[k][1]+jitter[1])*0.5f+0.5f;
                    q[k][2]=q[k][2]*0.5f+0.5f;
                }
                if (!valid) continue;
                if (written==CSB_V22_FOCUS_CAPACITY) return written;
                if (!creature_focus_pixel(q,width,height,out[written])) continue;
                out[written][3]=(pass ? -1.0f : 1.0f)*(float)(a+1);
                ++written;
            }
        }
    }
    return written;
}

/* Compact only exact duplicate attributes. An invalid map or allocation
 * failure leaves the ordinary expanded draw available. The map is owned
 * by the caller and may preserve UV seams and per-vertex normals. */
static int draw_indexed_actor(CSB_V22_GLState *state,
                              const CSB_V22_GLActorDraw *actor)
{
    const float *source = csb_v22_actor_packet_vertices(actor->packet);
    const int count = actor->packet->vertex_count, unique = actor->indexed_vertex_count;
    const size_t stride = CSB_V22_ACTOR_PACKET_VERTEX_FLOATS * sizeof(float);
    if (!actor->indices || !actor->representatives || unique < 1 ||
        unique >= count || count > UINT16_MAX) return 0;
    for (int i = 0; i < unique; ++i)
        if (actor->representatives[i] >= count) return 0;
    for (int i = 0; i < count; ++i) {
        unsigned int index = actor->indices[i];
        if (index >= (unsigned int)unique ||
            memcmp(source + i*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS,
                   source + actor->representatives[index]*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS,
                   stride) != 0) return 0;
    }
    if (!state->indexed_vertices) {
        state->indexed_vertices = malloc((size_t)CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES *
                                         stride);
        if (!state->indexed_vertices) return 0;
    }
    if (!state->index_buffer) {
        glGenBuffers(1, &state->index_buffer);
        if (!state->index_buffer) return 0;
    }
    for (int i = 0; i < unique; ++i)
        memcpy(state->indexed_vertices + i*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS,
               source + actor->representatives[i]*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS,
               stride);
    glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)((size_t)unique * stride),
                 state->indexed_vertices, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, state->index_buffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)((size_t)count * sizeof(uint16_t)),
                 actor->indices, GL_DYNAMIC_DRAW);
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_SHORT, NULL);
    return 1;
}

/* Blend the thin part of an actor over the finished scene. The first pass
 * sets its depth, owner and motion, so that only the nearest layer shows. */
static void draw_veil(CSB_V22_GLState *state, const CSB_V22_GLActorDraw *actor)
{
    const GLint opacity = glGetUniformLocation(state->scene_program, "veil_opacity");
    const int count = actor->packet->vertex_count - actor->veil_start;
    GLint src_rgb, dst_rgb, src_a, dst_a;
    glGetIntegerv(GL_BLEND_SRC_RGB, &src_rgb);
    glGetIntegerv(GL_BLEND_DST_RGB, &dst_rgb);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &src_a);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &dst_a);
    /* Without a hem the whole height is above the fade. */
    if (actor->veil_hem[1] > actor->veil_hem[0])
        glUniform2f(glGetUniformLocation(state->scene_program, "veil_hem"),
                    actor->veil_hem[0], actor->veil_hem[1]);
    else
        glUniform2f(glGetUniformLocation(state->scene_program, "veil_hem"), -2000.0f, -1000.0f);
    glColorMaski(0, GL_FALSE, GL_FALSE, GL_FALSE, GL_TRUE);
    glDrawArrays(GL_TRIANGLES, actor->veil_start, count);
    glColorMaski(0, GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glColorMaski(1, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glEnablei(GL_BLEND, 0);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthFunc(GL_EQUAL);
    glUniform1f(opacity, actor->veil_opacity);
    glDrawArrays(GL_TRIANGLES, actor->veil_start, count);
    glUniform1f(opacity, 0.0f);
    glDepthFunc(GL_LESS);
    glDisablei(GL_BLEND, 0);
    glBlendFuncSeparate((GLenum)src_rgb, (GLenum)dst_rgb, (GLenum)src_a, (GLenum)dst_a);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
}

/* A borrowed view keeps source-framed and wide packet storage distinct.
 * The renderer never copies a wide packet into the smaller source struct. */
typedef struct CSB_V22_Submission {
    const float *vertices;
    int vertex_count;
    const CSB_V22_DrawWall *walls;
    int wall_count, max_vertices, max_walls;
} CSB_V22_Submission;

/* Exact comparison also supports callers that edit a packet in place.
 * If the CPU copy cannot be allocated, upload without caching. */
static int scene_vertices_match(const CSB_V22_GLState *state,
                                const CSB_V22_Submission *packet)
{
    size_t bytes = (size_t)packet->vertex_count *
        CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float);
    return state->scene_vertex_bytes == bytes && state->scene_vertices &&
        !memcmp(state->scene_vertices, packet->vertices, bytes);
}

/* The carved stone shader needs to know where a stair step begins. The
 * length of the normal carries it: 2 at the lower or near edge, 3 at the
 * other one. Every other surface keeps a unit normal. */
static float *mark_stair_steps(const CSB_V22_Submission *packet)
{
    enum { N = CSB_V22_DRAW_VERTEX_FLOATS };
    float *copy = NULL;
    for (int i = 0; i + 6 <= packet->vertex_count; i += 6) {
        const float *a = packet->vertices + i * N, *c = a + 2 * N;
        const int riser = a[6] == 0.0f && a[1] == a[N + 1] && a[1] >= 0.0f &&
            c[1] - a[1] > 0.02f && c[1] - a[1] < 0.45f;
        const int tread = a[6] == 1.0f && a[1] > 0.02f && a[1] < 0.99f;
        if (!riser && !tread) continue;
        if (!copy) {
            const size_t bytes = (size_t)packet->vertex_count * N * sizeof(float);
            if (!(copy = (float *)malloc(bytes))) return NULL;
            memcpy(copy, packet->vertices, bytes);
        }
        for (int v = 0; v < 6; ++v) {
            float *out = copy + (i + v) * N;
            const float length = v == 2 || v == 4 || v == 5 ? 3.0f : 2.0f;
            for (int k = 5; k < 8; ++k) out[k] *= length;
        }
    }
    return copy;
}

static void upload_scene_vertices(CSB_V22_GLState *state,
                                  const CSB_V22_Submission *packet, int matches,
                                  uint64_t vertex_hash)
{
    size_t bytes = (size_t)packet->vertex_count *
        CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float);
    if (matches) return;
    glBindBuffer(GL_ARRAY_BUFFER, state->scene_vbo);
    float *steps = state->stone_maps ? mark_stair_steps(packet) : NULL;
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)bytes, steps ? steps : packet->vertices,
                 GL_STATIC_DRAW);
    free(steps);
    ++state->scene_uploads;
    if (state->scene_vertex_bytes != bytes || !state->scene_vertices) {
        float *copy = (float *)realloc(state->scene_vertices, bytes);
        if (!copy) {
            state->scene_vertex_bytes = 0;
            return;
        }
        state->scene_vertices = copy;
    }
    memcpy(state->scene_vertices, packet->vertices, bytes);
    state->scene_vertex_bytes = bytes;
    state->scene_vertex_hash = vertex_hash;
}

#include "csb_v22_front_frame.inc"

enum { FRAME_QUAD_LIMIT = 128 };
_Static_assert(sizeof(frame_track)/sizeof(*frame_track) <= FRAME_QUAD_LIMIT &&
               sizeof(frame_button)/sizeof(*frame_button) <= FRAME_QUAD_LIMIT &&
               sizeof(frame_jamb)/sizeof(*frame_jamb) <= FRAME_QUAD_LIMIT &&
               sizeof(frame_lintel)/sizeof(*frame_lintel) <= FRAME_QUAD_LIMIT &&
               sizeof(frame_d2jamb)/sizeof(*frame_d2jamb) <= FRAME_QUAD_LIMIT &&
               sizeof(frame_d2lintel)/sizeof(*frame_d2lintel) <= FRAME_QUAD_LIMIT &&
               sizeof(frame_d3jamb)/sizeof(*frame_d3jamb) <= FRAME_QUAD_LIMIT &&
               sizeof(frame_corner)/sizeof(*frame_corner) <= FRAME_QUAD_LIMIT,
               "Frame mesh exceeds the decal vertex budget");

/* The material of a door ornament, G441 to G452 (DUNVIEW.C F0111): gold on
 * G443, timber on G444, and iron on the hinges, windows, locks and handles.
 * G448 is black panels. The marks of G451 and G452 stay flat. */
static int door_fitting_mode(const CSB_V22_WallOrnamentWorld *world)
{
    const int graphic = world->source_graphic;
    if (world->zone_index != 2000 || graphic < 441 || graphic > 452)
        return 1;
    if (graphic > 450) return 10;
    return graphic == 443 ? 6 : graphic == 444 ? 8 : graphic == 448 ? 9 : 7;
}

/* ReDMCSB DUNVIEW.C F0095:2197-2209 loads the wall-set frame graphics.
 * F0124:7886-7893 selects C726/C727/C733, F0121:7328-7330 selects
 * C724/C725/C730 and F0118:6734-6735 draws C722/C723 without a top.
 * STARTUP2.C F0753:489-494,641-648 aliases the lateral G91/G92 tops
 * and G90 jambs. DUNVIEW.C F0122/F0123:7503,7671 and F0119/F0120:6998,7191
 * anchor each top independently. F0116/F0117:6453-6454,6589-6593 mirror
 * C719 and C721. Only D3R receives a lateral button.
 * Only wall set zero has frame models.
 * Retain the C696 anchor, native mask and independent F0110 button plane. */
static int front_frame_vertices(const CSB_V22_GLWallDecal *decal,
                                const CSB_V22_WallClippedOrnament *clip,
                                float *vertices)
{
    const CSB_V22_WallOrnamentWorld *w = decal->world;
    const unsigned short (*faces)[4];
    int count;
    const int zone = w->zone_index;
    const int mirror = zone == 727 || zone == 725 || zone == 723 ||
                       zone == 721 || zone == 719;
    if (w->source_slot != 14 || !clip || clip->count != 4) return 0;
    float width = decal->width, height = decal->height;
    /* DUNVIEW.C F0110:4159-4165,4181-4211 scales G453 for D2C,
     * D3C and D3R. Fit the same bezel and switch to each derived
     * rectangle while retaining its pre-scaled source texture. */
    if (w->source_graphic == 453 &&
        ((zone == 1953 && width == 8 && height == 9) ||
         (zone == 1952 && width == 5 && height == 6) ||
         ((zone == 1950 || zone == 1951) && width == 4 && height == 4))) {
        faces = frame_button;
        count = sizeof(frame_button)/sizeof(*frame_button);
        width = 8;
        height = 9;
    } else if (zone == 728 && w->source_graphic == 86 &&
               decal->width == 32 && decal->height == 123) {
        faces = frame_track;
        count = sizeof(frame_track)/sizeof(*frame_track);
    } else if ((zone == 726 || zone == 727) && w->source_graphic == 87 &&
        decal->width == 25 && decal->height == 94) {
        faces = frame_jamb;
        count = sizeof(frame_jamb)/sizeof(*frame_jamb);
    } else if (zone >= 732 && zone <= 734 && w->source_graphic == 91 &&
               decal->width == 102 && decal->height == 4) {
        faces = frame_lintel;
        count = sizeof(frame_lintel)/sizeof(*frame_lintel);
    } else if ((zone == 724 || zone == 725) && w->source_graphic == 88 &&
               decal->width == 18 && decal->height == 65) {
        faces = frame_d2jamb;
        count = sizeof(frame_d2jamb)/sizeof(*frame_d2jamb);
    } else if (zone >= 729 && zone <= 731 && w->source_graphic == 92 &&
               decal->width == 70 && decal->height == 3) {
        faces = frame_d2lintel;
        count = sizeof(frame_d2lintel)/sizeof(*frame_d2lintel);
    } else if ((zone == 722 || zone == 723) && w->source_graphic == 89 &&
               decal->width == 10 && decal->height == 42) {
        faces = frame_d3jamb;
        count = sizeof(frame_d3jamb)/sizeof(*frame_d3jamb);
    } else if (zone >= 718 && zone <= 721 && w->source_graphic == 90 &&
               decal->width == 16 && decal->height == 43) {
        faces = frame_corner;
        count = sizeof(frame_corner)/sizeof(*frame_corner);
    } else return 0;
    const float dx = w->position[1][0] - w->position[0][0];
    const float dy = w->position[3][1] - w->position[0][1];
    for (int face = 0; face < count; ++face) {
        static const int corners[6] = {0, 3, 2, 0, 2, 1};
        for (int i = 0; i < 6; ++i) {
            int k = corners[mirror ? 5-i : i];
            const float *point = frame_points[faces[face][k]];
            float u = point[0] / width, v = point[1] / height;
            if (mirror) u = 1.0f-u;
            float dz = point[2] * (1.0f/160.0f);
            float q = w->q[0] - CSB_V22_PROJECTION_B*dz;
            float scale = q / w->q[0];
            float *out = vertices + (6*face+i)*CSB_V22_DRAW_VERTEX_FLOATS;
            out[0] = (w->position[0][0] + dx*u)*scale;
            out[1] = CSB_V22_PROJECTION_EYE_Y +
                (w->position[0][1] + dy*v - CSB_V22_PROJECTION_EYE_Y)*scale;
            out[2] = w->position[0][2] + dz;
            out[3] = u*q; out[4] = v*q; out[5] = q;
            out[6] = out[7] = 0;
        }
    }
    return count*6;
}

/* Source-only installations use the same fixed G248 atlas slot. */
static const float native_grate[4] = {
    (CSB_V22_F31_GRATE_X + 0.5f)/CSB_V22_F31_ATLAS_WIDTH,
    (CSB_V22_F31_GRATE_Y + 0.5f)/CSB_V22_F31_ATLAS_HEIGHT,
    (CSB_V22_F31_GRATE_X + 95.5f)/CSB_V22_F31_ATLAS_WIDTH,
    (CSB_V22_F31_GRATE_Y + 87.5f)/CSB_V22_F31_ATLAS_HEIGHT
};

static const float native_damaged_grate[4] = {
    (CSB_V22_F31_DAMAGED_GRATE_X + 0.5f)/CSB_V22_F31_ATLAS_WIDTH,
    (CSB_V22_F31_DAMAGED_GRATE_Y + 0.5f)/CSB_V22_F31_ATLAS_HEIGHT,
    (CSB_V22_F31_DAMAGED_GRATE_X + 95.5f)/CSB_V22_F31_ATLAS_WIDTH,
    (CSB_V22_F31_DAMAGED_GRATE_Y + 87.5f)/CSB_V22_F31_ATLAS_HEIGHT
};

static const float native_timber[4] = {
    (CSB_V22_F31_TIMBER_X + 0.5f)/CSB_V22_F31_ATLAS_WIDTH,
    (CSB_V22_F31_TIMBER_Y + 0.5f)/CSB_V22_F31_ATLAS_HEIGHT,
    (CSB_V22_F31_TIMBER_X + 95.5f)/CSB_V22_F31_ATLAS_WIDTH,
    (CSB_V22_F31_TIMBER_Y + 87.5f)/CSB_V22_F31_ATLAS_HEIGHT
};

static const float native_riveted[4] = {
    (CSB_V22_F31_RIVETED_X + 0.5f)/CSB_V22_F31_ATLAS_WIDTH,
    (CSB_V22_F31_RIVETED_Y + 0.5f)/CSB_V22_F31_ATLAS_HEIGHT,
    (CSB_V22_F31_RIVETED_X + 95.5f)/CSB_V22_F31_ATLAS_WIDTH,
    (CSB_V22_F31_RIVETED_Y + 87.5f)/CSB_V22_F31_ATLAS_HEIGHT
};

static const float native_ra[4] = {
    (CSB_V22_F31_RA_X + 0.5f)/CSB_V22_F31_ATLAS_WIDTH,
    (CSB_V22_F31_RA_Y + 0.5f)/CSB_V22_F31_ATLAS_HEIGHT,
    (CSB_V22_F31_RA_X + 95.5f)/CSB_V22_F31_ATLAS_WIDTH,
    (CSB_V22_F31_RA_Y + 87.5f)/CSB_V22_F31_ATLAS_HEIGHT
};

/* ReDMCSB DUNVIEW.C F0096:2651-2658 and F0111:4247-4260 select
 * G248, G251, G254 and G257 by map set and door type. Only complete closed front
 * panels receive relief. The source plane alone casts the shadow. */
static void draw_door_relief(CSB_V22_GLState *state, const CSB_V22_Submission *packet)
{
    /* The carved dungeon draws the rays of a Ra door as light. */
    const int light = state->stone_maps != 0;
    const float *grate = state->shared_ready ? state->shared_rects[3] : native_grate;
    const float *timber = state->shared_ready ? state->shared_rects[5] : native_timber;
    const float *ra = state->shared_ready ? state->shared_rects[7] : native_ra;
    const float *riveted = state->shared_ready ? state->shared_rects[6] : native_riveted;
    for (int i = 0; i + 6 <= packet->vertex_count; i += 6) {
        const float *a = packet->vertices + i * CSB_V22_DRAW_VERTEX_FLOATS;
        const float *c = a + 2 * CSB_V22_DRAW_VERTEX_FLOATS;
        if (a[7] != 1.0f || a[2] != c[2] || c[0] <= a[0] ||
            c[1]-a[1] != 1.0f || a[2] >= 0.0f) continue;
        const float (*points)[3];
        const DoorReliefFace *faces;
        size_t count;
        const float *rect;
        /* F0111 can reflect a complete Ra panel on either axis.
         * Reflect relief positions and normals, keeping the original
         * texel coordinates and reversing winding for a single flip. */
        const int flip_x = a[3] > c[3], flip_y = a[4] > c[4];
        if (a[3] == ra[flip_x ? 2 : 0] && a[4] == ra[flip_y ? 3 : 1]) {
            if (light) continue;
            rect = ra;
            points = ra_points;
            faces = ra_faces;
            count = sizeof(ra_faces)/sizeof(*faces);
        } else if (a[3] == riveted[0] && a[4] == riveted[1]) {
            rect = riveted;
            points = riveted_points;
            faces = riveted_faces;
            count = sizeof(riveted_faces)/sizeof(*faces);
        } else if (a[3] == timber[0] && a[4] == timber[1]) {
            rect = timber;
            points = timber_points;
            faces = timber_faces;
            count = sizeof(timber_faces)/sizeof(*faces);
        } else {
            rect = grate;
            points = grate_points;
            faces = grate_faces;
            count = sizeof(grate_faces)/sizeof(*faces);
        }
        if ((rect != ra && (flip_x || flip_y)) ||
            a[3] != rect[flip_x ? 2 : 0] || a[4] != rect[flip_y ? 3 : 1] ||
            c[3] != rect[flip_x ? 0 : 2] || c[4] != rect[flip_y ? 1 : 3]) continue;
        const float w = CSB_V22_PROJECTION_A - CSB_V22_PROJECTION_B*a[2];
        for (size_t f = 0; f < count; ++f) {
            static const unsigned order[6] = {0,3,2,0,2,1};
            for (unsigned j = 0; j < 6; ++j) {
                const unsigned k = flip_x != flip_y ? 5-j : j;
                const float *p = points[faces[f].index[order[k]]];
                const float x = flip_x ? 1-p[0] : p[0];
                const float y = flip_y ? 1-p[1] : p[1];
                float *out = state->door_vertices + (6*f+j)*CSB_V22_DRAW_VERTEX_FLOATS;
                /* Project relief onto the same mask along the eye ray. */
                float scale = 1.0f - CSB_V22_PROJECTION_B*p[2]/w;
                out[0] = (a[0] + (c[0]-a[0])*x)*scale;
                out[1] = CSB_V22_PROJECTION_EYE_Y +
                    (a[1] + y - CSB_V22_PROJECTION_EYE_Y)*scale;
                out[2] = a[2]+p[2];
                out[3] = rect[0] + (rect[2]-rect[0])*p[0];
                out[4] = rect[1] + (rect[3]-rect[1])*p[1];
                memcpy(out+5, faces[f].normal, sizeof(faces[f].normal));
                if (flip_x) out[5] = -out[5];
                if (flip_y) out[6] = -out[6];
            }
        }
        glBufferData(GL_ARRAY_BUFFER, 6*count*CSB_V22_DRAW_VERTEX_FLOATS*sizeof(float),
                     state->door_vertices, GL_DYNAMIC_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(6*count));
    }
}

/* The rays of Ra doors in the carved dungeon, as light over the scene behind
 * them (F0111 with G257, and G439 for a broken door). */
static void draw_energy_doors(CSB_V22_GLState *state, const CSB_V22_Submission *packet)
{
    GLint src_rgb, dst_rgb, src_a, dst_a;
    int ready = 0;
    if (!state->stone_maps || !state->shared_ready) return;
    for (int i = 0; i + 6 <= packet->vertex_count; i += 6) {
        float u = 0, v = 0;
        int inside = 0;
        for (int k = 0; k < 6; ++k) {
            const float *a = packet->vertices + (i+k)*CSB_V22_DRAW_VERTEX_FLOATS;
            u += a[3]/6; v += a[4]/6;
        }
        for (int k = 7; k <= 10; k += 3) {
            const float *r = state->shared_rects[k];
            inside |= u > r[0] && u < r[2] && v > r[1] && v < r[3];
        }
        if (!inside) continue;
        if (!ready) {
            ready = 1;
            glGetIntegerv(GL_BLEND_SRC_RGB, &src_rgb);
            glGetIntegerv(GL_BLEND_DST_RGB, &dst_rgb);
            glGetIntegerv(GL_BLEND_SRC_ALPHA, &src_a);
            glGetIntegerv(GL_BLEND_DST_ALPHA, &dst_a);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, state->albedo);
            glEnable(GL_BLEND);
            glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
            glColorMaski(1, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
            glDepthMask(GL_FALSE);
            glUniform1i(glGetUniformLocation(state->scene_program, "field_mode"), 3);
            glBindVertexArray(state->scene_vao);
        }
        glDrawArrays(GL_TRIANGLES, i, 6);
    }
    if (!ready) return;
    glBindVertexArray(state->vao);
    glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
    glUniform1i(glGetUniformLocation(state->scene_program, "field_mode"), 0);
    glDepthMask(GL_TRUE);
    glColorMaski(1, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_BLEND);
    glBlendFuncSeparate((GLenum)src_rgb, (GLenum)dst_rgb, (GLenum)src_a, (GLenum)dst_a);
}

static int draw_internal(
    CSB_V22_GLRenderer *renderer, const CSB_V22_Submission *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *decals, int decal_count,
    const CSB_V22_GLWallDecal *wall_decals, int wall_decal_count,
    const CSB_V22_WallClippedOrnament *wall_clips,
    const CSB_V22_WideTeleporters *fields, const uint8_t *field_rgba,
    const uint8_t *flux_rgba, unsigned field_tick,
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride)
{
    CSB_V22_GLState *state;
    int row, i, actor_index;
    int actor_order[CSB_V22_GL_MAX_ACTORS];
    float actor_owner[CSB_V22_GL_MAX_ACTORS];
    float actor_contacts[CSB_V22_GL_MAX_ACTORS * 4];
    float actor_contact_weights[CSB_V22_GL_MAX_ACTORS];
    float actor_shadows[CSB_V22_GL_MAX_ACTORS * 4];
    float actor_shadow_bottoms[CSB_V22_GL_MAX_ACTORS];
    uint32_t actor_receiver_bits[CSB_V22_GL_MAX_ACTORS] = {0};
    uint32_t creature_shadow_bits = 0;
    uint32_t receiver_key_bits[CSB_V22_GL_MAX_ACTORS] = {0};
    uint32_t receiver_torch_masks[CSB_V22_GL_MAX_ACTORS][CSB_V22_TORCH_MASK_LIGHTS] = {{0}};
    CSB_V22_ShadowReceiverBounds receiver_bounds[CSB_V22_GL_MAX_ACTORS];
    float focus_bottoms[CSB_V22_GL_MAX_ACTORS], focus_tops[CSB_V22_GL_MAX_ACTORS];
    float torch_lights[CSB_V22_GL_MAX_ACTORS * 4];
    static const float still_lamp[3] = {0.26f, 0.78f, -0.10f}, still_key[3] = {0.0f, 0.5f, 0.0f};
    float stone_lamp[3], party_key[3];
    float torch_colors[CSB_V22_TORCH_MASK_LIGHTS * 3];
    uint32_t torch_actor_masks[CSB_V22_TORCH_MASK_LIGHTS] = {0};
    uint32_t torch_wall_masks[CSB_V22_TORCH_MASK_LIGHTS][CSB_V22_TORCH_MASK_WORDS];
    float wall_segments[CSB_V22_WIDE_MAX_WALLS * 4];
    float wall_heights[CSB_V22_WIDE_MAX_WALLS * 2];
    float wall_masks[CSB_V22_WIDE_MAX_WALLS * 4];
    CSB_V22_DrawWall selected_walls[CSB_V22_WIDE_MAX_WALLS];
    CSB_V22_WallUBO wall_block;
    uint32_t contact_tiles[CSB_V22_CONTACT_WORDS];
    float scene_eye[3] = {0.0f, 0.5f, 0.0f};
    int contact_count = 0;
    int shadow_count = 0;
    int torch_light_count = 0;
    int wall_count = 0;
    int keyed = actor_count > 0;
    uint64_t signature = UINT64_C(14695981039346656037);
    uint64_t vertex_hash;
    int vertices_match;
    float jitter[2] = {0.0f, 0.0f};
    int temporal_index = 0;
    int decal_failed = 0;
    GLfloat host_offset_factor, host_offset_units;
    GLboolean framebuffer_srgb;
    GLboolean host_scissor, host_blend, host_depth, host_cull;
    GLboolean host_polygon_offset;
    GLboolean host_rasterizer_discard;
    GLboolean host_color_mask[4], host_depth_mask;
    GLint host_depth_func, host_cull_face, host_front_face;
    GLdouble host_depth_range[2], host_clear_depth;
    GLint host_wall_binding;
    GLint64 host_wall_start, host_wall_size;
    GLint host_viewport[4], host_draw_fbo, host_read_fbo;
    GLfloat host_clear_color[4];
    CSB_V22_GLHostBindings host_bindings;
    GLint host_pack_alignment, host_unpack_alignment;
    GLint host_pack_row_length, host_pack_skip_rows, host_pack_skip_pixels;
    GLint host_unpack_row_length, host_unpack_skip_rows, host_unpack_skip_pixels;
    GLint host_pack_buffer, host_unpack_buffer;
    if (renderer && renderer->state)
        ((CSB_V22_GLState *)renderer->state)->hdr_frame_valid = 0;
    if (!renderer || !(state = (CSB_V22_GLState *)renderer->state) ||
        !packet || !packet->vertices || packet->vertex_count < 1 ||
        packet->vertex_count > packet->max_vertices || packet->wall_count < 0 ||
        packet->wall_count > packet->max_walls || (packet->wall_count && !packet->walls) ||
        !view_projection ||
        (state->hdr_output_headroom > 0.0f && !state->shared_output) ||
        (!state->shared_output && (!output_rgba ||
         output_stride < state->width * 4 ||
         output_size < (size_t)output_stride * state->height)) ||
        actor_count < 0 || actor_count > CSB_V22_GL_MAX_ACTORS ||
        (actor_count && !actors)) return 0;
    if (decal_count < 0 || decal_count > CSB_V22_GL_MAX_FLOOR_DECALS ||
        (decal_count && !decals)) return 0;
    for (int d = 0; d < decal_count; ++d) {
        const CSB_V22_GLFloorDecal *decal = &decals[d];
        if (!decal->world || !decal->rgba ||
            !csb_v22_actor_texture_size_valid(decal->width, decal->height) ||
            decal->rgba_size < (size_t)decal->width * decal->height * 4u) return 0;
        for (int v = 0; v < 4; ++v) {
            if (!isfinite(decal->world->q[v]) || decal->world->q[v] <= 0.000001f)
                return 0;
            for (int c = 0; c < 3; ++c)
                if (!isfinite(decal->world->position[v][c])) return 0;
            for (int c = 0; c < 2; ++c)
                if (!isfinite(decal->world->uv[v][c]) ||
                    decal->world->uv[v][c] < 0 || decal->world->uv[v][c] > 1)
                    return 0;
        }
    }
    if (wall_decal_count < 0 || wall_decal_count > CSB_V22_GL_MAX_WALL_DECALS ||
        (wall_decal_count && !wall_decals)) return 0;
    for (int d = 0; d < wall_decal_count; ++d) {
        const CSB_V22_GLWallDecal *decal = &wall_decals[d];
        if (!decal->world || !decal->rgba ||
            !csb_v22_actor_texture_size_valid(decal->width, decal->height) ||
            decal->rgba_size < (size_t)decal->width * decal->height * 4u) return 0;
        if (wall_clips) {
            const CSB_V22_WallClippedOrnament *clip = &wall_clips[d];
            if (clip->count < 3 || clip->count > CSB_V22_WALL_CLIP_MAX_VERTICES) return 0;
            for (int c = 0; c < 3; ++c)
                if (!isfinite(clip->normal[c]) ||
                    fabsf(clip->normal[c] - decal->world->normal[c]) > 0.00001f) return 0;
            for (int v = 0; v < clip->count; ++v) {
                const CSB_V22_WallClipVertex *vertex = &clip->vertex[v];
                if (!isfinite(vertex->q) || vertex->q <= 0.000001f) return 0;
                for (int c = 0; c < 3; ++c)
                    if (!isfinite(vertex->position[c])) return 0;
                for (int c = 0; c < 2; ++c)
                    if (!isfinite(vertex->uv[c]) || vertex->uv[c] < -0.00001f ||
                        vertex->uv[c] > 1.00001f) return 0;
            }
        }
        float norm = 0.0f;
        for (int c = 0; c < 3; ++c) {
            float n = decal->world->normal[c];
            if (!isfinite(n) || fabsf(n) > 1.001f) return 0;
            norm += n * n;
        }
        if (norm < 0.99f || norm > 1.01f) return 0;
        for (int v = 0; v < 4; ++v) {
            if (!isfinite(decal->world->q[v]) || decal->world->q[v] <= 0.000001f)
                return 0;
            for (int c = 0; c < 3; ++c)
                if (!isfinite(decal->world->position[v][c])) return 0;
            for (int c = 0; c < 2; ++c)
                if (!isfinite(decal->world->uv[v][c]) ||
                    decal->world->uv[v][c] < 0 || decal->world->uv[v][c] > 1)
                    return 0;
        }
    }
    if (fields) {
        if (fields->count < 0 || fields->count > CSB_V22_MAX_WIDE_TELEPORTERS ||
            (fields->count && !field_rgba)) return 0;
        for (int d=0; d<fields->count; ++d) {
            if ((fields->fields[d].fluxcage != 0 && fields->fields[d].fluxcage != 1) ||
                (fields->fields[d].fluxcage && !flux_rgba)) return 0;
            for (int v=0; v<4; ++v) for (int c=0; c<3; ++c)
                if (!isfinite(fields->fields[d].position[v][c])) return 0;
        }
    }
    /* The display pass writes top-down pixels into GL's bottom-up readback
     * order. Byte strides not expressible as a pixel row length use a
     * tightly packed staging buffer. */
    if ((output_stride & 3) && !state->readback) {
        state->readback = (uint8_t *)malloc((size_t)state->width * state->height * 4u);
        if (!state->readback) return 0;
    }
    for (i = 0; i < 16; ++i)
        if (!isfinite(view_projection[i])) return 0;
    /* Orthographic/custom callers retain the historical fallback eye.
     * Light positions remain in avatar-relative world space. */
    (void)csb_v22_projection_eye(view_projection, scene_eye);
    /* The party carries its light along on a step or a turn. */
    csb_v22_glide_carried(view_projection, still_lamp, stone_lamp);
    csb_v22_glide_carried(view_projection, still_key, party_key);
    for (i = 0; i < packet->vertex_count * CSB_V22_DRAW_VERTEX_FLOATS; ++i)
        if (!isfinite(packet->vertices[i])) return 0;
    for (actor_index = 0; actor_index < actor_count; ++actor_index) {
        const CSB_V22_GLActorDraw *actor = &actors[actor_index];
        if (!actor->packet || !actor->rgba || !isfinite(actor->metallic) ||
            actor->metallic < 0 || actor->metallic > 1 || actor->metallic_bands > 31u ||
            actor->metallic_bands == 16u ||
            (actor->chest_wood != 0 && actor->chest_wood != 1) ||
            (actor->sculpt_skin && (!actor->detail_rgba || !actor->texture_id ||
                !(actor->sculpt_light >= 0.0f && actor->sculpt_light <= 1.0f))) ||
            !(actor->veil_opacity >= 0.0f && actor->veil_opacity <= 1.0f) ||
            (actor->veil_opacity > 0.0f && (!actor->sculpt_skin || actor->veil_start < 0 ||
                actor->veil_start >= actor->packet->vertex_count)) ||
            actor->emissive_bands > 15u || !isfinite(actor->emissive_strength) ||
            actor->emissive_strength < 0 || actor->emissive_strength > 16 ||
            !isfinite(actor->emissive_core) || actor->emissive_core < 0 ||
            actor->emissive_core > 1 ||
            !isfinite(actor->torch_light_intensity) ||
            actor->torch_light_intensity < 0 || actor->torch_light_intensity > 4 ||
            (actor->detail_rgba && actor->detail_size < (size_t)actor->width * actor->height * 4u) ||
            !csb_v22_actor_texture_size_valid(actor->width, actor->height) ||
            actor->rgba_size < (size_t)actor->width * actor->height * 4u ||
            actor->packet->vertex_count < 1 ||
            actor->packet->vertex_count > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES ||
            !csb_v22_actor_packet_vertices(actor->packet))
            return 0;
        for (i = 0; i < 3; ++i)
            if (!isfinite(actor->torch_light_position[i]) ||
                !isfinite(actor->torch_light_color[i]) ||
                actor->torch_light_color[i] < 0 || actor->torch_light_color[i] > 1)
                return 0;
        /* Torch uniforms have a separate 16-entry budget. */
        if (actor->torch_light_intensity > 0 &&
            torch_light_count < CSB_V22_TORCH_MASK_LIGHTS) {
            memcpy(&torch_lights[torch_light_count * 4],
                   actor->torch_light_position, 3 * sizeof(float));
            torch_lights[torch_light_count * 4 + 3] = actor->torch_light_intensity;
            if (actor->torch_light_color[0] || actor->torch_light_color[1] ||
                actor->torch_light_color[2])
                memcpy(&torch_colors[torch_light_count * 3], actor->torch_light_color,
                       3 * sizeof(float));
            else {
                torch_colors[torch_light_count * 3] = 1.0f;
                torch_colors[torch_light_count * 3 + 1] = 0.36f;
                torch_colors[torch_light_count * 3 + 2] = 0.08f;
            }
            ++torch_light_count;
        }
        /* Validate once and collect the full receiver extent. Middle-height
         * shadow bounds alone would omit outstretched limbs. */
        const float *vertices=csb_v22_actor_packet_vertices(actor->packet);
        float bottom=vertices[1], top=vertices[1];
        CSB_V22_ShadowReceiverBounds rb={vertices[0],vertices[0],vertices[2],vertices[2]};
        for (int v=0;v<actor->packet->vertex_count;++v) {
            const float *p=vertices+v*CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;
            for (int c=0;c<CSB_V22_ACTOR_PACKET_VERTEX_FLOATS;++c)
                if (!isfinite(p[c])) return 0;
            if (state->depth_of_field_strength>0.0f && actor->dof_subject) {
                bottom=fminf(bottom,p[1]); top=fmaxf(top,p[1]);
            }
            if (actor->body_shadow_subject) {
                rb.min_x=fminf(rb.min_x,p[0]); rb.max_x=fmaxf(rb.max_x,p[0]);
                rb.min_z=fminf(rb.min_z,p[2]); rb.max_z=fmaxf(rb.max_z,p[2]);
            }
        }
        receiver_bounds[actor_index]=rb;
        if (state->depth_of_field_strength>0.0f && actor->dof_subject) {
            focus_bottoms[actor_index]=bottom;
            focus_tops[actor_index]=top;
        }
        /* Use the grounded portion of the mesh, so an extended weapon
         * or arm does not enlarge the shadow under the feet. */
        /* Reserve one slot per remaining actor. Only creature packets
         * can use a spare slot for a second grounded foot. */
        float *contact = &actor_contacts[contact_count * 4];
        int patches;
        if (actor->dof_subject && contact_count + actor_count - actor_index <
                CSB_V22_GL_MAX_ACTORS)
            patches = csb_v22_actor_contact_patches(actor->packet, contact);
        else
            patches = csb_v22_actor_contact_bounds(actor->packet, contact);
        if (patches) {
            /* The contact owner admits a small height band for animated
             * soles. Fade continuously as the lowest point lifts away. */
            const float *vertices = csb_v22_actor_packet_vertices(actor->packet);
            float bottom = vertices[1];
            for (int v = 1; v < actor->packet->vertex_count; ++v)
                bottom = fminf(bottom, vertices[v * CSB_V22_ACTOR_PACKET_VERTEX_FLOATS + 1]);
            float t = fminf(1.0f, fmaxf(0.0f, (bottom - 0.005f) / 0.075f));
            float weight = 1.0f - t*t*(3.0f - 2.0f*t);
            /* A thing on the floor covers its own contact. Let the soft
             * edge show around it. */
            if (actor->sculpt_skin && !actor->dof_subject) {
                contact[2] = 1.30f * contact[2] + 0.030f;
                contact[3] = 1.30f * contact[3] + 0.030f;
                weight *= 1.9f;
            }
            /* Clear glass lets most of the light through. */
            if (actor->veil_hem[0] == CSB_V22_GL_GLASS_HEM) weight *= 0.45f;
            for (int k = 0; k < patches; ++k)
                actor_contact_weights[contact_count++] = weight;
        }
        actor_order[actor_index] = actor_index;
        if (!actor->actor_key) keyed = 0;
    }
    /* The camera key also needs body bounds without local flames. */
    /* A burning spell or creature lights the dungeon around it, like a torch. */
    int volume_lights = 0, creature_lights = 0;
    for (i = 0; i < 2 * state->volume_count; ++i) {
        const CSB_V22_GLVolume *volume = &state->volumes[i % state->volume_count];
        /* Spells first. Creatures share what is left, and only those near
         * enough to be seen light anything. */
        const int creature = volume->kind <= CSB_V22_VOLUME_BREATH;
        if (creature != (i >= state->volume_count) || !(volume->light > 0.0f) ||
            (creature && (volume->foot[2] < -4.5f || creature_lights >= 6)) ||
            torch_light_count >= CSB_V22_TORCH_MASK_LIGHTS)
            continue;
        creature_lights += creature;
        float *light = &torch_lights[torch_light_count * 4];
        light[0] = volume->foot[0];
        light[1] = volume->foot[1] + 0.5f * volume->height;
        light[2] = volume->foot[2];
        if (volume->kind == CSB_V22_VOLUME_BREATH) {
            /* In the fire ahead of the jaws, and still in the square of the creature. */
            light[0] += 0.35f * volume->aim[0] * volume->height;
            light[1] = volume->foot[1] + (volume->mouth + 0.35f * volume->aim[1]) * volume->height;
        }
        light[3] = fminf(volume->light, 4.0f);
        /* Paler than the spell itself, or stone and moss lose their colors. */
        for (int c = 0; c < 3; ++c)
            torch_colors[torch_light_count * 3 + c] =
                creature || volume->kind == CSB_V22_VOLUME_FIRE ? volume->color[c]
                                                                : 0.4f + 0.6f * volume->color[c];
        ++torch_light_count;
        ++volume_lights;
    }
    if (torch_light_count || ((state->torch_actor_shadows || state->key_actor_shadows) && actor_count)) {
        if (state->torch_actor_shadows || state->key_actor_shadows) {
            for (i = 0; i < actor_count; ++i) {
                float bounds[5];
                if (!actors[i].recessed && actors[i].veil_hem[0] != CSB_V22_GL_GLASS_HEM &&
                    csb_v22_actor_shadow_bounds(actors[i].packet, bounds)) {
                    /* The proxy is as round as the object is long, which is
                     * wrong for a staff or a loaf. On the floor its contact is enough. */
                    if (actors[i].sculpt_skin && (bounds[3] < 0.12f ||
                            (!actors[i].dof_subject &&
                             bounds[3] - bounds[4] < 1.5f * bounds[2])))
                        continue;
                    /* Coincident proxies obscure the same part of a flame.
                     * Counting them twice would darken the penumbra. */
                    int j;
                    for (j = 0; j < shadow_count; ++j)
                        if (actor_shadow_bottoms[j] == bounds[4] &&
                            !memcmp(&actor_shadows[j * 4], bounds, 4 * sizeof(float)))
                            break;
                    if (j == shadow_count) {
                        memcpy(&actor_shadows[shadow_count * 4], bounds, 4 * sizeof(float));
                        actor_shadow_bottoms[shadow_count++] = bounds[4];
                    }
                    /* Only creatures have a known independent body owner.
                     * A held item or projectile must not become a creature
                     * receiver or cast a second shadow on its owner. */
                    if (actors[i].body_shadow_subject) {
                        actor_receiver_bits[i] = UINT32_C(1) << j;
                        creature_shadow_bits |= actor_receiver_bits[i];
                    }
                }
            }
        }
        if (packet->wall_count < 0 || packet->wall_count > packet->max_walls ||
            (packet->wall_count && !packet->walls)) return 0;
        for (i = 0; torch_light_count && i < packet->wall_count; ++i) {
            const CSB_V22_DrawWall *wall = &packet->walls[i];
            int nearby = 0, duplicate = 0;
            if (!isfinite(wall->x0) || !isfinite(wall->z0) ||
                !isfinite(wall->x1) || !isfinite(wall->z1) ||
                !isfinite(wall->bottom) || !isfinite(wall->top) ||
                wall->top < wall->bottom ||
                (wall->masked && (!isfinite(wall->u0) || !isfinite(wall->v0) ||
                 !isfinite(wall->u1) || !isfinite(wall->v1) ||
                 wall->u0 < 0 || wall->u0 > 1 || wall->u1 < 0 || wall->u1 > 1 ||
                 wall->v0 < 0 || wall->v0 > 1 || wall->v1 < 0 || wall->v1 > 1))) return 0;
            /* A wall outside every flame's influence cannot block a
             * contributing ray. Cull it before the per-pixel test. */
            float dx = wall->x1 - wall->x0, dz = wall->z1 - wall->z0;
            float length2 = dx*dx + dz*dz;
            for (int light = 0; light < torch_light_count; ++light) {
                const float *p = &torch_lights[light*4];
                float t = length2 > 0 ? ((p[0]-wall->x0)*dx +
                    (p[2]-wall->z0)*dz)/length2 : 0;
                t = fminf(1, fmaxf(0, t));
                float x = p[0] - (wall->x0 + t*dx);
                float z = p[2] - (wall->z0 + t*dz);
                float y = p[1] - fminf(wall->top, fmaxf(wall->bottom, p[1]));
                if (x*x + y*y + z*z <= 2.25f) { nearby = 1; break; }
            }
            if (!nearby) continue;
            for (int j = 0; j < wall_count; ++j) {
                const float *s = &wall_segments[j*4];
                const float *h = &wall_heights[j*2];
                const float *m = &wall_masks[j*4];
                int same_mask = wall->masked
                    ? (m[0] == wall->u0 && m[1] == wall->v0 &&
                       m[2] == wall->u1 && m[3] == wall->v1)
                    : m[0] < 0.0f;
                if (same_mask && h[0] == wall->bottom && h[1] == wall->top &&
                    ((s[0] == wall->x0 && s[1] == wall->z0 &&
                      s[2] == wall->x1 && s[3] == wall->z1) ||
                     (s[2] == wall->x0 && s[3] == wall->z0 &&
                      s[0] == wall->x1 && s[1] == wall->z1))) {
                    duplicate = 1; break;
                }
            }
            if (duplicate) continue;
            wall_segments[wall_count*4] = wall->x0;
            wall_segments[wall_count*4+1] = wall->z0;
            wall_segments[wall_count*4+2] = wall->x1;
            wall_segments[wall_count*4+3] = wall->z1;
            wall_heights[wall_count*2] = wall->bottom;
            wall_heights[wall_count*2+1] = wall->top;
            wall_masks[wall_count*4] = wall->masked ? wall->u0 : -1.0f;
            wall_masks[wall_count*4+1] = wall->masked ? wall->v0 : 0.0f;
            wall_masks[wall_count*4+2] = wall->masked ? wall->u1 : 0.0f;
            wall_masks[wall_count*4+3] = wall->masked ? wall->v1 : 0.0f;
            selected_walls[wall_count] = *wall;
            selected_walls[wall_count].masked = !!wall->masked;
            ++wall_count;
        }
    }
    if (!csb_v22_wall_ubo_pack(selected_walls, wall_count, &wall_block)) return 0;
    csb_v22_torch_wall_masks(wall_segments, wall_count, torch_lights,
                             torch_light_count, torch_wall_masks);
    if (shadow_count && state->torch_actor_shadows) {
        /* Direct and scattered torch light both fade to zero at 1.5
         * squares. A ray inside that sphere cannot meet a body farther
         * away horizontally than this range plus its widest penumbra
         * (1.65 times the radius). Allow 0.001 for rounding. */
        for (int light = 0; light < torch_light_count; ++light) {
            for (int j = 0; j < shadow_count; ++j) {
                const float *body = &actor_shadows[j * 4];
                float dx = torch_lights[light * 4] - body[0];
                float dz = torch_lights[light * 4 + 2] - body[1];
                float reach = 1.501f + 1.65f * body[2];
                if (dx * dx + dz * dz <= reach * reach)
                    torch_actor_masks[light] |= UINT32_C(1) << j;
            }
        }
    }
    /* The per-pixel shader uses the same conservative XZ rejection.
     * Restrict each creature's key and torch masks once per draw. */
    if (creature_shadow_bits) {
        for (int a=0;a<actor_count;++a) {
            if (!actor_receiver_bits[a]) continue;
            uint32_t bits=creature_shadow_bits & ~actor_receiver_bits[a];
            for (int j=0;j<shadow_count;++j) {
                uint32_t bit=UINT32_C(1)<<j;
                if (!(bits&bit)) continue;
                const float *proxy=actor_shadows+j*4;
                if (state->key_actor_shadows &&
                    csb_v22_shadow_may_reach_receiver(proxy,party_key,&receiver_bounds[a]))
                    receiver_key_bits[a]|=bit;
                for (int light=0;light<torch_light_count;++light)
                    if ((torch_actor_masks[light]&bit) &&
                        csb_v22_shadow_may_reach_receiver(proxy,torch_lights+light*4,
                                                         &receiver_bounds[a]))
                        receiver_torch_masks[a][light]|=bit;
            }
        }
    }
    if (!csb_v22_wall_contact_build(packet->walls, packet->wall_count,
                                     contact_tiles)) return 0;
    /* Source GROUP member identity is stable across a view-cell change:
     * ReDMCSB DEFS.H:396-405 keeps type/index when cell bits change.
     * Hash keyed draws in identity order so raster order can change
     * without swapping motion histories between similar creatures. */
    if (keyed)
        for (actor_index = 1; actor_index < actor_count; ++actor_index) {
            int current = actor_order[actor_index];
            int prior = actor_index;
            while (prior > 0 &&
                   actors[actor_order[prior - 1]].actor_key >
                       actors[current].actor_key) {
                actor_order[prior] = actor_order[prior - 1];
                --prior;
            }
            actor_order[prior] = current;
        }
    if (keyed)
        for (actor_index = 1; actor_index < actor_count; ++actor_index)
            if (actors[actor_order[actor_index - 1]].actor_key ==
                actors[actor_order[actor_index]].actor_key) return 0;
    /* Ranks follow stable keys across draw reordering. A changed set
     * already invalidates the history signature below. */
    for (i = 0; i < actor_count; ++i) actor_owner[actor_order[i]] = -(float)(i+1);
    /* Reuse the digest only after exact comparison with the uploaded bytes.
     * The temporal signature needs content identity even for mutable packets. */
    vertices_match = scene_vertices_match(state, packet);
    vertex_hash = vertices_match ? state->scene_vertex_hash :
        hash_bytes(UINT64_C(14695981039346656037), packet->vertices,
            (size_t)packet->vertex_count * CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float));
    if (state->temporal_aa) {
        signature = hash_bytes(signature, &packet->vertex_count,
                               sizeof(packet->vertex_count));
        signature = hash_bytes(signature, &vertex_hash, sizeof(vertex_hash));
        signature = hash_bytes(signature, &actor_count,
                               sizeof(actor_count));
        signature = hash_bytes(signature, &decal_count, sizeof(decal_count));
        /* Its light comes and goes at once. */
        signature = hash_bytes(signature, &volume_lights, sizeof(volume_lights));
        for (int d = 0; d < decal_count; ++d) {
            signature = hash_bytes(signature, decals[d].world, sizeof(*decals[d].world));
            signature = hash_bytes(signature, &decals[d].width, sizeof(decals[d].width));
            signature = hash_bytes(signature, &decals[d].height, sizeof(decals[d].height));
            signature = hash_bytes(signature, decals[d].rgba,
                (size_t)decals[d].width * decals[d].height * 4u);
        }
        if (fields && fields->count) {
            signature = hash_bytes(signature, &fields->count, sizeof(fields->count));
            signature = hash_bytes(signature, fields->fields,
                (size_t)fields->count * sizeof(fields->fields[0]));
            signature = hash_bytes(signature, field_rgba, CSB_V22_TELEPORTER_RGBA_BYTES);
            if (flux_rgba) signature = hash_bytes(signature, flux_rgba, CSB_V22_TELEPORTER_RGBA_BYTES);
        }
        signature = hash_bytes(signature, &wall_decal_count, sizeof(wall_decal_count));
        for (int d = 0; d < wall_decal_count; ++d) {
            if (wall_clips) {
                signature = hash_bytes(signature, &wall_clips[d].count, sizeof(wall_clips[d].count));
                signature = hash_bytes(signature, wall_clips[d].vertex,
                    (size_t)wall_clips[d].count * sizeof(wall_clips[d].vertex[0]));
            }
            signature = hash_bytes(signature, wall_decals[d].world, sizeof(*wall_decals[d].world));
            signature = hash_bytes(signature, &wall_decals[d].width, sizeof(wall_decals[d].width));
            signature = hash_bytes(signature, &wall_decals[d].height, sizeof(wall_decals[d].height));
            signature = hash_bytes(signature, wall_decals[d].rgba,
                (size_t)wall_decals[d].width * wall_decals[d].height * 4u);
        }
        if (torch_light_count) {
            signature = hash_bytes(signature, &wall_count, sizeof(wall_count));
            signature = hash_bytes(signature, wall_segments,
                                   (size_t)wall_count * 4u * sizeof(float));
            signature = hash_bytes(signature, wall_heights,
                                   (size_t)wall_count * 2u * sizeof(float));
            signature = hash_bytes(signature, wall_masks,
                                   (size_t)wall_count * 4u * sizeof(float));
        }
        for (actor_index = 0; actor_index < actor_count; ++actor_index) {
            const CSB_V22_GLActorDraw *actor =
                &actors[actor_order[actor_index]];
            signature = hash_bytes(signature, &actor->actor_key,
                                   sizeof(actor->actor_key));
            signature = hash_bytes(signature, &actor->packet->vertex_count,
                                   sizeof(actor->packet->vertex_count));
            signature = hash_bytes(signature, &actor->width,
                                   sizeof(actor->width));
            signature = hash_bytes(signature, &actor->height,
                                   sizeof(actor->height));
            signature = hash_bytes(signature, &actor->deformation_id,
                                   sizeof(actor->deformation_id));
            if (!actor->deformation_id || !keyed)
                signature = hash_actor_shape(signature, actor->packet);
            signature = hash_bytes(signature, &actor->metallic, sizeof(actor->metallic));
            signature = hash_bytes(signature, &actor->body_shadow_subject,
                                   sizeof(actor->body_shadow_subject));
            signature = hash_bytes(signature, &actor->metallic_bands,
                                   sizeof(actor->metallic_bands));
            signature = hash_bytes(signature, &actor->chest_wood,
                                   sizeof(actor->chest_wood));
            signature = hash_bytes(signature, &actor->sculpt_skin,
                                   sizeof(actor->sculpt_skin));
            signature = hash_bytes(signature, &actor->veil_opacity,
                                   sizeof(actor->veil_opacity));
            signature = hash_bytes(signature, &actor->sculpt_light,
                                   sizeof(actor->sculpt_light));
            signature = hash_bytes(signature, &actor->emissive_bands,
                                   sizeof(actor->emissive_bands));
            signature = hash_bytes(signature, &actor->emissive_core,
                                   sizeof(actor->emissive_core));
            /* A live torch can vary its brightness between frames. Keep
             * temporal history for that continuous change. Switching the
             * light on or off still invalidates history. */
            int torch_active = actor->torch_light_intensity > 0.0f;
            signature = hash_bytes(signature, &torch_active, sizeof(torch_active));
            if (torch_active)
                signature = hash_bytes(signature, actor->torch_light_color,
                                       sizeof(actor->torch_light_color));
            if (!torch_active)
                signature = hash_bytes(signature, &actor->emissive_strength,
                                       sizeof(actor->emissive_strength));
            signature = hash_bytes(signature, actor->torch_light_position,
                                   sizeof(actor->torch_light_position));
            signature = hash_bytes(signature, &actor->texture_id, sizeof(actor->texture_id));
            if (!actor->texture_id) {
                size_t bytes = (size_t)actor->width * actor->height * 4u;
                signature = hash_bytes(signature, actor->rgba, bytes);
                if (actor->detail_rgba)
                    signature = hash_bytes(signature, actor->detail_rgba, bytes);
            }
        }
        if (state->history_valid && signature != state->history_signature) {
            state->history_valid = 0;
            state->jitter_index = 0;
        }
        if (state->history_valid)
            for (actor_index = 0; actor_index < actor_count; ++actor_index) {
                int prior = previous_actor_slot(
                    state, &actors[actor_index], actor_index, keyed);
                float dx, dy, dz;
                if (prior < 0) {
                    state->history_valid = 0;
                    state->jitter_index = 0;
                    break;
                }
                /* Large lighting changes need a fresh resolve. Smooth
                 * flicker can retain history without restarting jitter. */
                if (actors[actor_index].torch_light_intensity > 0.0f) {
                    float light = actors[actor_index].torch_light_intensity;
                    float old = state->previous_torch_intensity[prior];
                    float emission = actors[actor_index].emissive_strength;
                    float old_emission = state->previous_torch_emission[prior];
                    if (light > old*1.3f || old > light*1.3f ||
                        emission > old_emission*1.3f ||
                        old_emission > emission*1.3f) {
                        state->history_valid = 0;
                        state->jitter_index = 0;
                        break;
                    }
                }
                dx = state->previous_actor_x[prior] -
                    csb_v22_actor_packet_vertices(actors[actor_index].packet)[0];
                dy = state->previous_actor_y[prior] -
                    csb_v22_actor_packet_vertices(actors[actor_index].packet)[1];
                dz = state->previous_actor_z[prior] -
                    csb_v22_actor_packet_vertices(actors[actor_index].packet)[2];
                if (dx * dx + dy * dy + dz * dz > 1.21f) {
                    state->history_valid = 0;
                    state->jitter_index = 0;
                    break;
                }
            }
        jitter[0] = 2.0f * (halton(state->jitter_index + 1u, 2u) - 0.5f) /
                    state->scene_width;
        jitter[1] = 2.0f * (halton(state->jitter_index + 1u, 3u) - 0.5f) /
                    state->scene_height;
    }
    host_scissor = glIsEnabled(GL_SCISSOR_TEST);
    host_blend = glIsEnabled(GL_BLEND);
    host_depth = glIsEnabled(GL_DEPTH_TEST);
    host_cull = glIsEnabled(GL_CULL_FACE);
    host_polygon_offset = glIsEnabled(GL_POLYGON_OFFSET_FILL);
    host_rasterizer_discard = glIsEnabled(GL_RASTERIZER_DISCARD);
    glGetBooleanv(GL_COLOR_WRITEMASK, host_color_mask);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &host_depth_mask);
    glGetFloatv(GL_POLYGON_OFFSET_FACTOR, &host_offset_factor);
    glGetFloatv(GL_POLYGON_OFFSET_UNITS, &host_offset_units);
    glGetIntegerv(GL_DEPTH_FUNC, &host_depth_func);
    glGetIntegerv(GL_CULL_FACE_MODE, &host_cull_face);
    glGetIntegerv(GL_FRONT_FACE, &host_front_face);
    glGetDoublev(GL_DEPTH_RANGE, host_depth_range);
    glGetDoublev(GL_DEPTH_CLEAR_VALUE, &host_clear_depth);
    glGetIntegerv(GL_VIEWPORT, host_viewport);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &host_draw_fbo);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &host_read_fbo);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, host_clear_color);
    capture_host_bindings(&host_bindings);
    /* Host sampler objects override the filtering and comparison state of
     * our textures. Use the textures' own parameters for every scene and
     * display pass, then restore the caller's samplers on every exit. */
    for (int unit = 0; unit < CSB_V22_HOST_TEXTURE_UNITS; ++unit)
        glBindSampler((GLuint)unit, 0);
    glGetIntegeri_v(GL_UNIFORM_BUFFER_BINDING, 0, &host_wall_binding);
    glGetInteger64i_v(GL_UNIFORM_BUFFER_START, 0, &host_wall_start);
    glGetInteger64i_v(GL_UNIFORM_BUFFER_SIZE, 0, &host_wall_size);
    glGetIntegerv(GL_PACK_ALIGNMENT, &host_pack_alignment);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &host_unpack_alignment);
    glGetIntegerv(GL_PACK_ROW_LENGTH, &host_pack_row_length);
    glGetIntegerv(GL_PACK_SKIP_ROWS, &host_pack_skip_rows);
    glGetIntegerv(GL_PACK_SKIP_PIXELS, &host_pack_skip_pixels);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &host_unpack_row_length);
    glGetIntegerv(GL_UNPACK_SKIP_ROWS, &host_unpack_skip_rows);
    glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &host_unpack_skip_pixels);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &host_pack_buffer);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &host_unpack_buffer);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_RASTERIZER_DISCARD);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glDepthRange(0.0, 1.0);
    glBindVertexArray(state->vao);
    glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
    upload_scene_vertices(state, packet, vertices_match, vertex_hash);
    glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
    const int reproject = state->temporal_aa && state->history_valid;
    /* At native resolution the first temporal pass just copies RGB
     * between matching RGBA16F targets. Draw directly into history.
     * Preserve linear sampling at reduced scales, including its rounding. */
    const int seed_history = state->temporal_aa && !reproject &&
                             state->hdr_filter == GL_NEAREST;
    if (state->temporal_aa) temporal_index = state->history_index ^ 1;
    /* The optional mirrored scene is drawn first. The normal pass then
     * samples its HDR color only on the chosen horizontal plane. */
    for (int planar_pass = state->planar_strength > 0.0f ? 1 : 0;
         planar_pass >= 0; --planar_pass) {
    float mirrored_projection[16];
    const float *pass_projection = view_projection;
    if (planar_pass) {
        memcpy(mirrored_projection, view_projection, sizeof(mirrored_projection));
        for (int row = 0; row < 4; ++row) {
            mirrored_projection[4+row] = -view_projection[4+row];
            mirrored_projection[12+row] = view_projection[12+row] +
                2.0f*state->planar_height*view_projection[4+row];
        }
        pass_projection = mirrored_projection;
    }
    glViewport(0, 0, planar_pass ? (state->width+1)/2 : state->scene_width,
                     planar_pass ? (state->height+1)/2 : state->scene_height);
    glBindFramebuffer(GL_FRAMEBUFFER, planar_pass ? state->planar_fbo : state->hdr_fbo);
    if (!planar_pass) {
        /* Both the direct seed and the regular scene store ownership in alpha. */
        static const GLenum targets[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
        GLuint color = seed_history
                     ? state->temporal_color[temporal_index] : state->hdr_color;
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, color, 0);
        /* Velocity blur and temporal reprojection both require history. */
        glDrawBuffers(reproject ? 2 : 1, targets);
    }
    /* Last frame's scene depth is already the exact history texture.
     * Alternate the two matching depth attachments before clearing the
     * main pass. A fresh sequence can reuse the current attachment. */
    if (!planar_pass && reproject) {
        GLuint previous_depth = state->hdr_depth;
        state->hdr_depth = state->history_depth;
        state->history_depth = previous_depth;
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                               GL_TEXTURE_2D, state->hdr_depth, 0);
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glFrontFace(planar_pass ? GL_CW : GL_CCW);
    glClearColor(state->background_rgb[0], state->background_rgb[1],
                 state->background_rgb[2], 1.0f);
    /* The host may use reversed depth or a non-default clear value.
     * This pass uses GL_LESS and must start at the far depth. */
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!planar_pass && reproject) {
        const GLfloat invalid_motion[4] = {0.0f, 0.0f, 1.0f, 0.0f};
        glClearBufferfv(GL_COLOR, 1, invalid_motion);
    }
    /* Uniforms belong to each linked program. Set up the general program
     * for subsequent actors and decals, then the structural variant. */
    /* With no local flames, the structural shader can omit all torch
     * visibility and scattering paths. Key-light shadows remain active. */
    GLuint structure_program = !torch_light_count && state->no_torch_structure_program
                             ? state->no_torch_structure_program : state->structure_program;
    for (int variant = 0; variant < (structure_program ? 2 : 1); ++variant) {
    GLuint program = variant ? structure_program : state->scene_program;
    glUseProgram(program);
    glUniform1ui(glGetUniformLocation(program, "receiver_shadow_bit"), 0);
    glUniform1ui(glGetUniformLocation(program, "receiver_key_bits"), 0);
    glUniform1i(glGetUniformLocation(program, "rock_surface"), 0);
    glUniform1i(glGetUniformLocation(program, "chest_wood"), 0);
    glUniform1i(glGetUniformLocation(program, "sculpt_skin"), 0);
    glActiveTexture(GL_TEXTURE9);
    glBindTexture(GL_TEXTURE_2D, planar_pass ? 0 : state->planar_color);
    glUniform1i(glGetUniformLocation(program, "planar_map"), 9);
    glUniform1i(glGetUniformLocation(program, "planar_pass"), planar_pass);
    glUniform1f(glGetUniformLocation(program, "planar_height"), state->planar_height);
    glUniform1f(glGetUniformLocation(program, "planar_strength"), state->planar_strength);
    glUniform1f(glGetUniformLocation(program, "planar_ripple_amplitude"),
                state->planar_ripple_amplitude);
    glUniform1f(glGetUniformLocation(program, "planar_ripple_phase"),
                state->planar_ripple_phase);
    glUniform3fv(glGetUniformLocation(program, "scene_eye"), 1, scene_eye);
    glUniform3fv(glGetUniformLocation(program, "stone_lamp"), 1, stone_lamp);
    glUniform3fv(glGetUniformLocation(program, "party_key"), 1, party_key);
    /* Match the source raster's fixed camera independently of the current
     * view. The scene extent preserves the original 224:136 aperture. */
    float horizontal_projection[16];
    if (csb_v22_source_projection(state->scene_width, state->scene_height,
                                  horizontal_projection))
        glUniformMatrix4fv(glGetUniformLocation(program, "horizontal_projection"),
                           1, GL_FALSE, horizontal_projection);
    glUniform1i(glGetUniformLocation(program, "horizontal_source_flip"),
                state->horizontal_source_flip);
    glUniform1i(glGetUniformLocation(program, "stone_room_count"),
                state->stone_maps ? state->stone_room_count : 0);
    if (state->stone_maps && state->stone_room_count)
        glUniform4fv(glGetUniformLocation(program, "stone_rooms"),
                     state->stone_room_count, &state->stone_rooms[0][0]);
    glUniform1i(glGetUniformLocation(program, "stone_fitting_count"),
                state->stone_maps ? state->stone_fitting_count : 0);
    if (state->stone_maps && state->stone_fitting_count) {
        glUniform4fv(glGetUniformLocation(program, "stone_fittings"),
                     state->stone_fitting_count, &state->stone_fittings[0][0][0]);
        glUniform4fv(glGetUniformLocation(program, "stone_fitting_box"),
                     state->stone_fitting_count, &state->stone_fittings[1][0][0]);
    }
    glUniform1i(glGetUniformLocation(program, "door_window_count"), state->door_window_count);
    if (state->door_window_count)
        glUniform4fv(glGetUniformLocation(program, "door_windows"),
                     2 * state->door_window_count, &state->door_windows[0][0]);
    glUniform3f(glGetUniformLocation(program, "horizontal_map_pose"),
                (float)state->horizontal_map_x, (float)state->horizontal_map_y,
                (float)state->horizontal_map_direction);
    glUniform2f(glGetUniformLocation(program, "scene_extent"),
                (float)state->scene_width, (float)state->scene_height);
    glUniform3fv(glGetUniformLocation(program, "ceiling_source_mean"),
                 1, state->ceiling_source_mean);
    glUniform3fv(glGetUniformLocation(program, "floor_source_mean"),
                 1, state->floor_source_mean);
    /* Atlas layout is shared with the F31 decoder. Texel-center bounds
     * prevent filtering into the adjacent atlas entries. */
    const float atlas_w = CSB_V22_F31_ATLAS_WIDTH;
    const float atlas_h = CSB_V22_F31_ATLAS_HEIGHT;
    glUniform4f(glGetUniformLocation(program, "floor_source_rect"),
        (CSB_V22_F31_FLOOR_X + 0.5f)/atlas_w,
        (CSB_V22_F31_HORIZONTAL_Y + 0.5f)/atlas_h,
        (CSB_V22_F31_FLOOR_X + CSB_V22_F31_HORIZONTAL_WIDTH - 0.5f)/atlas_w,
        (CSB_V22_F31_HORIZONTAL_Y + CSB_V22_F31_FLOOR_HEIGHT - 0.5f)/atlas_h);
    glUniform4f(glGetUniformLocation(program, "ceiling_source_rect"),
        (CSB_V22_F31_CEILING_X + 0.5f)/atlas_w,
        (CSB_V22_F31_HORIZONTAL_Y + 0.5f)/atlas_h,
        (CSB_V22_F31_CEILING_X + CSB_V22_F31_HORIZONTAL_WIDTH - 0.5f)/atlas_w,
        (CSB_V22_F31_HORIZONTAL_Y + CSB_V22_F31_CEILING_HEIGHT - 0.5f)/atlas_h);


    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, state->albedo);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, state->detail);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, state->environment);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, state->irradiance);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, state->brdf_lut);
    for (int channel = 0; channel < 3; ++channel) {
        glActiveTexture(GL_TEXTURE5 + channel);
        glBindTexture(GL_TEXTURE_2D_ARRAY, state->shared_maps[channel]);
    }
    /* Actor draws replace texture unit zero. Keep the source door mask
     * bound separately for shadow rays reaching either actors or scenery. */
    glActiveTexture(GL_TEXTURE8);
    glBindTexture(GL_TEXTURE_2D, state->albedo);
    glUniform1i(glGetUniformLocation(program, "shadow_atlas"), 8);
    glUniform1i(glGetUniformLocation(program, "albedo_atlas"), 0);
    glUniform1i(glGetUniformLocation(program, "detail_atlas"), 1);
    glUniform1i(glGetUniformLocation(program, "environment_map"), 2);
    glUniform1i(glGetUniformLocation(program,
                                    "diffuse_irradiance"), 3);
    glUniform1i(glGetUniformLocation(program, "brdf_lut"), 4);
    glUniform1i(glGetUniformLocation(program, "shared_color"), 5);
    glUniform1i(glGetUniformLocation(program, "shared_normal"), 6);
    glUniform1i(glGetUniformLocation(program, "shared_orm"), 7);
    if (state->stone_maps) {
        glActiveTexture(GL_TEXTURE10);
        glBindTexture(GL_TEXTURE_2D_ARRAY, state->stone_maps);
        glUniform1i(glGetUniformLocation(program, "stoneMaps"), 10);
    }
    glUniform1i(glGetUniformLocation(program, "shared_enabled"),
                state->shared_ready);
    glUniform1f(glGetUniformLocation(program, "shared_anisotropy"),
                state->shared_anisotropy);
    glUniform1i(glGetUniformLocation(program, "decal_mode"), 0);
    glUniform1i(glGetUniformLocation(program, "source_mask"), 1);
    glUniform1i(glGetUniformLocation(program, "floor_normal_filter"),
                state->floor_normal_filter);
    glUniform1i(glGetUniformLocation(program, "ceiling_normal_filter"),
                state->ceiling_normal_filter);
    glUniform1i(glGetUniformLocation(program, "actor_detail_mips"), 0);
    glUniform1f(glGetUniformLocation(program, "material_metallic"), 0);
    glUniform1i(glGetUniformLocation(program, "metallic_bands"), 0);
    glUniform1i(glGetUniformLocation(program, "emissive_bands"), 0);
    glUniform1f(glGetUniformLocation(program, "emissive_strength"), 0);
    glUniform1f(glGetUniformLocation(program, "emissive_core"), 0);
    glUniform1f(glGetUniformLocation(program, "torch_shadow_radius"),
                state->torch_shadow_radius);
    glUniform1f(glGetUniformLocation(program, "torch_floor_bounce"),
                state->torch_floor_bounce);
    glUniform1f(glGetUniformLocation(program, "torch_specular_radius"),
                state->torch_specular_radius);
    glUniform1f(glGetUniformLocation(program, "rough_diffuse_strength"),
                state->rough_diffuse_strength);
    glUniform1f(glGetUniformLocation(program, "specular_occlusion_strength"),
                state->specular_occlusion_strength);
    glUniform1f(glGetUniformLocation(program, "wall_vertical_contact_strength"),
                state->wall_vertical_contact_strength);
    glUniform1i(glGetUniformLocation(program, "torch_light_count"),
                torch_light_count);
    if (torch_light_count)
        glUniform4fv(glGetUniformLocation(program, "torch_lights"),
                     torch_light_count, torch_lights);
    if (torch_light_count)
        glUniform3fv(glGetUniformLocation(program, "torch_colors"),
                     torch_light_count, torch_colors);
    if (torch_light_count)
        glUniform4uiv(glGetUniformLocation(program, "torch_wall_masks"),
                      torch_light_count * 3, &torch_wall_masks[0][0]);
    if (shadow_count)
        glUniform4uiv(glGetUniformLocation(program, "torch_actor_masks"),
                      (torch_light_count + 3) / 4, torch_actor_masks);
    glUniform1i(glGetUniformLocation(program, "wall_count"),
                wall_count);
    glUniform4uiv(glGetUniformLocation(program, "contact_tiles"),
                  6, contact_tiles);

    {
        /* Source-framed draws retain their original selection and order.
         * Upload the same walls using the bounded packed std140 layout. */
        glBindBuffer(GL_UNIFORM_BUFFER, state->wall_ubo);
        glBindBufferBase(GL_UNIFORM_BUFFER, 0, state->wall_ubo);
        glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(wall_block), &wall_block);
    }
    if (state->shared_ready)
        glUniform4fv(glGetUniformLocation(program, "shared_rects"),
                     11, &state->shared_rects[0][0]);
    else {
        /* F31 G097 occupies 160 × 111 at (1,100) in the source atlas. */
        glUniform4f(glGetUniformLocation(program, "shared_rects[2]"),
                    1.5f/atlas_w,100.5f/atlas_h,160.5f/atlas_w,210.5f/atlas_h);
        glUniform4fv(glGetUniformLocation(program, "shared_rects[3]"),
                     1, native_grate);
        glUniform4fv(glGetUniformLocation(program, "shared_rects[4]"),
                     1, native_damaged_grate);
        glUniform4fv(glGetUniformLocation(program, "shared_rects[5]"),
                     1, native_timber);
        glUniform4fv(glGetUniformLocation(program, "shared_rects[6]"),
                     1, native_riveted);
        glUniform4fv(glGetUniformLocation(program, "shared_rects[7]"),
                     1, native_ra);
        const float y0=(CSB_V22_F31_DAMAGED_Y+0.5f)/CSB_V22_F31_ATLAS_HEIGHT;
        const float y1=(CSB_V22_F31_DAMAGED_Y+87.5f)/CSB_V22_F31_ATLAS_HEIGHT;
        const float damaged[3][4] = {
            {native_timber[0], y0, native_timber[2], y1},
            {native_riveted[0], y0, native_riveted[2], y1},
            {native_ra[0], y0, native_ra[2], y1}
        };
        glUniform4fv(glGetUniformLocation(program, "shared_rects[8]"),
                     3, &damaged[0][0]);
    }
    glUniform1f(glGetUniformLocation(program,
                                    "atmosphere_density"),
                state->atmosphere_density);
    glUniform1f(glGetUniformLocation(program, "volumetric_scattering"),
                state->volumetric_scattering);
    glUniform1f(glGetUniformLocation(program, "environment_turn"),
                (float)state->environment_quarter_turn * 0.25f);
    glUniform1f(glGetUniformLocation(program, "source_specular_light"),
                state->source_specular_light);
    glUniform1f(glGetUniformLocation(program, "source_fog_light"),
                state->source_fog_light);
    glUniform1i(glGetUniformLocation(program, "hdr_lighting"),
                state->hdr_lighting);
    glUniform1f(glGetUniformLocation(program,
                                    "reflection_blur"),
                state->reflection_blur);
    glUniform1f(glGetUniformLocation(program,
                                    "diffuse_ibl_strength"),
                state->diffuse_ibl_strength);
    glUniform1f(glGetUniformLocation(program,
                                    "integrated_reflection"),
                state->integrated_reflection);
    glUniform1i(glGetUniformLocation(program,
                                    "actor_contact_count"), contact_count);
    glUniform1i(glGetUniformLocation(program,
                                    "actor_shadow_count"), shadow_count);
    glUniform1i(glGetUniformLocation(program,
                                    "key_actor_shadows"), state->key_actor_shadows);
    if (shadow_count) {
        glUniform4fv(glGetUniformLocation(program,
                                         "actor_shadows"), shadow_count, actor_shadows);
        glUniform1fv(glGetUniformLocation(program,
                                         "actor_shadow_bottoms"), shadow_count, actor_shadow_bottoms);
    }
    glUniform1f(glGetUniformLocation(program, "actor_contact_strength"),
                state->actor_contact_strength);
    if (contact_count) {
        glUniform4fv(glGetUniformLocation(program,
                                         "actor_contacts"), contact_count,
                     actor_contacts);
        glUniform1fv(glGetUniformLocation(program,
                                         "actor_contact_weights"), contact_count,
                     actor_contact_weights);
    }
    glUniformMatrix4fv(glGetUniformLocation(program,
                                            "view_projection"),
                       1, GL_FALSE, pass_projection);
    glUniform2fv(glGetUniformLocation(program, "jitter_ndc"),
                 1, jitter);
    glUniformMatrix4fv(glGetUniformLocation(program,
                                            "previous_view_projection"),
                       1, GL_FALSE, state->history_valid
                           ? state->previous_view_projection : view_projection);
    glUniform2fv(glGetUniformLocation(program,
                                      "previous_jitter"), 1,
                 state->history_valid ? state->previous_jitter : jitter);
    glUniform1i(glGetUniformLocation(program, "deformation_motion"), 0);
    glUniform4f(glGetUniformLocation(program,
                                    "previous_offset_owner"), 0.0f, 0.0f, 0.0f, 1.0f);
    }
    glBindVertexArray(state->scene_vao);
    glDrawArrays(GL_TRIANGLES, 0, packet->vertex_count);
    if (state->structure_program) glUseProgram(state->scene_program);
    glBindVertexArray(state->vao);
    glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
    draw_door_relief(state, packet);
    /* Reflect the same source decals as the primary scene. The planar
     * shader clips geometry at the water plane; the reflected depth buffer
     * keeps decals behind intervening walls and door panels. A small depth
     * offset resolves coplanarity. q preserves the F0635 bitmap mapping. */
    if (decal_count || wall_decal_count) {
        static const int corners[6] = {0, 3, 2, 0, 2, 1};
        glUniform1i(glGetUniformLocation(state->scene_program, "decal_mode"), 1);
        glUniform1i(glGetUniformLocation(state->scene_program, "shared_enabled"), 0);
        glUniform1i(glGetUniformLocation(state->scene_program, "source_mask"), 0);
        glUniform1i(glGetUniformLocation(state->scene_program, "actor_detail_mips"), 0);
        glUniform1f(glGetUniformLocation(state->scene_program, "material_metallic"), 0);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-1.0f, -1.0f);
        for (int d = 0; d < decal_count + wall_decal_count; ++d) {
            const float (*position)[3], (*uv)[2], *q, *normal;
            static const float floor_normal[3] = {0, 1, 0};
            CSB_V22_GLActorDraw image = {0};
            GLuint detail, texture;
            float vertices[FRAME_QUAD_LIMIT * 6 * CSB_V22_DRAW_VERTEX_FLOATS];
            int vertex_count = 6, frame_vertices = 0, masonry = 0;
            const CSB_V22_WallClippedOrnament *clip = NULL;
            const int wear = d >= decal_count && state->stone_maps &&
                door_fitting_mode(wall_decals[d - decal_count].world) == 10;
            const int cut = wear || (d >= decal_count && state->stone_maps &&
                wall_decals[d - decal_count].world->source_graphic == CSB_V22_WALL_CUT_TEXT);
            if (d < decal_count) {
                const CSB_V22_GLFloorDecal *decal = &decals[d];
                position = decal->world->position; uv = decal->world->uv;
                q = decal->world->q; normal = floor_normal;
                image.rgba = decal->rgba; image.rgba_size = decal->rgba_size;
                image.width = decal->width; image.height = decal->height;
            } else {
                const CSB_V22_GLWallDecal *decal = &wall_decals[d - decal_count];
                position = decal->world->position; uv = decal->world->uv;
                q = decal->world->q; normal = decal->world->normal;
                if (wall_clips) {
                    clip = &wall_clips[d - decal_count];
                    vertex_count = (clip->count - 2) * 3;
                    frame_vertices = front_frame_vertices(decal, clip, vertices);
                    masonry = frame_vertices && decal->world->source_graphic != 453;
                }
                image.rgba = decal->rgba; image.rgba_size = decal->rgba_size;
                image.width = decal->width; image.height = decal->height;
            }
            glUniform1i(glGetUniformLocation(state->scene_program, "decal_mode"),
                        wear ? 10 : cut ? 5 : frame_vertices ? (d >= decal_count &&
                            wall_decals[d-decal_count].world->source_graphic == 86 &&
                            wall_decals[d-decal_count].world->zone_index == 728 ? 3 :
                            masonry ? 2 : 4) :
                        d >= decal_count && state->stone_maps ?
                            door_fitting_mode(wall_decals[d - decal_count].world) : 1);
            glUniform1i(glGetUniformLocation(state->scene_program, "shared_enabled"),
                        masonry && state->shared_ready);
            glUniform1f(glGetUniformLocation(state->scene_program, "material_metallic"),
                        state->stone_maps && frame_vertices && !masonry ? 0.35f : 0.0f);
            glUniform3fv(glGetUniformLocation(state->scene_program, "decal_normal"), 1, normal);
            glUniform1i(glGetUniformLocation(state->scene_program, "actor_detail_mips"),
                        image.width > 160);
            /* Japanese letters stand on a plate, not on the wall itself. */
            glPolygonOffset(cut ? -2.0f : -1.0f, cut ? -2.0f : -1.0f);
            glActiveTexture(GL_TEXTURE0);
            texture = actor_texture_for_draw(state, &image,
                                             cut ? CSB_V22_SOFT_NONE : CSB_V22_SOFT_CUTOUT,
                                             &detail);
            if (!texture) { decal_failed = 1; break; }
            glBindTexture(GL_TEXTURE_2D, texture);
            glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, detail);
            if (frame_vertices) vertex_count = frame_vertices;
            else for (int v = 0; v < vertex_count; ++v) {
                float *out = vertices + v * CSB_V22_DRAW_VERTEX_FLOATS;
                if (clip) {
                    /* Match the original quad submission winding. */
                    int k = v % 3 == 0 ? 0 : v / 3 + 3 - v % 3;
                    const CSB_V22_WallClipVertex *vertex = &clip->vertex[k];
                    memcpy(out, vertex->position, 3 * sizeof(float));
                    out[3] = vertex->uv[0] * vertex->q;
                    out[4] = vertex->uv[1] * vertex->q;
                    out[5] = vertex->q;
                } else {
                    int k = corners[v];
                    memcpy(out, position[k], 3 * sizeof(float));
                    out[3] = uv[k][0] * q[k]; out[4] = uv[k][1] * q[k];
                    out[5] = q[k];
                }
                out[6] = out[7] = 0;
            }
            glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
            glBufferData(GL_ARRAY_BUFFER, (size_t)vertex_count * CSB_V22_DRAW_VERTEX_FLOATS *
                         sizeof(float), vertices, GL_DYNAMIC_DRAW);
            if (cut) {
                /* Multiply the light of the stone below. The motion output is
                 * one, and alpha holds the owner of the pixel. */
                GLint src_rgb, dst_rgb, src_a, dst_a;
                glGetIntegerv(GL_BLEND_SRC_RGB, &src_rgb);
                glGetIntegerv(GL_BLEND_DST_RGB, &dst_rgb);
                glGetIntegerv(GL_BLEND_SRC_ALPHA, &src_a);
                glGetIntegerv(GL_BLEND_DST_ALPHA, &dst_a);
                glEnable(GL_BLEND);
                glBlendFuncSeparate(GL_DST_COLOR, GL_ZERO, GL_ZERO, GL_ONE);
                glDepthMask(GL_FALSE);
                glDrawArrays(GL_TRIANGLES, 0, vertex_count);
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
                glBlendFuncSeparate((GLenum)src_rgb, (GLenum)dst_rgb,
                                    (GLenum)src_a, (GLenum)dst_a);
                continue;
            }
            glDrawArrays(GL_TRIANGLES, 0, vertex_count);
        }
        glDisable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(host_offset_factor, host_offset_units);
        glUniform1i(glGetUniformLocation(state->scene_program, "decal_mode"), 0);
    }

    /* Thin surfaces follow after every solid one, as a second round. */
    for (int turn = 0; turn < 2 * actor_count; ++turn) {
        const int veil = turn >= actor_count;
        actor_index = turn % actor_count;
        const CSB_V22_GLActorDraw *actor = &actors[actor_index];
        GLuint actor_texture, actor_detail;
        if (veil ? !(actor->veil_opacity > 0.0f)
                 : actor->veil_opacity > 0.0f && !actor->veil_start) continue;
        glUniform1ui(glGetUniformLocation(state->scene_program, "receiver_shadow_bit"),
                     actor_receiver_bits[actor_index]);
        if (actor_receiver_bits[actor_index]) {
            glUniform1ui(glGetUniformLocation(state->scene_program, "receiver_key_bits"),
                         receiver_key_bits[actor_index]);
            if (torch_light_count)
                glUniform4uiv(glGetUniformLocation(state->scene_program, "receiver_torch_masks"),
                    (torch_light_count+3)/4,receiver_torch_masks[actor_index]);
        }
        glUniform1i(glGetUniformLocation(state->scene_program, "rock_surface"),
                    actor->rock_surface);
        glUniform1i(glGetUniformLocation(state->scene_program, "chest_wood"),
                    actor->chest_wood);
        glUniform1i(glGetUniformLocation(state->scene_program, "sculpt_skin"),
                    actor->sculpt_skin);
        glUniform2f(glGetUniformLocation(state->scene_program, "fountain"),
                    actor->fountain_gain, actor->fountain_seconds);
        if (actor->sculpt_skin)
            glUniform1f(glGetUniformLocation(state->scene_program, "sculpt_light"),
                        actor->sculpt_light);
        if (actor->rock_surface) {
            glUniform2fv(glGetUniformLocation(state->scene_program, "rock_origin"),
                         1, actor->rock_origin);
            glUniform3fv(glGetUniformLocation(state->scene_program, "rock_basis"),
                         1, actor->rock_basis);
        }
        /* Actor UVs address their own source texture, never the atlas. */
        glUniform1i(glGetUniformLocation(state->scene_program, "shared_enabled"), 0);
        glUniform1i(glGetUniformLocation(state->scene_program, "source_mask"), 0);
        /* Match the mip policy in actor_texture_for_draw. */
        glUniform1i(glGetUniformLocation(state->scene_program, "actor_detail_mips"),
                    actor->width > 160);
        glUniform1f(glGetUniformLocation(state->scene_program, "material_metallic"),
                    actor->metallic);
        glUniform1i(glGetUniformLocation(state->scene_program, "metallic_bands"),
                    (GLint)actor->metallic_bands);
        glUniform1i(glGetUniformLocation(state->scene_program, "emissive_bands"),
                    (GLint)actor->emissive_bands);
        glUniform1f(glGetUniformLocation(state->scene_program, "emissive_strength"),
                    actor->emissive_strength);
        glUniform1f(glGetUniformLocation(state->scene_program, "emissive_core"),
                    actor->emissive_core);
        /* ReDMCSB DUNVIEW.C F0115:5319-5394 chooses the source actor
         * aspect. Use the same scene BRDF, depth and HDR target as walls. */
        glActiveTexture(GL_TEXTURE0);
        actor_texture = actor_texture_for_draw(state, actor, CSB_V22_SOFT_NONE, &actor_detail);
        if (!actor_texture) {
            state->history_valid = 0;
            state->jitter_index = 0;
            if (host_scissor) glEnable(GL_SCISSOR_TEST);
            if (host_blend) glEnable(GL_BLEND);
            if (!host_depth) glDisable(GL_DEPTH_TEST);
            if (!host_cull) glDisable(GL_CULL_FACE);
            if (host_polygon_offset) glEnable(GL_POLYGON_OFFSET_FILL);
            if (host_rasterizer_discard) glEnable(GL_RASTERIZER_DISCARD);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)host_draw_fbo);
            glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)host_read_fbo);
            glViewport(host_viewport[0], host_viewport[1],
                       host_viewport[2], host_viewport[3]);
            glClearColor(host_clear_color[0], host_clear_color[1],
                         host_clear_color[2], host_clear_color[3]);
            glColorMask(host_color_mask[0], host_color_mask[1],
                        host_color_mask[2], host_color_mask[3]);
            glDepthMask(host_depth_mask);
            glDepthFunc((GLenum)host_depth_func);
            glCullFace((GLenum)host_cull_face);
            glFrontFace((GLenum)host_front_face);
            glDepthRange(host_depth_range[0], host_depth_range[1]);
            glClearDepth(host_clear_depth);
            restore_wall_binding(host_wall_binding, host_wall_start, host_wall_size);
            restore_host_bindings(&host_bindings);
            glPixelStorei(GL_PACK_ALIGNMENT, host_pack_alignment);
            glPixelStorei(GL_UNPACK_ALIGNMENT, host_unpack_alignment);
            glPixelStorei(GL_PACK_ROW_LENGTH, host_pack_row_length);
            glPixelStorei(GL_PACK_SKIP_ROWS, host_pack_skip_rows);
            glPixelStorei(GL_PACK_SKIP_PIXELS, host_pack_skip_pixels);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, host_unpack_row_length);
            glPixelStorei(GL_UNPACK_SKIP_ROWS, host_unpack_skip_rows);
            glPixelStorei(GL_UNPACK_SKIP_PIXELS, host_unpack_skip_pixels);
            glBindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)host_pack_buffer);
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)host_unpack_buffer);
            return 0;
        }
        glBindTexture(GL_TEXTURE_2D, actor_texture);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, actor_detail);
        {
        int prior = previous_actor_slot(
            state, actor, actor_index, keyed);
        int deformation = !planar_pass && keyed &&
            bind_deformation_positions(state, prior, actor);
        glUniform1i(glGetUniformLocation(state->scene_program, "deformation_motion"),
                    deformation);
        glUniform4f(glGetUniformLocation(state->scene_program,
                                        "previous_offset_owner"),
                    state->history_valid && prior >= 0
                        ? state->previous_actor_x[prior] -
                          csb_v22_actor_packet_vertices(actor->packet)[0] : 0.0f,
                    state->history_valid && prior >= 0
                        ? state->previous_actor_y[prior] -
                          csb_v22_actor_packet_vertices(actor->packet)[1] : 0.0f,
                    state->history_valid && prior >= 0
                        ? state->previous_actor_z[prior] -
                          csb_v22_actor_packet_vertices(actor->packet)[2] : 0.0f,
                    actor_owner[actor_index]);
        /* The history attribute follows expanded corners, so indexed
         * submission is only valid for the rigid path. */
        if (deformation || !draw_indexed_actor(state, actor)) {
            glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
            glBufferData(GL_ARRAY_BUFFER,
                         (GLsizeiptr)actor->packet->vertex_count *
                             CSB_V22_ACTOR_PACKET_VERTEX_FLOATS * sizeof(float),
                         csb_v22_actor_packet_vertices(actor->packet), GL_DYNAMIC_DRAW);
            if (veil)
                draw_veil(state, actor);
            else
                glDrawArrays(GL_TRIANGLES, 0, actor->veil_opacity > 0.0f
                    ? actor->veil_start : actor->packet->vertex_count);
        }
        if (deformation) glDisableVertexAttribArray(3);
        }
    }
    glUniform1i(glGetUniformLocation(state->scene_program, "deformation_motion"), 0);
    glUniform1ui(glGetUniformLocation(state->scene_program, "receiver_shadow_bit"), 0);
    glUniform1i(glGetUniformLocation(state->scene_program, "rock_surface"), 0);
    glUniform1i(glGetUniformLocation(state->scene_program, "chest_wood"), 0);
    glUniform1i(glGetUniformLocation(state->scene_program, "sculpt_skin"), 0);
    glUniform2f(glGetUniformLocation(state->scene_program, "fountain"), 0.0f, 0.0f);
    if (!planar_pass) draw_energy_doors(state, packet);
    /* The F0133 field is a transparent overlay above the scene. The
     * Modern plane is depth-tested after opaque actors and never writes
     * depth. Mirrored passes omit it to avoid unsupported transparency. */
    if (!planar_pass && fields && fields->count) {
        CSB_V22_GLActorDraw image = {0};
        GLuint texture, flux_texture=0, detail;
        GLint src_rgb, dst_rgb, src_a, dst_a;
        image.rgba=field_rgba; image.rgba_size=CSB_V22_TELEPORTER_RGBA_BYTES;
        image.width=image.height=32;
        glActiveTexture(GL_TEXTURE0);
        texture=actor_texture_for_draw(state,&image,CSB_V22_SOFT_GLOW,&detail);
        if (flux_rgba) {
            image.rgba=flux_rgba;
            flux_texture=actor_texture_for_draw(state,&image,CSB_V22_SOFT_GLOW,&detail);
        }
        if (!texture || (flux_rgba && !flux_texture) ||
            !prepare_field_texture(state, texture) ||
            (flux_texture && !prepare_field_texture(state, flux_texture))) decal_failed=1;
        else {
            static const int corners[6]={0,1,2,0,2,3};
            static const float uv[4][2]={{0,1},{1,1},{1,0},{0,0}};
            glBindTexture(GL_TEXTURE_2D,texture);
            glBindSampler(0,state->field_sampler);
            glGetIntegerv(GL_BLEND_SRC_RGB,&src_rgb);
            glGetIntegerv(GL_BLEND_DST_RGB,&dst_rgb);
            glGetIntegerv(GL_BLEND_SRC_ALPHA,&src_a);
            glGetIntegerv(GL_BLEND_DST_ALPHA,&dst_a);
            glEnable(GL_BLEND);
            /* Preserve field RGB blending. Clear scene ownership and motion
             * validity across the entire depth-visible plane, including
             * clear texels that can change on the next field tick. */
            glBlendFuncSeparate(GL_ONE,GL_ONE_MINUS_SRC_ALPHA,
                                GL_ZERO,GL_ZERO);
            glDepthMask(GL_FALSE);
            glDisable(GL_CULL_FACE);
            glUniform1i(glGetUniformLocation(state->scene_program,"field_mode"),1);
            /* F0113 chooses a half-tile start and a 0..31 row offset.
             * Advance deterministically with the simulation tick. */
            glUniform2f(glGetUniformLocation(state->scene_program,"field_offset"),
                (field_tick & 1u) ? 0.5f : 0.0f,(float)(field_tick & 31u)/32.0f);
            for (int d=0;d<fields->count;++d) {
                if (fields->fields[d].fluxcage) {
                    glBindTexture(GL_TEXTURE_2D,flux_texture);
                    glUniform1i(glGetUniformLocation(state->scene_program,"field_mode"),2);
                    glUniform2f(glGetUniformLocation(state->scene_program,"field_offset"),
                        ((field_tick+11u)&1u) ? 0.5f : 0.0f,
                        (float)((field_tick+11u)&31u)/32.0f);
                } else {
                    glBindTexture(GL_TEXTURE_2D,texture);
                    glUniform1i(glGetUniformLocation(state->scene_program,"field_mode"),1);
                    glUniform2f(glGetUniformLocation(state->scene_program,"field_offset"),
                        (field_tick&1u) ? 0.5f : 0.0f,(float)(field_tick&31u)/32.0f);
                }
                float joined[2]={0.0f,0.0f};
                const CSB_V22_TeleporterField *own=&fields->fields[d];
                for (int o=0;o<fields->count;++o) {
                    const CSB_V22_TeleporterField *other=&fields->fields[o];
                    if (other->fluxcage!=own->fluxcage ||
                        other->position[0][2]!=own->position[0][2]) continue;
                    if (fabsf(other->position[1][0]-own->position[0][0])<0.01f) joined[0]=1.0f;
                    if (fabsf(other->position[0][0]-own->position[1][0])<0.01f) joined[1]=1.0f;
                }
                glUniform3f(glGetUniformLocation(state->scene_program,"field_joined"),
                    joined[0],joined[1],own->position[0][0]+0.5f);
                float vertices[6*CSB_V22_DRAW_VERTEX_FLOATS];
                for (int v=0;v<6;++v) {
                    int k=corners[v];
                    float *out=vertices+v*CSB_V22_DRAW_VERTEX_FLOATS;
                    memcpy(out,fields->fields[d].position[k],3*sizeof(float));
                    out[3]=uv[k][0]; out[4]=uv[k][1];
                    out[5]=0; out[6]=0; out[7]=1;
                }
                glBindBuffer(GL_ARRAY_BUFFER,state->vbo);
                glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_DYNAMIC_DRAW);
                glDrawArrays(GL_TRIANGLES,0,6);
            }
            glUniform1i(glGetUniformLocation(state->scene_program,"field_mode"),0);
            glBindSampler(0,0);
            glEnable(GL_CULL_FACE);
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
            glBlendFuncSeparate((GLenum)src_rgb,(GLenum)dst_rgb,(GLenum)src_a,(GLenum)dst_a);
        }
    }
    if (!planar_pass && state->rim_set) draw_hole_rim(state, view_projection, jitter);
    if (!planar_pass && state->volume_count &&
        (state->volume_programs[0] ||
         csb_v22_gl_volume_programs(state->volume_programs))) {
        GLint src_rgb, dst_rgb, src_a, dst_a;
        glGetIntegerv(GL_BLEND_SRC_RGB, &src_rgb);
        glGetIntegerv(GL_BLEND_DST_RGB, &dst_rgb);
        glGetIntegerv(GL_BLEND_SRC_ALPHA, &src_a);
        glGetIntegerv(GL_BLEND_DST_ALPHA, &dst_a);
        glEnable(GL_BLEND);
        /* Premultiplied light. The alpha rule matches the teleporter field. */
        glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ZERO);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        csb_v22_gl_volume_draw(state->volume_programs, state->volumes,
                               state->volume_count, view_projection, jitter);
        glEnable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glBlendFuncSeparate((GLenum)src_rgb, (GLenum)dst_rgb,
                            (GLenum)src_a, (GLenum)dst_a);
        glUseProgram(state->scene_program);
    }
    } /* mirrored and normal scene passes */
    state->volume_count = 0;
    state->rim_set = 0;
    if (state->temporal_aa && !seed_history) {
        glBindFramebuffer(GL_FRAMEBUFFER, state->temporal_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D,
                               state->temporal_color[temporal_index], 0);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glUseProgram(state->temporal_program);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, state->hdr_color);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, state->motion_color);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D,
                      state->temporal_color[state->history_index]);
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, state->history_depth);
        glUniform1i(glGetUniformLocation(state->temporal_program,
                                        "current_hdr"), 0);
        glUniform1i(glGetUniformLocation(state->temporal_program,
                                        "motion_map"), 1);
        glUniform1i(glGetUniformLocation(state->temporal_program,
                                        "history_hdr"), 2);
        glUniform1i(glGetUniformLocation(state->temporal_program,
                                        "history_depth"), 3);
        glUniform1f(glGetUniformLocation(state->temporal_program,
                                        "history_weight"),
                    reproject ? state->temporal_weight : 0.0f);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    /* The display shader already applies the sRGB transfer to its RGBA8
     * target. SDL's host context may have automatic framebuffer encoding
     * enabled; preserve that state for the caller without encoding twice. */
    framebuffer_srgb = glIsEnabled(GL_FRAMEBUFFER_SRGB);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    if (state->contact_occlusion_strength > 0.0f &&
        (csb_v22_contact_cache_needed(state->width, state->height,
                       state->scene_width, state->scene_height))) {
        glBindFramebuffer(GL_FRAMEBUFFER, state->contact_fbo);
        glViewport(0, 0, state->scene_width, state->scene_height);
        glUseProgram(state->contact_program);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, state->hdr_depth);
        glUniform1i(glGetUniformLocation(state->contact_program, "scene_depth"), 0);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    if (state->bloom_strength > 0.0f) {
        glBindFramebuffer(GL_FRAMEBUFFER, state->bloom_fbo);
        glViewport(0, 0, (state->scene_width+3)/4, (state->scene_height+3)/4);
        glUseProgram(state->bloom_program);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, state->temporal_aa
            ? state->temporal_color[temporal_index] : state->hdr_color);
        glUniform1i(glGetUniformLocation(state->bloom_program, "hdr_scene"), 0);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindFramebuffer(GL_FRAMEBUFFER, state->bloom_resolve_fbo);
        glBindTexture(GL_TEXTURE_2D, state->bloom_color);
        glUseProgram(state->bloom_resolve_program);
        glUniform1i(glGetUniformLocation(state->bloom_resolve_program, "bloom_scene"), 0);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    int focus_count = 0;
    if (state->depth_of_field_strength > 0.0f) {
        float candidates[CSB_V22_FOCUS_CAPACITY][4];
        focus_count = creature_focus_candidates(actors, actor_count, view_projection,
            jitter, focus_bottoms, focus_tops, state->scene_width, state->scene_height,
            candidates);
        if (focus_count) {
            glBindFramebuffer(GL_FRAMEBUFFER, state->focus_fbo);
            glViewport(0, 0, 1, 1);
            glUseProgram(state->focus_program);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, state->hdr_depth);
            glUniform1i(glGetUniformLocation(state->focus_program, "scene_depth"), 0);
            glUniform1i(glGetUniformLocation(state->focus_program, "candidate_count"), focus_count);
            glUniform4fv(glGetUniformLocation(state->focus_program, "candidates"), focus_count,
                         &candidates[0][0]);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, state->display_fbo);
    glViewport(0, 0, state->width, state->height);
    if (state->bloom_strength > 0.0f) {
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, state->bloom_resolve_color);
    }
    /* Native, non-temporal frames have zero jitter, no motion history,
     * nearest color and direct contact shading. Compile out the other
     * paths only for this exact configuration. */
    GLuint display_program = !state->temporal_aa &&
        state->width == state->scene_width && state->height == state->scene_height &&
        state->native_display_program ? state->native_display_program : state->display_program;
    glUseProgram(display_program);
    glUniform2f(glGetUniformLocation(display_program, "display_extent"),
                (float)state->width, (float)state->height);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, state->temporal_aa
        ? state->temporal_color[temporal_index] : state->hdr_color);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, state->motion_color);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, state->hdr_depth);
    glUniform1i(glGetUniformLocation(display_program, "hdr_scene"), 0);
    glUniform1i(glGetUniformLocation(display_program, "motion_map"), 1);
    glUniform1i(glGetUniformLocation(display_program, "scene_depth"), 2);
    glUniform1i(glGetUniformLocation(display_program, "bloom_scene"), 3);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, state->contact_color);
    glUniform1i(glGetUniformLocation(display_program, "contact_scene"), 4);
    glUniform1f(glGetUniformLocation(display_program, "use_contact_map"),
        csb_v22_contact_cache_needed(state->width, state->height,
                       state->scene_width, state->scene_height) ? 1.0f : 0.0f);
    glUniform1f(glGetUniformLocation(display_program,
                                    "motion_blur_strength"),
                state->motion_blur_strength);
    glUniform1f(glGetUniformLocation(display_program,
                                    "contact_occlusion_strength"),
                state->contact_occlusion_strength);
    {
        glActiveTexture(GL_TEXTURE5);
        glBindTexture(GL_TEXTURE_2D, state->focus_color);
        glUniform1i(glGetUniformLocation(display_program, "focus_scene"), 5);
        glUniform1i(glGetUniformLocation(display_program, "dof_linear"),
                    state->temporal_aa || state->width != state->scene_width ||
                    state->height != state->scene_height);
        glUniform1f(glGetUniformLocation(display_program, "dof_strength"),
                    state->depth_of_field_strength);
        glUniform1f(glGetUniformLocation(display_program, "dof_has_focus"),
                    focus_count ? 1.0f : 0.0f);
        glUniform4f(glGetUniformLocation(display_program, "dof_projection_z"),
                    view_projection[10], view_projection[14],
                    view_projection[11], view_projection[15]);
        glUniform1f(glGetUniformLocation(display_program, "dof_pixels_per_unit"),
                    0.5f * state->height * fabsf(view_projection[5]) /
                    fmaxf(fabsf(view_projection[11]), 1e-6f));
    }
    glUniform1f(glGetUniformLocation(display_program,
                                    "history_ready"),
                state->temporal_aa && state->history_valid ? 1.0f : 0.0f);
    {
        const float delta[2] = {
            state->history_valid ?
                (jitter[0] - state->previous_jitter[0]) * 0.5f : 0.0f,
            state->history_valid ?
                (jitter[1] - state->previous_jitter[1]) * 0.5f : 0.0f
        };
        glUniform2fv(glGetUniformLocation(display_program,
                                          "jitter_delta_uv"), 1, delta);
        glUniform2f(glGetUniformLocation(display_program, "jitter_uv"),
                    jitter[0] * 0.5f, jitter[1] * 0.5f);
    }
    glUniform1f(glGetUniformLocation(display_program, "exposure"),
                state->exposure);
    glUniform1f(glGetUniformLocation(display_program,
                                    "bloom_strength"),
                state->bloom_strength);
    glUniform1f(glGetUniformLocation(display_program, "hdr_headroom"),
                state->hdr_output_headroom);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    if (!(output_stride & 3))
        glPixelStorei(GL_PACK_ROW_LENGTH, output_stride / 4);
    if (!state->shared_output) glReadPixels(0, 0, state->width, state->height, GL_RGBA, GL_UNSIGNED_BYTE,
                 (output_stride & 3) ? state->readback : output_rgba);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)host_draw_fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)host_read_fbo);
    glViewport(host_viewport[0], host_viewport[1],
               host_viewport[2], host_viewport[3]);
    glClearColor(host_clear_color[0], host_clear_color[1],
                 host_clear_color[2], host_clear_color[3]);
    glColorMask(host_color_mask[0], host_color_mask[1],
                host_color_mask[2], host_color_mask[3]);
    glDepthMask(host_depth_mask);
    glDepthFunc((GLenum)host_depth_func);
    glCullFace((GLenum)host_cull_face);
    glFrontFace((GLenum)host_front_face);
    glDepthRange(host_depth_range[0], host_depth_range[1]);
    glClearDepth(host_clear_depth);
    if (framebuffer_srgb) glEnable(GL_FRAMEBUFFER_SRGB);
    if (host_scissor) glEnable(GL_SCISSOR_TEST);
    if (host_blend) glEnable(GL_BLEND);
    if (host_depth) glEnable(GL_DEPTH_TEST);
    if (host_cull) glEnable(GL_CULL_FACE);
    if (host_polygon_offset) glEnable(GL_POLYGON_OFFSET_FILL);
    if (host_rasterizer_discard) glEnable(GL_RASTERIZER_DISCARD);
    restore_wall_binding(host_wall_binding, host_wall_start, host_wall_size);
    restore_host_bindings(&host_bindings);
    glPixelStorei(GL_PACK_ALIGNMENT, host_pack_alignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, host_unpack_alignment);
    glPixelStorei(GL_PACK_ROW_LENGTH, host_pack_row_length);
    glPixelStorei(GL_PACK_SKIP_ROWS, host_pack_skip_rows);
    glPixelStorei(GL_PACK_SKIP_PIXELS, host_pack_skip_pixels);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, host_unpack_row_length);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, host_unpack_skip_rows);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, host_unpack_skip_pixels);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)host_pack_buffer);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)host_unpack_buffer);
    if (glGetError() != GL_NO_ERROR) {
        state->history_valid = 0;
        state->jitter_index = 0;
        return 0;
    }
    if (!state->shared_output && (output_stride & 3)) {
        for (row = 0; row < state->height; ++row)
            memcpy(output_rgba + (size_t)row * output_stride,
                   state->readback + (size_t)row * state->width * 4u,
                   (size_t)state->width * 4u);
    }
    if (state->temporal_aa) {
        memcpy(state->previous_view_projection, view_projection,
               sizeof(state->previous_view_projection));
        memcpy(state->previous_jitter, jitter, sizeof(jitter));
        state->history_signature = signature;
        int snapshots_valid = 1;
        for (actor_index = 0; actor_index < actor_count; ++actor_index) {
            if (!save_deformation_positions(state, actor_index,
                                            &actors[actor_index], keyed))
                snapshots_valid = 0;
            state->previous_actor_x[actor_index] =
                csb_v22_actor_packet_vertices(actors[actor_index].packet)[0];
            state->previous_actor_y[actor_index] =
                csb_v22_actor_packet_vertices(actors[actor_index].packet)[1];
            state->previous_actor_z[actor_index] =
                csb_v22_actor_packet_vertices(actors[actor_index].packet)[2];
            state->previous_actor_key[actor_index] =
                actors[actor_index].actor_key;
            state->previous_torch_intensity[actor_index] =
                actors[actor_index].torch_light_intensity;
            state->previous_torch_emission[actor_index] =
                actors[actor_index].emissive_strength;
        }
        for (; actor_index < CSB_V22_GL_MAX_ACTORS; ++actor_index) {
            state->previous_actor_key[actor_index] = 0;
            state->previous_deformation_id[actor_index] = 0;
            state->previous_deformation_count[actor_index] = 0;
        }
        state->history_index = temporal_index;
        state->history_valid = snapshots_valid;
        state->jitter_index = snapshots_valid ? (state->jitter_index + 1u) & 7u : 0;
    }
    if (decal_failed) {
        state->history_valid = 0;
        state->jitter_index = 0;
    }
    state->hdr_frame_valid = !decal_failed && state->hdr_output_headroom > 0.0f;
    return !decal_failed;
}

static int draw_source(
    CSB_V22_GLRenderer *renderer, const CSB_V22_DrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const float projection[16], uint8_t *rgba, size_t size, int stride)
{
    if (!packet) return 0;
    CSB_V22_Submission submission = {
        packet->vertices, packet->vertex_count, packet->walls, packet->wall_count,
        CSB_V22_DRAW_MAX_VERTICES, CSB_V22_DRAW_MAX_WALLS
    };
    return draw_internal(renderer, &submission, actors, actor_count, NULL, 0, NULL, 0, NULL, NULL, NULL, NULL, 0,
                         projection, rgba, size, stride);
}

int csb_v22_gl_renderer_draw_wide_with_actors(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const float projection[16], uint8_t *rgba, size_t size, int stride)
{
    if (!packet) return 0;
    CSB_V22_Submission submission = {
        packet->vertices, packet->vertex_count, packet->walls, packet->wall_count,
        CSB_V22_WIDE_MAX_VERTICES, CSB_V22_WIDE_MAX_WALLS
    };
    return draw_internal(renderer, &submission, actors, actor_count, NULL, 0, NULL, 0, NULL, NULL, NULL, NULL, 0,
                         projection, rgba, size, stride);
}

int csb_v22_gl_renderer_draw_wide_with_floor_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *decals, int decal_count,
    const float projection[16], uint8_t *rgba, size_t size, int stride)
{
    if (!packet) return 0;
    CSB_V22_Submission submission = {
        packet->vertices, packet->vertex_count, packet->walls, packet->wall_count,
        CSB_V22_WIDE_MAX_VERTICES, CSB_V22_WIDE_MAX_WALLS
    };
    return draw_internal(renderer, &submission, actors, actor_count, decals, decal_count, NULL, 0, NULL, NULL, NULL, NULL, 0,
                         projection, rgba, size, stride);
}

int csb_v22_gl_renderer_draw_wide_with_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, int wall_count,
    const float projection[16], uint8_t *rgba, size_t size, int stride)
{
    if (!packet) return 0;
    CSB_V22_Submission submission = {
        packet->vertices, packet->vertex_count, packet->walls, packet->wall_count,
        CSB_V22_WIDE_MAX_VERTICES, CSB_V22_WIDE_MAX_WALLS
    };
    return draw_internal(renderer, &submission, actors, actor_count,
        floors, floor_count, walls, wall_count, NULL, NULL, NULL, NULL, 0, projection, rgba, size, stride);
}

int csb_v22_gl_renderer_draw_wide_with_clipped_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const float projection[16], uint8_t *rgba, size_t size, int stride)
{
    if (!packet || (wall_count && !clips)) return 0;
    CSB_V22_Submission submission = {
        packet->vertices, packet->vertex_count, packet->walls, packet->wall_count,
        CSB_V22_WIDE_MAX_VERTICES, CSB_V22_WIDE_MAX_WALLS
    };
    return draw_internal(renderer, &submission, actors, actor_count,
        floors, floor_count, walls, wall_count, clips, NULL, NULL, NULL, 0, projection, rgba, size, stride);
}

int csb_v22_gl_renderer_draw_wide_with_fields(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const CSB_V22_WideTeleporters *fields,
    const uint8_t *field_rgba, unsigned tick,
    const float projection[16], uint8_t *rgba, size_t size, int stride)
{
    if (!packet || (wall_count && !clips)) return 0;
    CSB_V22_Submission submission = {
        packet->vertices, packet->vertex_count, packet->walls, packet->wall_count,
        CSB_V22_WIDE_MAX_VERTICES, CSB_V22_WIDE_MAX_WALLS
    };
    return draw_internal(renderer,&submission,actors,actor_count,floors,floor_count,
        walls,wall_count,clips,fields,field_rgba,NULL,tick,projection,rgba,size,stride);
}

int csb_v22_gl_renderer_draw_wide_with_field_layers(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const CSB_V22_WideTeleporters *fields,
    const uint8_t *tele_rgba, const uint8_t *flux_rgba, unsigned tick,
    const float projection[16], uint8_t *rgba, size_t size, int stride)
{
    if (!packet || (wall_count && !clips)) return 0;
    CSB_V22_Submission submission = {
        packet->vertices, packet->vertex_count, packet->walls, packet->wall_count,
        CSB_V22_WIDE_MAX_VERTICES, CSB_V22_WIDE_MAX_WALLS
    };
    return draw_internal(renderer,&submission,actors,actor_count,floors,floor_count,
        walls,wall_count,clips,fields,tele_rgba,flux_rgba,tick,projection,rgba,size,stride);
}

unsigned int csb_v22_gl_renderer_draw_wide_shared_with_field_layers(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const CSB_V22_WideTeleporters *fields,
    const uint8_t *tele_rgba, const uint8_t *flux_rgba, unsigned tick,
    const float projection[16])
{
    CSB_V22_GLState *state=renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    int previous_shared, drawn;
    if (!state || !packet) return 0;
    previous_shared=state->shared_output; state->shared_output=1;
    drawn=csb_v22_gl_renderer_draw_wide_with_field_layers(renderer,packet,actors,actor_count,
        floors,floor_count,walls,clips,wall_count,fields,tele_rgba,flux_rgba,tick,
        projection,NULL,0,0);
    state->shared_output=previous_shared;
    return drawn ? (state->hdr_output_headroom > 0.0f ? state->hdr_display_color : state->display_color) : 0;
}

unsigned int csb_v22_gl_renderer_draw_wide_shared_with_fields(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const CSB_V22_WideTeleporters *fields,
    const uint8_t *field_rgba, unsigned tick, const float projection[16])
{
    CSB_V22_GLState *state=renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    int previous_shared, drawn;
    if (!state || !packet) return 0;
    previous_shared=state->shared_output; state->shared_output=1;
    drawn=csb_v22_gl_renderer_draw_wide_with_fields(renderer,packet,actors,actor_count,
        floors,floor_count,walls,clips,wall_count,fields,field_rgba,tick,projection,NULL,0,0);
    state->shared_output=previous_shared;
    return drawn ? (state->hdr_output_headroom > 0.0f ? state->hdr_display_color : state->display_color) : 0;
}

unsigned int csb_v22_gl_renderer_draw_wide_shared_with_clipped_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, const CSB_V22_WallClippedOrnament *clips,
    int wall_count, const float projection[16])
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    int previous_shared, drawn;
    if (!state || !packet) return 0;
    previous_shared = state->shared_output; state->shared_output = 1;
    drawn = csb_v22_gl_renderer_draw_wide_with_clipped_decals(renderer, packet,
        actors, actor_count, floors, floor_count, walls, clips, wall_count,
        projection, NULL, 0, 0);
    state->shared_output = previous_shared;
    return drawn ? (state->hdr_output_headroom > 0.0f ? state->hdr_display_color : state->display_color) : 0;
}

unsigned int csb_v22_gl_renderer_draw_wide_shared_with_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *floors, int floor_count,
    const CSB_V22_GLWallDecal *walls, int wall_count,
    const float projection[16])
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    int previous_shared, drawn;
    if (!state || !packet) return 0;
    previous_shared = state->shared_output; state->shared_output = 1;
    drawn = csb_v22_gl_renderer_draw_wide_with_decals(renderer, packet,
        actors, actor_count, floors, floor_count, walls, wall_count,
        projection, NULL, 0, 0);
    state->shared_output = previous_shared;
    return drawn ? (state->hdr_output_headroom > 0.0f ? state->hdr_display_color : state->display_color) : 0;
}

unsigned int csb_v22_gl_renderer_draw_wide_shared_with_floor_decals(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const CSB_V22_GLFloorDecal *decals, int decal_count,
    const float projection[16])
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    int previous_shared, drawn;
    if (!state || !packet) return 0;
    previous_shared = state->shared_output;
    state->shared_output = 1;
    drawn = csb_v22_gl_renderer_draw_wide_with_floor_decals(
        renderer, packet, actors, actor_count, decals, decal_count,
        projection, NULL, 0, 0);
    state->shared_output = previous_shared;
    return drawn ? (state->hdr_output_headroom > 0.0f ? state->hdr_display_color : state->display_color) : 0;
}

unsigned int csb_v22_gl_renderer_draw_wide_shared(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const float projection[16])
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    int previous_shared, drawn;
    if (!state || !packet) return 0;
    /* Use the same display target and scene pass as the CPU-output API.
     * Shared output skips glReadPixels and needs no staging allocation.
     * Restore the caller's persistent output policy even on rejection. */
    previous_shared = state->shared_output;
    state->shared_output = 1;
    drawn = csb_v22_gl_renderer_draw_wide_with_actors(
        renderer, packet, actors, actor_count, projection, NULL, 0, 0);
    state->shared_output = previous_shared;
    return drawn ? (state->hdr_output_headroom > 0.0f ? state->hdr_display_color : state->display_color) : 0;
}

int csb_v22_gl_renderer_draw_wide(
    CSB_V22_GLRenderer *renderer, const CSB_V22_WideDrawPacket *packet,
    const float projection[16], uint8_t *rgba, size_t size, int stride)
{
    return csb_v22_gl_renderer_draw_wide_with_actors(
        renderer, packet, NULL, 0, projection, rgba, size, stride);
}

int csb_v22_gl_renderer_draw(
    CSB_V22_GLRenderer *renderer, const CSB_V22_DrawPacket *packet,
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride)
{
    return draw_source(renderer, packet, NULL, 0,
                         view_projection, output_rgba, output_size,
                         output_stride);
}

int csb_v22_gl_renderer_draw_with_actor(
    CSB_V22_GLRenderer *renderer, const CSB_V22_DrawPacket *packet,
    const CSB_V22_ActorPacket *actor,
    const uint8_t *actor_rgba, size_t actor_rgba_size,
    int actor_width, int actor_height,
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride)
{
    CSB_V22_GLActorDraw draw = {0};
    if (!actor) return 0;
    draw.packet = actor;
    draw.rgba = actor_rgba;
    draw.rgba_size = actor_rgba_size;
    draw.width = actor_width;
    draw.height = actor_height;
    draw.actor_key = 0;
    draw.metallic = 0;
    draw.detail_rgba = NULL;
    draw.detail_size = 0;
    return draw_source(renderer, packet, &draw, 1,
                         view_projection, output_rgba, output_size,
                         output_stride);
}

int csb_v22_gl_renderer_draw_with_actors(
    CSB_V22_GLRenderer *renderer, const CSB_V22_DrawPacket *packet,
    const CSB_V22_GLActorDraw *actors, int actor_count,
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride)
{
    return draw_source(renderer, packet, actors, actor_count,
                         view_projection, output_rgba, output_size,
                         output_stride);
}

/* The caller owns context sharing and synchronization. The texture is
 * borrowed until renderer destruction or resize. */
unsigned int csb_v22_gl_renderer_shared_output(CSB_V22_GLRenderer *renderer, int enabled)
{
    CSB_V22_GLState *state = renderer ? (CSB_V22_GLState *)renderer->state : NULL;
    if (!state) return 0;
    state->shared_output = !!enabled;
    return state->hdr_output_headroom > 0.0f
        ? state->hdr_display_color : state->display_color;
}
