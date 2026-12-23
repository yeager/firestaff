# DM1 Modern inscription bridge: Hall source audit

At the original-media party pose `(map0,4,14,S)`, the Modern prefilter sees
wall TextString thing `0xc86b` on square `(5,17)` (`0x11`). ReDMCSB
`DUNGEON.C` F0172/F0174 selects wall TextStrings as inscription ornaments;
`DUNVIEW.C` F0107 draws their near or distant presentation. Firestaff's
source viewport follows those rules in `m11_game_view.c`.

The debug ornament log for this pose names ornaments at `(3,16)` and
`(5,15)`, but does not name `(5,17)`. That log is incomplete visibility
evidence: a read-only receipt added at the actual F0107 draw sites proves
that `0xc86b` **is drawn** at the scroll pose. A focused original-PC34-media
test also checks a drawn side/depth inscription and clears the receipt after
a turn.

`M11_GameView_GetDm1ViewportInscriptionDrawFrameReceipt` now publishes the
latest source frame's party pose and up to 19 actual inscription draws as
`(mapX,mapY,textStringIndex,viewWallIndex)`. It resets with each viewport
draw and marks overflow, so a future Modern visibility decision can fail
closed if the source frame is missing or incomplete. It does not change the
current Modern guard.

`M11_GameView_CopyDm1ViewportInscriptionIndexedMaterial` now copies up to
64×64 post-depth-map source indices and the C10 alpha mask from F0791's
actual in-memory GRAPHICS.DAT blit. A draw larger than this bound, a second
blit, or a readable front inscription has no material available and must
fall back. The source display palette is applied later; the material keeps
indexed colors and its depth palette map, not an invented RGB conversion.
The original-media Hall fixture locks draw order 0, view index 2, graphic
260, source destination `(24,71)` at 39×20, transparent index 10, palette map
`00c3430639ab0102`, and indexed/alpha FNV-1a `b32d35b7` (184 opaque,
596 transparent pixels).

This handoff identifies the bitmap and its 2D source destination, but no
validated mapping from the 2D F0107 rectangle to the Modern wall face's UV
coordinates exists yet. The host therefore keeps the classic fallback at
the Hall scroll. No synthetic plaque, disk extraction, or gameplay change
is used.
