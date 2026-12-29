#ifndef FIRESTAFF_AMBIENT_LAYER_M11_H
#define FIRESTAFF_AMBIENT_LAYER_M11_H

/*
 * ambient_layer_m11 — optional ambient sound layer driven by room
 * context.
 *
 * The main loop passes the context from M11_GameView_GetAmbientContext to
 * M11_Ambient_SetContext, then calls M11_Ambient_Tick. The layer resolves
 * a user-supplied file for the context and loops it on its own SDL3
 * stream, beside the SFX/music streams. A missing or unsupported file is
 * silent (no crash, no synthesis). Firestaff ships no ambient audio.
 *
 * Supported files: <dir>/underground.wav, combat.wav and quiet.wav, in any
 * encoding SDL_LoadWAV decodes (integer or float PCM, mu-law, A-law, MS
 * ADPCM, IMA ADPCM), up to 64 MiB. OGG, MP3 and FLAC are not supported.
 *
 * Source: no ReDMCSB equivalent — Firestaff audio extra. Default mode
 * is disabled, so V1 launches stay bit-identical to the original.
 */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    M11_AMBIENT_CONTEXT_NONE        = 0,
    M11_AMBIENT_CONTEXT_UNDERGROUND = 1, /* ordinary play in the dungeon */
    M11_AMBIENT_CONTEXT_COMBAT      = 2, /* a creature attacked recently */
    M11_AMBIENT_CONTEXT_QUIET       = 3, /* the party is resting */
    M11_AMBIENT_CONTEXT_COUNT
};

/* Stable English label for the given context (0..3). */
const char* M11_Ambient_GetContextLabel(int context);

/* Enable / disable the ambient layer at runtime. enabled is 0 or 1;
 * volume is 0..100 (percent). Defaults: enabled=0, volume=40. */
void M11_Ambient_SetEnabled(int enabled);
int  M11_Ambient_GetEnabled(void);
void M11_Ambient_SetVolume(int volumePercent);
int  M11_Ambient_GetVolume(void);

/* Set the active gameplay context. The implementation re-resolves the
 * ambient file path for the new context. context is clamped to a valid
 * range; NONE = no track. */
void M11_Ambient_SetContext(int context);
int  M11_Ambient_GetContext(void);

/* Read back the currently resolved ambient file path (UTF-8, NUL
 * terminated). Returns a pointer to the static internal buffer, never
 * NULL. Empty string means no track is currently selected (either the
 * layer is off, context is NONE, or no asset was found on disk). */
const char* M11_Ambient_GetActivePath(void);

/* Override the directory the resolver probes. Defaults to
 * ~/.firestaff/ambient. dirPath may be NULL/empty to reset to the
 * default. */
void M11_Ambient_SetDirectory(const char* dirPath);
const char* M11_Ambient_GetDirectory(void);

/* Write the context's base filename without an extension ("underground"
 * etc.) into outName, returning 1 on success. */
int M11_Ambient_ResolveContextName(int context, char* outName, int outSize);

/* Master gain (0..1) applied on top of the ambient volume. */
void M11_Ambient_SetHostGain(float gain);

/* Hold the loop at its current position while the host is paused. */
void M11_Ambient_SetPaused(int paused);

/* Apply pending enable, volume, context and pause changes. Call once per
 * frame from the main loop; an unchanged state does no file or SDL work. */
void M11_Ambient_Tick(void);

/* Leave the current context and release the stream and its samples now. */
void M11_Ambient_Stop(void);

/* 1 while a loop is running on an open device stream. */
int  M11_Ambient_IsPlaying(void);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_AMBIENT_LAYER_M11_H */
