# Public PC34 projectile art receipt

The frame-local C2900 draw list now snapshots each completed PC34 projectile
blit after its live C14 slot and source cell are assigned. It retains source
draw order and the original single last-draw receipt. The per-draw RGBA copy
rejects overflow, short buffers and a changed party tuple or tick. The
original-media Arrow flight verifies the first list entry against the
established G455 projected-pixel checksum. The 64-draw, 512 KiB limits are
fail-closed; a simultaneous multi-projectile viewport has not been verified.

The opt-in `m11_dm1_pc34_public_projectile_art_audit` follows the unchanged
original-media Hall, CHANI, first-door, first-Mummy route to tick 447. It
then opens the normal inventory panel, takes CHANI's original armour Thing
`0x9827` from slot 2, closes the panel, and throws it through the ordinary
viewport pointer route. The item leaves inventory and the hand and becomes
one live C14 projectile in pool slot 0, at map 1 `(6,0,cell2)`, associated
with the same Thing `0x9827`. No projectile, item, party, AI or map state is
staged by the test. This diagnostic mode bypasses only the two preexisting
Hall plate and hurt-audio assertions used by the T447 art probes.

At tick 448, F0115 C2900/F0142 resolves the projectile to thrown-object
material graphic 523, source rectangle `(39,68) 54×13`, mirror 0, transparent
index 10. The read-only projected RGBA receipt copies 438 opaque pixels;
all 438 have identical RGB in the final Classic frame. The presented VGA
bank-16 palette checksum is `a74b609b`. Source owner is C14 slot 0 on
map 1 `(6,0)`. This is one authenticated pose and item, not a general
projectile-art or animation claim. DOSBox-X has not been synchronized to
this throw. The live Modern gate remains closed.

The native bitmap is copied with the same nearest-neighbor and flip rules
as `M11_AssetLoader_BlitScaled`/`BlitScaledMirror`; ReDMCSB `DUNVIEW.C`
F0115:5635–5900 and F0142/G0209 own the material selection, and
`VIDEODRV.C` F8161/F8151 presents the indexed result through VGA bank 16.

## Test-only Modern scene placement

The opt-in `m11_dm1_pc34_public_projectile_modern_scene_probe` places the
copied G523 RGBA at its authenticated rectangle in a 448×272 CPU Modern
scene. The same pose also includes source Mummy G613, button G315, and floor
Scroll G500 sprites as separate scene primitives. The projectile has 1,752
expected opaque output pixels after 2× scaling; all 1,752 match the Modern
material mask, with zero mismatches. Mummy, button and final-visible Scroll
masks also have zero mismatches (button 240 pixels, Scroll 16). The projectile
and Mummy opaque masks do not overlap at this pose. All 1,752 projectile
pixels correspond to the 438 source pixels that match final Classic RGB.
The tone-mapped Modern projectile differs by 37.979/255 mean absolute RGB;
a test-only source-color pass after tone mapping restores every projectile
pixel to final Classic RGB. Warm four-primitive CPU render measured 11.212 ms
at 448×272 in this fixture. This does not establish full-scene color parity,
GPU timing, or other projectile poses. No live Modern binding was enabled.
