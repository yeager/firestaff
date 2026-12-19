# CSB Amiga frozen view

ReDMCSB `COMMAND.C` C147 clears G0296, draws C006 and presents it
through F0097 with C2. The existing palette-switching mode remains active.
The inventory remains open when it was open before freezing.

The native Amiga path now uses the selected language's C006 text and
the original font and layout. The handoff test checks every viewport
pixel, repeated host repaints and restoration after unfreezing in both
the dungeon and inventory modes.

Local original-media runs passed for A31M, A33M, A35M and A35E. The
A31E handoff test failed to open the game before reaching the freeze
checks. A31E freeze parity therefore remains unverified. Original
media was read locally and was not added to Git.
