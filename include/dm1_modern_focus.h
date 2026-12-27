#ifndef DM1_MODERN_FOCUS_H
#define DM1_MODERN_FOCUS_H
#include "dm1_modern_scene.h"

/* Find the nearest in-view creature's eye plane where its geometry has a
 * verified eye classification. Other creatures use their source center.
 * Returns zero if no creature is in view. */
int dm1_modern_creature_focus(const Dm1ModernScene *scene,
                              const Dm1ModernCamera *camera,
                              float *distance, int *verifiedEye);
#endif
