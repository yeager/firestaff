# Public first-Mummy visibility audit

The unchanged DOS PC34 English 3.4 archive has SHA-256
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33`.
A prior public-input DOSBox-X capture shows the first Mummy in
`dm1-map2-trace/.codex-scratch/dm1-loss-dosbox-46s/viewport_224x136/04_loss_original_viewport_224x136.png`
(SHA-256 `b5145b03a0de45e76393a7ed741b5c514eaf3fcf708f60bdd5370ee5fe9dbd40`).
The private capture remains ignored and is not copied into the repository.

A diagnostic replay of the public HoC, CHANI, first-door, first-Mummy route
used `test_m11_dm1_pc34_first_monster_combat_real.c`. Two unrelated existing
HoC plate and hurt-audio assertions failed before the encounter, so this
**diagnostic only** bypassed those assertions. The test modifications were
restored after capture; the original-media archive and route inputs did not
change. At T447, the party was at map 1 `(6,0,S)`. The real C04 owner was
`0x10a9` in `(6,1)`. The last classic creature receipt selected graphic 613
at absolute framebuffer rectangle `(80,62) 64×82`. Its projected copy had
1,880 opaque pixels. The initial comparison matched only 189 because the
projected RGBA helper used raw palette bank 0 while ReDMCSB `VIDEODRV.C`
F8161/F8151 presents C007 through VGA bank 16. After correcting that helper,
all 1,880 opaque pixels match the final classic frame at the same coordinates.
No later source draw changes the creature pixels in this measured pose.

The diagnostic Classic 224×136 viewport has private SHA-256
`ca9ff177f3046dfc0013bf377ec14f96b703fce0c93953e0e298304435c8d17a`.
Compared with the earlier DOSBox-X screenshot, 30,185 of 30,464 RGB pixels
differed and mean absolute RGB error was 128.58/255. These captures are **not
synchronized** to the same source tick or creature aspect; their palette and
creature pose visibly differ. The number is a rejection signal, not a
same-state parity measurement. The live Modern sensor gate remains in place.

Next, capture both renderers at the same game tick and source Aspect, then
identify the final creature draw after F0115 overdraw before admitting a
Modern sprite. The corrected last-blit receipt is a final visible-mask oracle for this
Firestaff Classic T447 pose. The unsynchronized DOSBox-X capture still does
not establish original-binary parity for that pose.
