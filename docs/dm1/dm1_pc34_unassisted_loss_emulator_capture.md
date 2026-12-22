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
C006 pixel oracle. A matched physical Firestaff SDL C006 frame and exact
original internal party/tick/cursor transcript remain open. The existing
Firestaff original-media monster test verifies C006/C005 through headless
Draw/present acknowledgements, so it cannot close that physical-frame gap.
ReDMCSB `ENDGAME.C F0320/F0444` supplies the source function sequence.
The pinned PCRECOMP probe of the packed original `DM.EXE` decodes only DOS
setup code; its unpacked `FIRES` analysis has not mapped F0320/C006 offsets.
No PCRECOMP function correspondence is claimed from that static output.
