/* Diagnostic GPU draw of source-derived CSB V2.2 geometry with mean albedo
 * from original FM Towns images. This is not the playable renderer. */
#define GL_GLEXT_PROTOTYPES
#include <SDL3/SDL.h>
#include <GL/gl.h>
#include <GL/glext.h>

#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v22_scene_snapshot.h"
#include "csb_v22_scene_mesh.h"
#include "csb_v22_fmtowns_material.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROBE_WIDTH 640
#define PROBE_HEIGHT 400
#define FLOATS_PER_VERTEX 6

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

static int source_mean_colors(const char *graphics_path,
                              const char *executable_path,
                              float colors[4][3])
{
    uint8_t *graphics, *executable;
    uint8_t palette[256][3];
    CSB_V22_MaterialPixel *pixels;
    size_t graphics_size = 0, executable_size = 0;
    int surface;
    graphics = read_bounded(graphics_path, &graphics_size);
    executable = read_bounded(executable_path, &executable_size);
    pixels = (CSB_V22_MaterialPixel *)malloc(
        224u * 136u * sizeof(CSB_V22_MaterialPixel));
    if (!graphics || !executable || !pixels ||
        !csb_v22_fmtowns_base_palette_rgb6(
            executable, executable_size, 0, palette)) {
        free(graphics); free(executable); free(pixels);
        return 0;
    }
    for (surface = 0; surface < 4; ++surface) {
        int width, height, channel;
        size_t index, count;
        if (!csb_v22_fmtowns_material_from_graphics(
                graphics, graphics_size, (CSB_V22_F31Surface)surface,
                palette, pixels, 224u * 136u, &width, &height)) {
            free(graphics); free(executable); free(pixels);
            return 0;
        }
        count = (size_t)width * height;
        for (channel = 0; channel < 3; ++channel) {
            float sum = 0.0f;
            for (index = 0; index < count; ++index)
                sum += pixels[index].albedo_linear[channel];
            colors[surface][channel] = sum / (float)count;
        }
    }
    free(graphics); free(executable); free(pixels);
    return 1;
}

