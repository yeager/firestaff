# F31J inscription wrapping

ReDMCSB TEXT.C F0646 records the position and width before a space.
On overflow it returns that position and resumes after the space, even
when the space was the first character and the returned width is zero.
DUNVIEW.C F0107 skips drawing zero-width lines and advances the line index.
The host inscription raster now preserves that empty line and continues.

The focused inscription presentation test covers a leading-space wrap
and compares the subsequent rows against the same text rendered with the
original F31J C695/M653 font from CJDATA/GRAPHICS.DAT. Both checks fail
with the previous implementation and pass with the fix. The narrow
synthetic plaque exercises the source behavior; this does not establish
that a shipped inscription uses that exact text and width. Emulator
framebuffer parity for this case remains unverified.
