# F31J utility save-disk prompt

Selecting Chaos Strikes Back in Tsugaru with no FD0 mounted displays the
save-disk request with OK and Cancel. CEDTDATA.C G2242 identifies the
G disk-needed template, G7061 supplies the choices, and CEDT016.C
F7244/F7246 substitutes the device path. CEDT023.C G2282_[1] supplies
the A: drive path. G2259 defines the two mouse regions.

The original UTILJ P3 message and choice spans are verified before
rendering. The focused test accepts local UTILJ.EXP and FMT_FNT.ROM
paths, or the FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR and
FIRESTAFF_FMTOWNS_FONT_ROM environment variables. It checks the
640x400 indexed raster hash and rejects a modified source span.

The reference Tsugaru capture was 640x480 with the utility surface
at (0,40). The rendered surface matched 255,992 of 256,000 RGB pixels.
The remaining eight pixels belonged to the pointer at the crop edge.
No original media, ROM or capture is included.

The host maps an absent save slot to an unavailable save medium. It
does not emulate physical floppy insertion or distinguish an inserted
empty disk from an absent disk. OK rechecks the host slot and Cancel
returns to source selection. Other utility editions are unchanged.

An additional Tsugaru run with no FD0 selected CSB, clicked OK, then
RETRY on the missing-file dialog. RETRY restored the save-disk prompt.
Cancel on either dialog restored the source chooser. The host now repeats
the prompt when RETRY finds no slot. With the pointer excluded, the
chooser and repeated prompt matched their initial captures.

The missing-file dialog comparison also found the Cancel label shifted
eight pixels left because its terminating zero was counted in the text
width. Bounded label measurement now stops at the terminator. The
corrected 640x400 raster matched 255,992 of 256,000 RGB pixels after OK,
with only the eight pointer pixels differing. The focused original-media
test checks the indexed raster hash for both dialogs. The M11 handoff
test covers the input transitions, but requires the integrated build.

Tsugaru captures paused approximately 60 ms after pressing OK and Cancel
show the selected button inverted. F7072 calls F7248/F0698 on the
selected box, and F7244 waits five vertical blanks before restoring the
dialog. Both reconstructed highlighted surfaces matched all 256,000 RGB
pixels in those captures. M11 now holds the selection for five VBlanks
and ignores additional clicks during the wait. The focused test checks
both highlighted indexed rasters and rejects invalid choices.

The F7243 missing-file RETRY capture paused approximately 60 ms after
the press also matched the reconstructed highlighted surface at all
256,000 RGB pixels. F7243 waits five VBlanks before continuing either
RETRY or CANCEL. M11 now preserves the selected box and ignores input
during that wait. Both choices have original-media indexed-raster
regressions. The CANCEL highlight follows the same source operation
and geometry and has not been separately captured.
