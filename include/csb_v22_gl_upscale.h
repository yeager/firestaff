#ifndef FIRESTAFF_CSB_V22_GL_UPSCALE_H
#define FIRESTAFF_CSB_V22_GL_UPSCALE_H

/* Standalone OpenGL 3.3 pass for display-encoded RGBA8 world textures.
 * The current context owns all resources. Source and result use the same GL
 * row orientation. No readback, SDL renderer, or viewport activation occurs. */
typedef struct CSB_V22_GLUpscale {
    void *state;
} CSB_V22_GLUpscale;

/* Open into a zero-initialized object with a current GL context. */
int csb_v22_gl_upscale_open(CSB_V22_GLUpscale *pass);

/* Source is a borrowed GL_TEXTURE_2D RGBA8 texture. Both dimensions must
 * match its storage; output dimensions must be at least the source size.
 * The returned texture is owned by the pass and remains valid until resize
 * or close. Do not bind the result across resize/close. Never pass the result
 * back as source. Zero indicates rejection or GL allocation failure. */
unsigned int csb_v22_gl_upscale_draw(CSB_V22_GLUpscale *pass,
    unsigned int source, int source_width, int source_height,
    int output_width, int output_height);

/* Close before destroying the current context. */
void csb_v22_gl_upscale_close(CSB_V22_GLUpscale *pass);

#endif
