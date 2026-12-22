/* Diagnostic GPU draw of source-derived CSB V2.2 geometry and F31 material
 * estimates. This is not the playable renderer. */
#define GL_GLEXT_PROTOTYPES
#include <SDL3/SDL.h>
#include <GL/gl.h>
#include <GL/glext.h>

#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v22_scene_snapshot.h"
#include "csb_v22_scene_mesh.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_fmtowns_atlas.h"
#include "csb_v22_draw_packet.h"
#include "csb_v22_door_source.h"
#include "csb_v22_source_environment.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROBE_WIDTH 640
#define PROBE_HEIGHT 400

/* A loose original DAT never enters the loader's virtual-archive branch. */
int asset_read_virtual_path_alloc(const char *path, uint8_t **bytes,
                                  size_t *size)
{
    (void)path;
    (void)bytes;
    (void)size;
    return 0;
}

static int read_source_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(
        (const CSB_V1_DungeonData *)context, level, x, y);
}

static GLuint compile_shader(GLenum kind, const char *source)
{
    GLuint shader = glCreateShader(kind);
    GLint valid = 0;
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &valid);
    if (!valid) {
        char log[2048];
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "FAIL: GLSL compilation: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

static uint8_t *read_bounded(const char *path, size_t *out_size)
{
    FILE *file;
    long length;
    uint8_t *bytes;
    if (!path || !out_size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 || length > 16 * 1024 * 1024 ||
        fseek(file, 0, SEEK_SET) != 0 ||
        !(bytes = (uint8_t *)malloc((size_t)length))) {
        fclose(file);
        return NULL;
    }
    if (fread(bytes, 1, (size_t)length, file) != (size_t)length) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *out_size = (size_t)length;
    return bytes;
}

static int source_albedo_atlas(const char *graphics_path,
                               const char *executable_path,
                               uint8_t *atlas,
                               CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT])
{
    uint8_t *graphics, *executable;
    uint8_t palette[256][3];
    size_t graphics_size = 0, executable_size = 0;
    graphics = read_bounded(graphics_path, &graphics_size);
    executable = read_bounded(executable_path, &executable_size);
    if (!graphics || !executable ||
        !csb_v22_fmtowns_base_palette_rgb6(
            executable, executable_size, 0, palette) ||
        !csb_v22_fmtowns_build_albedo_atlas(
            graphics, graphics_size, palette, atlas,
            CSB_V22_F31_ATLAS_RGBA_BYTES, rects)) {
        free(graphics); free(executable);
        return 0;
    }
    free(graphics); free(executable);
    return 1;
}

static int write_ppm(const char *path, const uint8_t *pixels)
{
    FILE *file;
    int y;
    if (!path) return 1;
    file = fopen(path, "wb");
    if (!file) return 0;
    fprintf(file, "P6\n%d %d\n255\n", PROBE_WIDTH, PROBE_HEIGHT);
    for (y = PROBE_HEIGHT - 1; y >= 0; --y) {
        if (fwrite(pixels + (size_t)y * PROBE_WIDTH * 3u, 1,
                   PROBE_WIDTH * 3u, file) != PROBE_WIDTH * 3u) {
            fclose(file);
            return 0;
        }
    }
    return fclose(file) == 0;
}

