#ifndef FIRESTAFF_CSB_V1_NEW_ADVENTURE_PC34_COMPAT_H
#define FIRESTAFF_CSB_V1_NEW_ADVENTURE_PC34_COMPAT_H

/* "Make New Adventure" from the Atari ST and Amiga CSB Utility Disk: takes the
 * party of a saved prison game into MINI.DAT, the main dungeon.
 * ReDMCSB CEDT006.C C13_COMMAND_MAKE_NEW_ADVENTURE; CEDTINCI.C F7090. */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    CSB_V1_NEW_ADVENTURE_OK = 0,
    CSB_V1_NEW_ADVENTURE_ERR_ARGUMENT = -1,
    CSB_V1_NEW_ADVENTURE_ERR_SOURCE = -2,    /* not an Atari ST/Amiga save */
    CSB_V1_NEW_ADVENTURE_ERR_NOT_PRISON = -3,/* already in the main dungeon */
    CSB_V1_NEW_ADVENTURE_ERR_NO_MINI = -4,   /* no original MINI.DAT found */
    CSB_V1_NEW_ADVENTURE_ERR_BUILD = -5,
    CSB_V1_NEW_ADVENTURE_ERR_WRITE = -6
} CSB_V1_NewAdventureResult;

/* Build the new save in memory. Both inputs must be complete native saves of
 * the same platform. The caller frees *out_bytes. */
CSB_V1_NewAdventureResult csb_v1_new_adventure_build_pc34(
    const uint8_t *source, size_t source_size,
    const uint8_t *mini, size_t mini_size, uint32_t random_seed,
    uint8_t **out_bytes, size_t *out_size);

/* 1 when the file is an Atari ST or Amiga save of the prison with a party. */
int csb_v1_new_adventure_source_ready_pc34(const char *source_path);

/* DEFS.H platform of an Atari ST (1) or Amiga (3) CSB save, 0 otherwise. */
int csb_v1_new_adventure_save_platform_pc34(const char *path);

/* Pick a free "firestaff-csb-adventure.sav" name beside the source save. The
 * source itself is never changed. */
int csb_v1_new_adventure_destination_pc34(const char *source_path,
                                          char *out, size_t out_size);

/* Find the matching MINI.DAT below data_dir (loose, in a disk image or in an
 * archive) and write the new save to destination_path, replacing it only once
 * it is complete. language: 0 English, 1 French, 2 German; other editions are
 * used when the wanted one is missing. */
CSB_V1_NewAdventureResult csb_v1_new_adventure_create_file_pc34(
    const char *data_dir, const char *source_path,
    const char *destination_path, int language, uint32_t random_seed);

#ifdef __cplusplus
}
#endif

#endif
