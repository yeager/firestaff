# Theron native BAT initialization

The JP $6D:D868 and US $6D:D8A3 routines start at byte offset
$10 of the eight-byte records preceding the surface descriptors.
They load each record through $D8A2 (JP) or $D8DD (US), draw it
and advance by eight bytes until a zero tile word. Entries 2 through
12 are drawn in order. Entry 1 is skipped. The source then waits at
$4526 (JP) or $452C (US), writes VDC registers SOUR=$0000,
DESR=$0640 and LENR=$063F, waits again, and draws entry 0 with
its destination high byte increased by $19.

Each record begins with the tile word, encoded destination, tile
width and tile height. The destination low byte is the BAT column
and the high byte is the row. The drawing routine converts that
to a 64-word BAT row and increments the tile word in row-major
order. The trailing word identifies the associated drawing surface.
The zero tile after entry 12 terminates the source loop.

The native adapter retains the authenticated source records and
exposes the initial writes, DMA setup and final writes separately.
The caller owns both wait boundaries, DMA cycles and interrupt
acknowledgement. The copy must complete before the final writes.
The adapter does not establish a gameplay trigger or live scene
selection.

The original JP and US Track 02 MD5s and instruction spans are
checked by the source regression. The optional authenticated JP
frame 4300 VRAM check compares all initialized rectangles and the
shifted first rectangle. An isolated cold trace observed the source
VWR loop at $6D:D8F4 during frame 4225. The frame 4300 VRAM
SHA-256 is
6d640c063dfb0cdf0c767d650fb80b87d358fc43ef42064218eb5d33b6768f69.

The production scene asset bundle retains the authenticated BAT records
for all four supported images. It also retains the ordinary object
selector tables for JP, with an explicit readiness flag. Retention does
not establish when the runtime should start the device sequence.
