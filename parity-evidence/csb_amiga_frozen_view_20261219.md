# CSB Amiga frozen view

ReDMCSB `COMMAND.C` C147 clears G0296, draws C006 and presents it
through F0097 with C2. The existing palette-switching mode remains active.
The inventory remains open when it was open before freezing.

The native Amiga path now uses the selected language's C006 text and
the original font and layout. The handoff test checks every viewport
pixel, repeated host repaints and restoration after unfreezing in both
the dungeon and inventory modes.

Local original-media handoff runs passed for A31E, A31M, A33M, A35E
and A35M. The A31E test now selects the Amiga architecture explicitly,
matching the selected edition and checking the AUTO selection separately.
The C014/C015 geometry is checked against the original layout. Original
media was read locally and was not added to Git.

TEXT.C F0046 uses different Y arguments for direct and staged output.
The direct glyph starts at C015.top + row*7. The staged glyph starts
one pixel lower. The indexed raster test covers the direct position.
