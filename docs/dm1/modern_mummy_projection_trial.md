# First-Mummy Modern projection trial

The public original-PC34 route reaches T447 at map 1 `(6,0,S)`. The classic
F0115 receipt identifies C04 Thing `0x10a9` in `(6,1)`, graphic 613, and a
source rectangle `(80,62) 64×82` in the 320×200 page. Its bank-16 projected
copy has 1,880 opaque pixels, all 1,880 matching the final Firestaff Classic
frame at that tick.

`dm1_modern_source_creature_from_pc34_rect` inverts the Modern 448×272
perspective for a source-owned creature rectangle. A test-only T447 trial
places a synthetic opaque 64×82 sprite one world unit ahead of the party.
The CPU renderer produces material-6 pixels in exactly `(160,58)..(287,221)`,
128×164 pixels, matching the expected 2× source rectangle. Twenty warm
448×272 CPU renders averaged 11.8 ms in a Release build on this host. This
is an empty corridor with synthetic opaque pixels, not the public Mummy art
or a full live-scene frame budget.

The trial was not enabled in the host. A fresh same-tick source visibility
probe found no final F0107 wall-sensor contribution at T447, but the open
front door's button in `(6,1)` contributes 46 final viewport pixels in
`(163,77)..(170,89)`. A Modern frame without that button would omit source
content. The existing Classic fallback remains for this pose and every
other unsupported creature pose. A synchronized DOSBox-X creature mask
comparison also remains open.

Source ownership: ReDMCSB `DUNVIEW.C` F0115 selects the creature bitmap and
G0221/G0222 depth palette; `VIDEODRV.C` F8161/F8151 presents the 4-bit
viewport through VGA bank 16. The projection trial changes no source state,
creature timing, gameplay, or live presentation.