static void surface_color(CSB_V22_MeshSurface surface,
                          const float colors[4][3], float color[3])
{
    int family = 2;
    if (surface == CSB_V22_MESH_FLOOR ||
        surface == CSB_V22_MESH_STAIR_TREAD) family = 0;
    if (surface == CSB_V22_MESH_CEILING) family = 1;
    if (surface == CSB_V22_MESH_DOOR) family = 3;
    memcpy(color, colors[family], sizeof(colors[0]));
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
        "layout(location=1) in vec3 debug_color;\n"
        "out vec3 color; uniform mat4 view_projection;\n"
        "void main(){color=debug_color;"
        "gl_Position=view_projection*vec4(position,1.0);}\n";
    static const char *fragment_source =
        "#version 330 core\n"
        "in vec3 color; out vec4 result;\n"
        "void main(){result=vec4(pow(max(color,vec3(0)),"
        "vec3(1.0/2.2)),1.0);}\n";
    static const int triangles[6] = {0, 1, 2, 0, 2, 3};
    CSB_V1_DungeonData dungeon;
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneMesh mesh;
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    GLuint vertex_shader, fragment_shader, program, vao, vbo;
    float vertices[CSB_V22_SCENE_MESH_MAX_QUADS * 6 * FLOATS_PER_VERTEX];
    float view_projection[16] = {0};
    float material_colors[4][3];
    uint8_t *pixels;
    int level = 0, party_x, party_y, direction;
    int floats = 0, quad, pixel, foreground = 0;
    float factor, near_plane = 0.05f, far_plane = 10.0f;
    GLint linked = 0;

    if (argc < 5 || argc > 6 ||
        (strcmp(argv[4], "entrance") && strcmp(argv[4], "door"))) {
        fputs("usage: probe original-DUNGEON.DAT original-GRAPHICS.DAT original-CHTW.EXP entrance|door [capture.ppm]\n",
              stderr);
        return 2;
    }
    if (!source_mean_colors(argv[2], argv[3], material_colors)) {
        fputs("FAIL: cannot decode original material colors\n", stderr);
        return 1;
    }
    if (csb_v1_dungeon_load_from_file(&dungeon, argv[1]) != 0) {
        fputs("FAIL: cannot load original dungeon\n", stderr);
        return 1;
    }
    party_x = !strcmp(argv[4], "door") ? 8 : 9;
    party_y = !strcmp(argv[4], "door") ? 15 : 0;
    direction = !strcmp(argv[4], "door") ? 3 : 2;
    if (!csb_v22_scene_snapshot_build(read_source_square, &dungeon, level,
                                       party_x, party_y, direction, &snapshot) ||
        !csb_v22_scene_mesh_build(&snapshot, &mesh)) {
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
    for (quad = 0; quad < mesh.quad_count; ++quad) {
        float color[3];
        int triangle_vertex;
        surface_color(mesh.quads[quad].surface, material_colors, color);
        for (triangle_vertex = 0; triangle_vertex < 6; ++triangle_vertex) {
            const CSB_V22_MeshVertex *v =
                &mesh.quads[quad].vertices[triangles[triangle_vertex]];
            vertices[floats++] = v->x;
            vertices[floats++] = v->y;
            vertices[floats++] = v->z;
            vertices[floats++] = color[0];
            vertices[floats++] = color[1];
            vertices[floats++] = color[2];
        }
    }
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)floats * sizeof(float),
                 vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          FLOATS_PER_VERTEX * sizeof(float), NULL);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          FLOATS_PER_VERTEX * sizeof(float),
                          (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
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
    glViewport(0, 0, PROBE_WIDTH, PROBE_HEIGHT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glClearColor(0.02f, 0.03f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(program);
    glUniformMatrix4fv(glGetUniformLocation(program, "view_projection"),
                       1, GL_FALSE, view_projection);
    glDrawArrays(GL_TRIANGLES, 0, floats / FLOATS_PER_VERTEX);
    glFinish();
    pixels = (uint8_t *)malloc((size_t)PROBE_WIDTH * PROBE_HEIGHT * 3u);
    if (!pixels) return 1;
    glReadPixels(0, 0, PROBE_WIDTH, PROBE_HEIGHT, GL_RGB,
                 GL_UNSIGNED_BYTE, pixels);
    for (pixel = 0; pixel < PROBE_WIDTH * PROBE_HEIGHT; ++pixel) {
        const uint8_t *rgb = pixels + (size_t)pixel * 3u;
        if (rgb[0] > 15 || rgb[1] > 15 || rgb[2] > 20) ++foreground;
    }
    if (!strcmp(argv[4], "door")) {
        const uint8_t *center = pixels +
            ((size_t)(PROBE_HEIGHT / 2) * PROBE_WIDTH +
             PROBE_WIDTH / 2) * 3u;
        int channel;
        for (channel = 0; channel < 3; ++channel) {
            int expected = (int)(255.0f * powf(material_colors[3][channel],
                                                1.0f / 2.2f) + 0.5f);
            if (abs((int)center[channel] - expected) > 3) {
                fprintf(stderr, "FAIL: source door albedo did not reach GPU center (%d != %d)\n",
                        (int)center[channel], expected);
                return 1;
            }
        }
    }
    if (!write_ppm(argc == 6 ? argv[5] : NULL, pixels)) {
        fputs("FAIL: cannot write diagnostic capture\n", stderr);
        return 1;
    }
    printf("CSB V2.2 GL source material: quads=%d vertices=%d foreground=%d GL=%s\n",
           mesh.quad_count, floats / FLOATS_PER_VERTEX, foreground,
           glGetString(GL_VERSION));
    free(pixels);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    csb_v1_dungeon_free(&dungeon);
    return foreground > 0 ? 0 : 1;
}
