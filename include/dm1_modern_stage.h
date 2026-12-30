#ifndef DM1_MODERN_STAGE_H
#define DM1_MODERN_STAGE_H

/* Development timers for one Modern DM1 frame. Each mark charges the time
 * since the previous mark to name, a string literal. Marks cost one branch
 * while the timers are off, which is the default. While they are on, the
 * OpenGL renderer waits for the graphics card at each of its marks, so the
 * steps add up to more than an ordinary frame. */
#ifdef __cplusplus
extern "C" {
#endif

extern int dm1_modern_stage_enabled;
void dm1_modern_stage_reset(int enabled);
void dm1_modern_stage_add(const char *name);
/* The step at index in order of first use, or NULL after the last one. */
const char *dm1_modern_stage_get(int index,double *milliseconds,int *marks);

static inline void dm1_modern_stage(const char *name)
{
    if(dm1_modern_stage_enabled)dm1_modern_stage_add(name);
}

#ifdef __cplusplus
}
#endif
#endif
