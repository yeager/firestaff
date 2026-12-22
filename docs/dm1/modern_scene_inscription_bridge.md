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
a turn. The existing unreadable-inscription receipt exposes one draw's text
index, graphic index, destination rectangle, transparent palette index, and
palette map. It does not expose an ordered per-cell pixel/alpha image. The
final indexed source framebuffer has already mixed the wall, floor,
ornaments, and items.

`M11_GameView_GetDm1ViewportInscriptionDrawFrameReceipt` now publishes the
latest source frame's party pose and up to 19 actual inscription draws as
`(mapX,mapY,textStringIndex,viewWallIndex)`. It resets with each viewport
draw and marks overflow, so a future Modern visibility decision can fail
closed if the source frame is missing or incomplete. It does not change the
current Modern guard.

A read-only bridge should publish each source inscription draw with its map
cell and face, source visit order, text index, destination rectangle, and
bounded post-palette RGBA pixels plus alpha from the in-memory GRAPHICS.DAT
slot. The Modern CPU scene can then place a decal only when that receipt
matches a visible wall face. This needs a source draw fixture that proves the
bitmap and placement at the same party pose before enabling the Hall view.
The current host keeps the classic fallback because `0xc86b` owns real
source pixels; no synthetic plaque or disk extraction is used.
