# PC34 F0115 cross-lane draw order

ReDMCSB `DUNVIEW.C:F0115`, lines 4567–4584, processes each ordered view cell:
floor objects, creatures, then projectiles. It repeats that order for the next
cell. A global projectile-over-creature-over-floor priority can therefore
misclassify opaque overlap between different cells.

The PC34 same-frame receipts now stamp each completed floor, creature, and
projectile draw with one increasing sequence. Modern compares each rendered
sprite material with the highest-sequence opaque source draw at that pixel.
Missing or duplicate sequence data, source-mask disagreement, and the existing
unsupported visual states still fall back to Classic. GPU disagreement gets
the existing CPU retry before Classic fallback.

The authenticated first-Mummy T447 source frame produced four floor draws
with sequences 1–4 and one Mummy draw with sequence 5. Their opaque masks
overlap at 77 source pixels. The original-media live Modern capture remained
admitted, with unchanged static RGB MAE 49.181/255 and unchanged HUD. The
focused floor receipt and occlusion test also passed. This pose proves the
floor-before-creature case; it does not itself exhibit a later-cell floor
covering an earlier creature, or a projectile cross-lane overlap. Those
cases remain subject to the same sequence and exact-mask admission checks.
The original-media two-projectile route verifies increasing projectile draw
sequences. Three original-data wall/dynamic poses remain admitted on both CPU
and hidden OpenGL with zero source-mask mismatches.
