#ifndef DM1_AMIGA_FLAT_ADF_ZIP_H
#define DM1_AMIGA_FLAT_ADF_ZIP_H

#include <stddef.h>
#include <stdint.h>

/* Resolve a single ADF member from a bounded, already-resident ZIP. Return 1
 * only for one unambiguous supported member; malformed, unsupported, missing,
 * or ambiguous archives return 0. out_size is the declared uncompressed ADF
 * size and is bounded to the maximum supported floppy image size. */
int dm1_amiga_flat_adf_zip_find_single_member(
    const uint8_t *zip, size_t zip_size,
    char *out_name, size_t out_name_size, size_t *out_size);

#endif
