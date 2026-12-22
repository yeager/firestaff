# PC34 unassisted first-Mummy loss capture

A bounded Firestaff original-media diagnostic followed the public Hall route
from `test_m11_dm1_pc34_first_monster_combat_real.c`, recruited CHANI, opened
the first door, and let original Mummy169 attack with no HP or shield writes.
At map1 `(6,0,S)`, CHANI HP was 31 at T448, 5 at T478, and zero at T524;
Mummy169 retained HP20. Two unrelated test-only visual/audio assertions
were bypassed for this diagnostic without changing route inputs or world state.
The temporary test edit was restored.

The same public key/click sequence was driven in DOSBox-X 2026.08.02 against
the unchanged local DOS English 3.4 archive (`DM -vv -sn -pm`). The first
350 ms/key run reached a different live corridor state; 700 ms/key reached
the mirror, recruited CHANI, opened the first door, and reached the Mummy.
A dense local X11 host capture then observed CHANI's skull/death frame,
the black **The End** C006 frame for six successive roughly 0.7-second
capture intervals, and the credits C005 frame afterward. Fixed wall-clock
captures varied across runs; 40 seconds could still show a live Mummy while
50 seconds could already show credits. The private stage and images are in
ignored `.codex-scratch/dm1-loss-*` paths and are not committed.

This establishes a public-input original-binary loss route and an original
C006 pixel oracle. The existing Firestaff original-media monster test verifies
C006/C005 through headless Draw/present acknowledgements; the physical SDL
comparison below checks the actual presented page.
ReDMCSB `ENDGAME.C F0320/F0444` supplies the source function sequence.
The pinned PCRECOMP probe of the packed original `DM.EXE` decodes only DOS
setup code; its unpacked `FIRES` analysis has not mapped F0320/C006 offsets.
No PCRECOMP function correspondence is claimed from that static output.

## Physical SDL Original PC34 comparison

The same public Hall, CHANI recruitment, door, and first-Mummy inputs were
replayed in the 640×400 SDL window with `--presentation-mode v1` and the
explicit original `Dungeon-Master_DOS_EN_Version-34.zip`. Xvfb required
setting X input focus on Firestaff: the game loop pauses its source clock when
`SDL_WINDOW_INPUT_FOCUS` is clear. A clean runtime probe reached map 1
`(6,0,S)`, one champion, and CHANI died from the Mummy at T442. The source
F0444 phase then advanced 0→2→3, showing C006 THE END and C005 credits.

Launching from the parent media directory had selected a playable PC34
installation but failed the verified VGA hold-clock package-root gate. Its
F0444 phase was -1 after death. That run does not establish a visual defect.
The explicit archive has top-level `DATA/GRAPHICS.DAT`, `DM.EXE`, and `VGA`,
and its hold clock advanced through F0444.

The original DOSBox-X C006 320×200 page and SDL page downsampled by nearest
neighbor each contain 319 white pixels on black. Original white bounds are
`(120,93)–(199,106)`; Firestaff before the layout fix drew them at
`(120,95)–(199,108)`. Shifting only the Firestaff graphic up two pixels gives
**0/64,000 differing RGB pixels**. Source `ENDGAME.C:450` blits I34E C006 into
`C005_ZONE_SCREEN_CENTERED_DIALOG`. Original `GRAPHICS.DAT` layout-696 record
5 is a type-10 centered child of the 320×200 screen, placing the 80×14 image
at `(120,93)`. `ENDGAME.C:453` uses `DATA.C` G0012
`(120,199,95,108)` for the separate Atari path. The PC34 helper and the
physical loss renderer previously used that Atari Y coordinate. The private
DOSBox-X and SDL captures remain under ignored `.codex-scratch` paths.

After both PC34 blit paths used `(120,93)`, the same physical replay produced
two consecutive C006 frames with **0/64,000 differing RGB pixels** against
the DOSBox-X C006 page. The full black page and white graphic match. C005
credits appear in both runs, but their shown color phases have not yet been
matched; this C006 comparison does not certify credits palette parity.
