#ifndef FIRESTAFF_CSB_V22_SCENE_SOURCE_ATARI_H
#define FIRESTAFF_CSB_V22_SCENE_SOURCE_ATARI_H

#include "csb_v22_scene_source.h"

/* Fill the source from an Atari ST 2.0 or 2.1 GRAPHICS.DAT. */
int csb_v22_scene_source_atari(const uint8_t *bytes, size_t size,
                               CSB_V22_SceneSource *source);

#endif
