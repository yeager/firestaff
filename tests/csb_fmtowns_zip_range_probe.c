#include "csb_v1_fmtowns_cd.h"
#include "firestaff_zip_extract.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

/* Exercise the same CUE-to-ZIP range handoff used by the CSB audio reader.
 * The Python caller supplies the independently parsed image member name and
 * hashes stdout without retaining the audio. */
int main(int argc, char **argv)
{
    CSB_V1_FmtownsCddaLayout layout;
    const CSB_V1_FmtownsCddaTrack *track = NULL;
    uint8_t *cue = NULL, *pcm = NULL;
    size_t cue_size = 0, pcm_size = 0;
    uint64_t offset, length;
    unsigned long number;
    char *end;
    int result = 1;

    if (argc != 4) return 2;
    number = strtoul(argv[3], &end, 10);
    if (*end || number < 2 || number > 31) return 2;
#ifdef _WIN32
    if (_setmode(_fileno(stdout), _O_BINARY) == -1) return 1;
#endif
    if (firestaff_zip_extract_by_suffix(argv[1], ".cue", &cue, &cue_size) ||
        !cue || cue_size == 0 || cue_size > 65536 ||
        csb_v1_fmtowns_cdda_parse_cue((const char *)cue, cue_size, &layout) ||
        !layout.valid || layout.track_count != CSB_FMTOWNS_CD_CDDA_TRACK_COUNT)
        goto done;
    for (int i = 0; i < layout.track_count; ++i) {
        if (layout.tracks[i].track_number == number) {
            track = &layout.tracks[i];
            break;
        }
    }
    if (!track) goto done;
    offset = (uint64_t)track->start_sector * CSB_FMTOWNS_CD_RAW_SECTOR_SIZE;
    length = (uint64_t)track->sector_count * CSB_FMTOWNS_CD_RAW_SECTOR_SIZE;
    if (length > SIZE_MAX ||
        firestaff_zip_extract_range_by_name(argv[1], argv[2], offset,
                                            (size_t)length, &pcm, &pcm_size) ||
        !pcm || !pcm_size || pcm_size % CSB_FMTOWNS_CD_RAW_SECTOR_SIZE)
        goto done;
    if (fwrite(pcm, 1, pcm_size, stdout) == pcm_size && fflush(stdout) == 0)
        result = 0;
done:
    free(cue);
    free(pcm);
    return result;
}