int main(int argc, char **argv)
{
    static const char *vertex_source =
        "#version 330 core\n"
        "layout(location=0) in vec3 position;\n"
        "layout(location=1) in vec2 texture_uv;\n"
        "layout(location=2) in vec3 surface_normal;\n"
        "out vec2 uv; out vec3 world_pos; out vec3 world_normal;\n"
        "uniform mat4 view_projection;\n"
        "void main(){uv=texture_uv;world_pos=position;"
        "world_normal=surface_normal;"
        "gl_Position=view_projection*vec4(position,1.0);}\n";
    static const char *fragment_source =
        "#version 330 core\n"
        "in vec2 uv; in vec3 world_pos; in vec3 world_normal;\n"
        "out vec4 result; uniform sampler2D albedo_atlas;\n"
        "uniform sampler2D detail_atlas;\n"
        "uniform sampler2D environment_map; uniform float ibl_weight;\n"
        "const float pi=3.14159265359;\n"
        "vec2 env_uv(vec3 d){d=normalize(d);return vec2(atan(d.z,d.x)/"
        "(2.0*pi)+0.5,acos(clamp(d.y,-1.0,1.0))/pi);}\n"
        "void main(){\n"
        "vec4 source=texture(albedo_atlas,uv);\n"
        "if(source.a<0.5)discard;\n"
        "vec3 albedo=source.rgb;\n"
        "vec4 detail=texture(detail_atlas,uv);\n"
        "vec3 n0=normalize(world_normal);\n"
        "vec3 dpdx=dFdx(world_pos),dpdy=dFdy(world_pos);\n"
        "vec2 dudx=dFdx(uv),dudy=dFdy(uv);\n"
        "float det=dudx.x*dudy.y-dudx.y*dudy.x;\n"
        "vec3 tangent=dpdx*dudy.y-dpdy*dudx.y;\n"
        "tangent=normalize(tangent-n0*dot(n0,tangent));\n"
        "vec3 bitangent=normalize(cross(n0,tangent))*sign(det);\n"
        "vec3 map_n=normalize(detail.rgb*2.0-1.0);\n"
        "vec3 n=abs(det)>1e-8?normalize(mat3(tangent,bitangent,n0)*map_n):n0;\n"
        "float rough=clamp(detail.a,0.08,1.0);\n"
        "vec3 v=normalize(vec3(0.0,0.5,0.0)-world_pos);\n"
        "vec3 l=v;\n"
        "vec3 h=normalize(l+v);\n"
        "float nl=max(dot(n,l),0.0),nv=max(dot(n,v),0.001);\n"
        "float nh=max(dot(n,h),0.0),vh=max(dot(v,h),0.0);\n"
        "float a=rough*rough,a2=a*a;\n"
        "float denom=nh*nh*(a2-1.0)+1.0;\n"
        "float d=a2/(pi*denom*denom);\n"
        "float k=(rough+1.0)*(rough+1.0)/8.0;\n"
        "float g=(nl/(nl*(1.0-k)+k))*(nv/(nv*(1.0-k)+k));\n"
        "vec3 f=vec3(0.04)+(vec3(1.0)-vec3(0.04))*pow(1.0-vh,5.0);\n"
        "vec3 spec=d*g*f/max(4.0*nl*nv,0.001);\n"
        "vec3 radiance=(albedo*(vec3(1.0)-f)/pi+spec)*nl*5.0;\n"
        "radiance+=albedo*0.12;\n"
        "vec3 env_d=texture(environment_map,env_uv(n)).rgb;\n"
        "vec3 env_s=texture(environment_map,env_uv(reflect(-v,n))).rgb;\n"
        "radiance+=ibl_weight*(albedo*(vec3(1.0)-f)*env_d*0.65+"
        "f*env_s*(1.0-rough*0.5));\n"
        "result=vec4(radiance,1.0);}\n";
    static const char *display_vertex_source =
        "#version 330 core\n"
        "out vec2 uv;\n"
        "void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
        "uv=p;gl_Position=vec4(p*2.0-1.0,0.0,1.0);}\n";
    static const char *display_fragment_source =
        "#version 330 core\n"
        "in vec2 uv; out vec4 result; uniform sampler2D hdr_scene;\n"
        "void main(){vec3 radiance=texture(hdr_scene,uv).rgb;\n"
        "vec3 mapped=(radiance*(2.51*radiance+0.03))/"
        "(radiance*(2.43*radiance+0.59)+0.14);\n"
        "result=vec4(pow(clamp(mapped,0.0,1.0),vec3(1.0/2.2)),1.0);}\n";
    CSB_V1_DungeonData dungeon;
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneMesh mesh;
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    GLuint vertex_shader, fragment_shader, program, vao, vbo, texture[3];
    GLuint display_vertex_shader, display_fragment_shader, display_program;
    GLuint hdr_framebuffer, hdr_color, hdr_depth;
    CSB_V22_DrawPacket packet;
    float view_projection[16] = {0};
    CSB_V22_AtlasRect atlas_rects[CSB_V22_F31_SURFACE_COUNT];
    float environment_rgb[CSB_V22_ENV_FLOATS];
    uint8_t *atlas;
    uint8_t *detail;
    uint8_t *pixels;
    float *hdr_pixels;
    int level = 0, party_x, party_y, direction;
    int pixel, foreground = 0, door_changes = 0;
    int detail_transitions = 0;
    float factor, near_plane = 0.05f, far_plane = 10.0f;
    GLint linked = 0;
    float peak_radiance = 0.0f;

    if (argc < 5 || argc > 6 ||
        (strcmp(argv[4], "entrance") && strcmp(argv[4], "door") &&
         strcmp(argv[4], "door-no-ibl") &&
         strcmp(argv[4], "pit") && strcmp(argv[4], "invisible-pit") &&
         strcmp(argv[4], "moving-door") &&
         strcmp(argv[4], "split-door") &&
         strcmp(argv[4], "destroyed-door") &&
         strcmp(argv[4], "side-stair") &&
         strcmp(argv[4], "teleporter") &&
         strcmp(argv[4], "hidden-teleporter"))) {
        fputs("usage: probe original-DUNGEON.DAT original-GRAPHICS.DAT original-CHTW.EXP entrance|door|door-no-ibl|moving-door|split-door|destroyed-door|side-stair|pit|invisible-pit|teleporter|hidden-teleporter [capture.ppm]\n",
              stderr);
        return 2;
    }
    atlas = (uint8_t *)malloc(CSB_V22_F31_ATLAS_RGBA_BYTES);
    detail = (uint8_t *)malloc(CSB_V22_F31_ATLAS_RGBA_BYTES);
    if (!atlas || !detail ||
        !source_albedo_atlas(argv[2], argv[3], atlas, atlas_rects) ||
        !csb_v22_fmtowns_estimate_detail_atlas(
            atlas, CSB_V22_F31_ATLAS_RGBA_BYTES, atlas_rects,
            detail, CSB_V22_F31_ATLAS_RGBA_BYTES) ||
        !csb_v22_source_environment_build(
            atlas, CSB_V22_F31_ATLAS_RGBA_BYTES, atlas_rects,
            environment_rgb, CSB_V22_ENV_FLOATS)) {
        fputs("FAIL: cannot decode original material atlas\n", stderr);
        free(atlas);
        free(detail);
        return 1;
    }
    if (csb_v1_dungeon_load_from_file(&dungeon, argv[1]) != 0) {
        fputs("FAIL: cannot load original dungeon\n", stderr);
        return 1;
    }
    party_x = strcmp(argv[4], "entrance") ? 8 : 9;
    party_y = strcmp(argv[4], "entrance") ? 15 : 0;
    direction = strcmp(argv[4], "entrance") ? 3 : 2;
    if (!csb_v22_scene_snapshot_build_with_doors(
            read_source_square, csb_v22_door_vertical_from_dungeon,
            &dungeon, level, party_x, party_y, direction, &snapshot)) {
        fputs("FAIL: source scene is not admitted\n", stderr);
        csb_v1_dungeon_free(&dungeon);
        return 1;
    }
    if (!strcmp(argv[4], "pit") || !strcmp(argv[4], "invisible-pit")) {
        /* These two poses replace the authentic closed D1C door byte with
         * source pit flags for a material-path diagnostic. F31's available
         * startup maps contain no pit; this is not an emulator parity pose. */
        snapshot.cells[3].raw_square = (2 << 5) | 8 |
            (!strcmp(argv[4], "invisible-pit") ? 4 : 0);
        snapshot.cells[3].square_type = 2;
        snapshot.cells[3].door_state = -1;
    }
    if (!strcmp(argv[4], "moving-door")) {
        /* Source door thing is vertical in both F31 editions. Only the
         * state bits change; no live door event is claimed here. */
        snapshot.cells[3].raw_square =
            (snapshot.cells[3].raw_square & ~7) | 3;
        snapshot.cells[3].door_state = 3;
    }
    if (!strcmp(argv[4], "split-door")) {
        /* F31 start maps have only vertical doors. Override the authentic
         * D1C cell's door metadata for a split geometry diagnostic. */
        snapshot.cells[3].raw_square =
            (snapshot.cells[3].raw_square & ~7) | 3;
        snapshot.cells[3].door_state = 3;
        snapshot.cells[3].door_vertical = 0;
    }
    if (!strcmp(argv[4], "destroyed-door")) {
        /* Reuse the authentic F31 D1C door square, changing only the
         * state bits. Source F0111:4301-4302 applies the C15 mask. */
        snapshot.cells[3].raw_square =
            (snapshot.cells[3].raw_square & ~7) | 5;
        snapshot.cells[3].door_state = 5;
    }
    if (!strcmp(argv[4], "side-stair")) {
        /* Use the authentic F31 stair byte (map 0, 6,15) at the D1C cell
         * position and rotate view parity to the source side class. This
         * is a geometry diagnostic, not a recorded game pose. */
        snapshot.cells[3].raw_square = 96;
        snapshot.cells[3].square_type = 3;
        snapshot.cells[3].door_state = -1;
        snapshot.cells[3].door_vertical = -1;
        snapshot.party_direction = 0;
    }
    if (!strcmp(argv[4], "teleporter") ||
        !strcmp(argv[4], "hidden-teleporter")) {
        /* F31 startup maps contain no teleporter. Only the authentic D1C
         * cell position is reused to exercise source item 76 on the GPU. */
        snapshot.cells[3].raw_square = (5 << 5) | 8 |
            (!strcmp(argv[4], "teleporter") ? 4 : 0);
        snapshot.cells[3].square_type = 5;
        snapshot.cells[3].door_state = -1;
        snapshot.cells[3].door_vertical = -1;
    }
    if (!csb_v22_scene_mesh_build(&snapshot, &mesh)) {
        fputs("FAIL: source scene is not admitted\n", stderr);
        csb_v1_dungeon_free(&dungeon);
        return 1;
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "FAIL: SDL video: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_CORE);
    window = SDL_CreateWindow("CSB V2.2 mesh diagnostic", PROBE_WIDTH,
                              PROBE_HEIGHT,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window))) {
        fprintf(stderr, "FAIL: OpenGL context: %s\n", SDL_GetError());
        return 1;
    }
    vertex_shader = compile_shader(GL_VERTEX_SHADER, vertex_source);
    fragment_shader = compile_shader(GL_FRAGMENT_SHADER, fragment_source);
    if (!vertex_shader || !fragment_shader) return 1;
    program = glCreateProgram();
    glAttachShader(program, vertex_shader);
    glAttachShader(program, fragment_shader);
    glLinkProgram(program);
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        fputs("FAIL: GLSL program link\n", stderr);
        return 1;
    }
    display_vertex_shader = compile_shader(GL_VERTEX_SHADER,
                                           display_vertex_source);
    display_fragment_shader = compile_shader(GL_FRAGMENT_SHADER,
                                             display_fragment_source);
    if (!display_vertex_shader || !display_fragment_shader) return 1;
    display_program = glCreateProgram();
    glAttachShader(display_program, display_vertex_shader);
    glAttachShader(display_program, display_fragment_shader);
    glLinkProgram(display_program);
    glGetProgramiv(display_program, GL_LINK_STATUS, &linked);
    if (!linked) {
        fputs("FAIL: GLSL display program link\n", stderr);
        return 1;
    }
    if (!csb_v22_draw_packet_build(&mesh, atlas_rects, &packet)) {
        fputs("FAIL: cannot build V2.2 draw packet\n", stderr);
        return 1;
    }
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 (GLsizeiptr)packet.vertex_count *
                     CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float),
                 packet.vertices, GL_STATIC_DRAW);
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
    glGenTextures(3, texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture[0]);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8,
                 CSB_V22_F31_ATLAS_WIDTH, CSB_V22_F31_ATLAS_HEIGHT,
                 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, texture[2]);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F,
                 CSB_V22_ENV_WIDTH, CSB_V22_ENV_HEIGHT,
                 0, GL_RGB, GL_FLOAT, environment_rgb);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, texture[1]);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                 CSB_V22_F31_ATLAS_WIDTH, CSB_V22_F31_ATLAS_HEIGHT,
                 0, GL_RGBA, GL_UNSIGNED_BYTE, detail);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    free(atlas);
    free(detail);
    /* 90-degree vertical FOV gives the source west door approximately its
     * Hatari viewport width; this is a diagnostic camera, not pixel parity. */
    factor = 1.0f / tanf(1.57079632679f * 0.5f);
    view_projection[0] = factor * PROBE_HEIGHT / PROBE_WIDTH;
    view_projection[5] = factor;
    view_projection[10] = (far_plane + near_plane) /
                          (near_plane - far_plane);
    view_projection[11] = -1.0f;
    view_projection[13] = -0.5f * factor;
    view_projection[14] = 2.0f * far_plane * near_plane /
                          (near_plane - far_plane);
    glGenTextures(1, &hdr_color);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, hdr_color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, PROBE_WIDTH,
                 PROBE_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glGenRenderbuffers(1, &hdr_depth);
    glBindRenderbuffer(GL_RENDERBUFFER, hdr_depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24,
                          PROBE_WIDTH, PROBE_HEIGHT);
    glGenFramebuffers(1, &hdr_framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, hdr_framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, hdr_color, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                              GL_RENDERBUFFER, hdr_depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        fputs("FAIL: HDR framebuffer incomplete\n", stderr);
        return 1;
    }
    glViewport(0, 0, PROBE_WIDTH, PROBE_HEIGHT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glClearColor(0.02f, 0.03f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(program);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture[0]);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, texture[1]);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, texture[2]);
    glUniform1i(glGetUniformLocation(program, "albedo_atlas"), 0);
    glUniform1i(glGetUniformLocation(program, "detail_atlas"), 1);
    glUniform1i(glGetUniformLocation(program, "environment_map"), 2);
    glUniform1f(glGetUniformLocation(program, "ibl_weight"),
                strcmp(argv[4], "door-no-ibl") == 0 ? 0.0f : 1.0f);
    glUniformMatrix4fv(glGetUniformLocation(program, "view_projection"),
                       1, GL_FALSE, view_projection);
    glDrawArrays(GL_TRIANGLES, 0, packet.vertex_count);
    glFinish();
    hdr_pixels = (float *)malloc((size_t)PROBE_WIDTH * PROBE_HEIGHT * 4u *
                                 sizeof(float));
    if (!hdr_pixels) return 1;
    glReadPixels(0, 0, PROBE_WIDTH, PROBE_HEIGHT, GL_RGBA,
                 GL_FLOAT, hdr_pixels);
    for (pixel = 0; pixel < PROBE_WIDTH * PROBE_HEIGHT * 4; ++pixel) {
        if (pixel % 4 != 3 && hdr_pixels[pixel] > peak_radiance)
            peak_radiance = hdr_pixels[pixel];
    }
    free(hdr_pixels);
    if (peak_radiance <= 1.0f) {
        fprintf(stderr, "FAIL: scene did not exercise HDR range (peak %.3f)\n",
                peak_radiance);
        return 1;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glUseProgram(display_program);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, hdr_color);
    glUniform1i(glGetUniformLocation(display_program, "hdr_scene"), 0);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glFinish();
    pixels = (uint8_t *)malloc((size_t)PROBE_WIDTH * PROBE_HEIGHT * 3u);
    if (!pixels) return 1;
    glReadPixels(0, 0, PROBE_WIDTH, PROBE_HEIGHT, GL_RGB,
                 GL_UNSIGNED_BYTE, pixels);
    for (pixel = 0; pixel < PROBE_WIDTH * PROBE_HEIGHT; ++pixel) {
        const uint8_t *rgb = pixels + (size_t)pixel * 3u;
        if (rgb[0] > 15 || rgb[1] > 15 || rgb[2] > 20) ++foreground;
        if (pixel % PROBE_WIDTH != 0 && memcmp(rgb, rgb - 3, 3u) != 0)
            ++detail_transitions;
    }
    if (!strcmp(argv[4], "door")) {
        int x;
        const uint8_t *previous = pixels +
            ((size_t)(PROBE_HEIGHT / 2) * PROBE_WIDTH + 220u) * 3u;
        for (x = 221; x < 420; ++x) {
            const uint8_t *rgb = pixels +
                ((size_t)(PROBE_HEIGHT / 2) * PROBE_WIDTH + (size_t)x) * 3u;
            if (memcmp(rgb, previous, 3u) != 0) ++door_changes;
            previous = rgb;
        }
        if (door_changes < 8) {
            fputs("FAIL: original door texture detail did not reach GPU\n",
                  stderr);
            return 1;
        }
    }
    if (!write_ppm(argc == 6 ? argv[5] : NULL, pixels)) {
        fputs("FAIL: cannot write diagnostic capture\n", stderr);
        return 1;
    }
    printf("CSB V2.2 GL HDR material: quads=%d vertices=%d foreground=%d detail=%d door_changes=%d peak=%.3f GL=%s\n",
           mesh.quad_count, packet.vertex_count, foreground,
           detail_transitions, door_changes, peak_radiance,
           glGetString(GL_VERSION));
    free(pixels);
    glDeleteBuffers(1, &vbo);
    glDeleteTextures(3, texture);
    glDeleteTextures(1, &hdr_color);
    glDeleteRenderbuffers(1, &hdr_depth);
    glDeleteFramebuffers(1, &hdr_framebuffer);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    glDeleteProgram(display_program);
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    glDeleteShader(display_vertex_shader);
    glDeleteShader(display_fragment_shader);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    csb_v1_dungeon_free(&dungeon);
    return foreground > 0 && detail_transitions > 10000 ? 0 : 1;
}
