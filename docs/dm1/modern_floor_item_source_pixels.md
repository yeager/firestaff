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
