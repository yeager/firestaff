#ifndef FIRESTAFF_M11_NEURAL_VIEW_H
#define FIRESTAFF_M11_NEURAL_VIEW_H

#include <stdint.h>

/* The dungeon view for the REAL-ESRGAN scaling filter of V2.1. A background
 * thread enlarges each new view. Finished views stay in memory only. */

enum { M11_NEURAL_VIEW_W = 224, M11_NEURAL_VIEW_H = 136,
       M11_NEURAL_VIEW_OUT_W = M11_NEURAL_VIEW_W * 4,
       M11_NEURAL_VIEW_OUT_H = M11_NEURAL_VIEW_H * 4,
       M11_NEURAL_VIEW_BYTES = M11_NEURAL_VIEW_W * M11_NEURAL_VIEW_H * 3 };

/* Writes the picture for one view, tightly packed RGB, four times as large.
 * Returns 2 when it is finished. Until then it returns 1: parts that did not
 * change since the last finished view keep that picture, and the rest shows
 * the smooth enlargement of the Modern HUD. Returns 0, without a picture,
 * when the weights or memory are missing. Main thread only. */
int M11_NeuralView_Draw(const uint8_t *rgb, uint8_t *out);

/* One once after a view was finished, so that it can be shown. */
int M11_NeuralView_TakeFinished(void);

/* Waits for the current view. For tests and timing. */
int M11_NeuralView_Wait(unsigned milliseconds);

/* Stops the thread and frees all memory. Drawing starts it again. */
void M11_NeuralView_Close(void);

/* The finished picture for one view or part of a view, without the thread. */
struct M11_NeuralNet;
int m11_neural_view_enlarge(const struct M11_NeuralNet *net, const uint8_t *rgb,
                            int width, int height, int threads,
                            int (*cancel)(void *), void *context, uint8_t *out);

#endif
