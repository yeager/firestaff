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
