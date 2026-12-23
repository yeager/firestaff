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

`M11_GameView_CopyDm1FloorItemProjectedIndexed` applies the recorded F0129
scale, G2031 depth palette, F0130 mirror, and F0791 transparent key to a
caller-owned rectangle. The same ST12 source item derives a 20×8 rectangle
with 63 opaque indexed pixels and FNV-1a `c9056d5c`; the original-media test
locks that result. The presentation receipt supplies its source destination
`(72,120)`. This is the F0115 object pass material, not proof that those
pixels survive every later F0128 layer. The controlled pose's completed
framebuffer did not contain same-index pixels at those rectangle coordinates,
so final object ownership and a Modern camera-space placement are still
unresolved. Modern continues to use its neutral placeholder or classic
fallback according to the existing guard.
