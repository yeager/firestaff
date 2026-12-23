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
presentation receipt gives destination `(72,120)`. After the complete host
frame, zero of those 66 opaque pixels match the indexed framebuffer at that
rectangle. This demonstrates that the F0132 material receipt alone does not
prove final visibility; later source composition or coordinate transport
replaces its apparent destination. A per-pixel final writer or exact copy
chain is still needed before deriving a Modern camera-space placement.
Modern retains its existing neutral placeholder or classic fallback.
