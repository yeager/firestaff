#ifndef FIRESTAFF_M11_NEURAL_NET_H
#define FIRESTAFF_M11_NEURAL_NET_H

#include <stdint.h>

/* Fourfold enlargement with the compact Real-ESRGAN network (SRVGGNetCompact,
 * 64 features, 34 convolutions). The weights are data, converted by
 * tools/convert_realesrgan_weights.py. Nothing here reads or writes game
 * data on disk. */

enum { M11_NEURAL_SCALE = 4, M11_NEURAL_MAX_SIDE = 512 };

typedef struct M11_NeuralNet M11_NeuralNet;

/* NULL when the file is missing, has another size or holds invalid numbers. */
M11_NeuralNet *m11_neural_net_open(const char *path);
void m11_neural_net_close(M11_NeuralNet *net);

/* rgb holds width x height tightly packed pixels, out 16 times as many.
 * cancel may be NULL; a nonzero value stops the work soon. Returns zero
 * without a complete picture on failure or cancellation. */
int m11_neural_net_run(const M11_NeuralNet *net, const uint8_t *rgb,
                       int width, int height, int threads,
                       int (*cancel)(void *), void *cancelContext, uint8_t *out);

#endif
