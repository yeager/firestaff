#ifndef NEXUS_V1_SH2_TRIG_H
#define NEXUS_V1_SH2_TRIG_H

#include <stddef.h>
#include <stdint.h>

/* Retail DM.BIN contains the signed big-endian cosine table used by the
 * SH-2 routines at 0x06087424 and 0x06087450. Angles wrap at 16 bits.
 * The caller supplies the original file and owns its storage. */
#define NEXUS_V1_SH2_TRIG_OFFSET ((size_t)0x7745c)
#define NEXUS_V1_SH2_TRIG_WORDS ((size_t)2049)

int nexus_v1_sh2_trig(const uint8_t *dm_bin, size_t size, uint16_t angle,
                      int32_t *cosine, int32_t *sine);

/* Apply the horizontal displacement producer at 0x0601ac24 to a
 * source-coordinate position. Scale is signed 16.16. The vertical word
 * is preserved and the horizontal additions wrap at 32 bits. The caller
 * owns collision, input timing and the position's lifetime. */
int nexus_v1_sh2_move_horizontal(const uint8_t *dm_bin, size_t size,
    uint16_t angle, int32_t scale, int32_t position[3]);

/* Execute the placement vector at 0x0601974e. The source multiplies
 * the signed scale by each trig value, extracts the fixed product, then
 * shifts it six bits. This preserves the source's intermediate rounding.
 * The vertical component is unchanged. */
int nexus_v1_sh2_move_scaled_horizontal(const uint8_t *dm_bin, size_t size,
    uint16_t angle, int32_t scale, int32_t position[3]);

/* The scene routine at 0x060426a4 interpolates a separate table and
 * writes cosine, sine, sine to the SCU DSP data port. Values have 16
 * fractional bits. The caller must supply the original DM.BIN. */
#define NEXUS_V1_SH2_DSP_TRIG_OFFSET ((size_t)0x3273c)
#define NEXUS_V1_SH2_DSP_TRIG_PAIRS ((size_t)129)
int nexus_v1_sh2_dsp_trig(const uint8_t *dm_bin, size_t size, uint16_t angle,
                          int32_t *cosine, int32_t *sine);

#endif
