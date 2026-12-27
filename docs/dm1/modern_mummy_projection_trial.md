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

## Test-only original-media sprite trial

`m11_dm1_pc34_first_monster_modern_art_probe` now follows the public route
with the unchanged PC34 archive, then stops at T447. It bypasses two
preexisting, unrelated HoC plate and hurt-audio assertions only in this
explicit probe mode; the normal combat test path retains them. It draws the
classic frame, validates C04 owner `0x10a9` and graphic 613, and copies the
actual bank-16 projected RGBA. All 1,880 source opaque pixels match the final
Classic frame. A separate 448×272 CPU Modern scene uses that same RGBA and
the inverse source rectangle projection: its material-6 mask has exactly
7,520 pixels, four per source opaque pixel, with zero mask mismatches. The
Mummy rectangle x80..143 does not overlap the 46 final source button pixels
at x163..170, but the Modern fixture does not yet draw that button.

The Modern tone-mapped sprite has mean absolute RGB error 28.559/255 against
the doubled Classic RGBA; physically based scene lighting changes its color.
Twenty warm CPU scene renders averaged 11.046 ms in this focused test. This
excludes full host composition, the real map's walls and doors, GPU work, and
frame pacing. No Modern HUD frame or synchronized DOSBox-X pose was compared.
The live host remains on Classic fallback at T447.

## Test-only T447 Mummy and button composite

The opt-in composite probe adds original G315 door-button pixels to the same
public T447 Modern CPU scene as the Mummy. The authenticated map1 `(6,1)`
DoorThing `0x0014` is open (`0x98`), vertical, and has `button=1`. F0110
places G315's 16×19 C10-masked bitmap at native screen `(163,71)`; 60 source
pixels are opaque and all 60 match their final Classic bank-16 indices.

At 448×272, the combined scene has exactly **7,520** Mummy material pixels
and **240** button material pixels, with zero mismatches against the doubled
source alpha masks. Their rectangles do not overlap. Reversing primitive
submission order changes zero material IDs. The source-color Mummy overlay
still changes only its own 7,520 pixels. Twenty warm combined CPU scene
renders averaged about **11.0 ms** in the local Release run; this is not a
full host frame time. The button fixture validates alpha and source placement;
its PBR color has not been compared to the final Classic button RGB.

The same T447 source frame reports a floor-item blit, graphic 500, destination
`(110,99)` 17×3, with one pixel changed at that draw step. The Mummy source
alpha covers 44 of its 51 destination pixels, leaving seven potentially
visible. The source door receipt has three frame blits and no panel; the
wall-sensor receipt is valid with zero entries. These item and door-frame
paths, plus full wall and HUD composition, remain unverified in the combined
Modern scene. The live host eligibility guard remains closed.

## Post-tone source-color experiment

A fixture-only pass copies the source Mummy's RGB to the 2× Modern viewport
after tone mapping, using the authenticated RGBA alpha as its mask. At T447,
all 7,520 doubled source pixels then match their source RGB exactly; no pixel
outside that alpha mask changes, and the material/depth mask remains exact.
Without this pass, the lit and tone-mapped sprite has RGB MAE 28.559/255
against the source. One thousand warm overlay repetitions averaged 0.0049 ms
per pass; the 20-frame CPU scene average was 11.142 ms in that run. These are
focused CPU measurements without full host composition.

The pass is deliberately test-only. It preserves source art colors while the
rest of the scene remains PBR, so the creature itself no longer responds to
scene lighting after tone mapping. That is a useful parity option, not an AAA
material solution. The live host remains Classic while the test-only button,
item, door frame, walls, and HUD lack a validated combined host frame.

## T447 source floor item behind the Mummy

The original PC34 F0115 receipt at this public tick identifies Scroll Thing
`0xdc1d` in map 1 `(6,3)`, absolute cell 3. It projects graphic 500 to
`(110,99)` at 17×3. `M11_GameView_CopyDm1FloorItemProjectedRgba` returns the
matching caller-owned bitmap. Forty-two of its 51 samples are opaque.

A test-only differential oracle changes only decoded G500's nontransparent
pixels to two distinct source indices, draws the same live world twice, and
restores the original bitmap. Four projected pixels follow both marker
colors in the final indexed source frame. The other **38** are covered by
opaque pixels of the source Mummy. A final redraw after restoration is
byte-identical to the original source frame. The unchanged archive and
public route establish Thing ownership without a gameplay edit.

Adding that copied 17×3 RGBA bitmap at the source rectangle to the test-only
Modern CPU scene yields **16** visible material pixels at 448×272, exactly
four per source-owned final pixel. The Mummy and button masks remain exact;
reversing primitive submission order changes zero material IDs. Twenty
warm combined CPU renders averaged about **11.1 ms** locally, excluding HUD
composition and present. The host still falls back to Classic because the
open door's three source frame blits and the full wall/HUD composition have
not been established in the Modern scene.
