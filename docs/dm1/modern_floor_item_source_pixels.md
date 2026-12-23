# Read-only F0115 floor-item pixels

`M11_GameView_CopyDm1FloorItemSourceIndexed` copies the decoded GRAPHICS.DAT
bitmap selected by the latest real F0115 floor-item presentation receipt. It
requires the matching live view and returns the original indexed pixels, size,
and transparent color. The caller owns the copy. Source palette, F0129 scale,
mirror, destination geometry, and draw order remain in the existing F0115
receipt; this API does not claim that a bitmap alone reproduces final art.

The original-media test uses the unchanged source item Thing `0x6892` at map 0
`(2,11)`, viewed from controlled party pose `(1,11,E)`. Source F0115 selects
graphic 388, a 32×13 indexed bitmap with transparent index 10, and draws a
20×8 destination at `(72,120)`. The test verifies a successful bounded copy,
the source dimensions/key, and rejection of an undersized destination buffer.
It runs in the existing real-media presentation CTest. No gameplay or Modern
admission path consumes the copy yet. A future bridge must match the Thing and
final F0115 placement before attaching RGBA art to a Modern primitive.

`M11_GameView_CopyDm1FloorItemProjectedIndexed` copies the source-selected
projected rectangle. PC34 uses F0129's Q6 scale, G2031 palette, F0130 mirror,
and F0791 transparent key. The tested ST12 item instead uses MEDIA009 G0218
coordinates, F0132's Q16 sampling, an edition-specific palette, and a
full-width X origin of zero. It must not be reconstructed with PC34 F0129.
The read-only bridge records the actual F0132 writes as they occur.

ST12 Thing `0x6892` produces a 20×8 rectangle with 66 opaque indexed pixels
and FNV-1a `06454f1f`; the original-media test locks that result. Its F0132
presentation receipt gives destination `(72,120)`. A read-only transport
receipt sees all 66 pixel values immediately after F0132 and at the end of
F0128. The next step, `dm1_viewport_3d_present_pc34`, copies the 224×136
viewport through ReDMCSB VIDEODRV.C F8161/F8151 with color-index offset
`0x10`, so all 66 final pixels match `0x10 | sourceIndex` at the same
coordinates. The prior raw indexed comparison reported zero matches because
it omitted this deliberate palette bank; it was not evidence of overpaint.
The focused real-media test checks all three stages and the banked result.

The transport receipt also binds this draw to source Thing `0x6892`, map 0
cell `(2,11)`, absolute cell 1, and graphic 388. A test-only differential
oracle renders the same in-memory source world twice after changing only
graphic 388's nontransparent decoded pixels to two distinct colors, then
restores the original bitmap. All 66 final banked pixels follow both changed
materials at the recorded destination. This proves the item write owns those
final pixels at this controlled pose, even if a later draw could have written
the original same index by coincidence. Gameplay records are untouched.

The 2D F0132 rectangle and absolute cell are now source-owned, but they do
not establish a matching Modern 3D billboard size or orientation.
`M11_GameView_CopyDm1Media009ItemProjectedRgba` now copies the projected
rectangle through the active original RGB8 palette's entries 16..31, with
alpha zero at F0132's transparent index 10. The real-media test compares
every opaque RGBA pixel against the completed banked framebuffer and checks
buffer bounds. This is a caller-owned presentation copy; it does not change
the indexed source page.

At the controlled pose, the current Modern camera (`448×272`, horizontal
FOV `1.10`) and generic item placement `(2.72,11.28)` project the item center
about six preview pixels left of source F0132's doubled center. Matching this
one source rectangle would require a view-specific width, height, vertical
offset, and a slight in-cell position adjustment. Those values do not follow
from an original 3D object transform. A second original-media corridor pose
`(1,13,N)` draws the same Thing `0x6892` at source `(210,105)` with `14×6`
pixels and 39 opaque samples, versus `(72,120)`, `20×8`, and 66 samples at
`(1,11,E)`. The original source uses discrete G0218 view-square geometry;
one continuous billboard size cannot reproduce both rectangles exactly.

A bounded census of source corridor poses at `x=0..7`, `y=7..15`, in all four
directions found only those two poses where F0132 selected Thing `0x6892`.
Both have
sensor Thing `0x4c3f` at `(3,9)` inside the Modern guard's diagonal view cone,
where its current occlusion predicate intentionally returns visible. The
focused original-media test locks the second pose and sensor record. No
unguarded live pose was established for this item, so no Modern art binding
is enabled; the neutral placeholder or classic fallback remains in place.
