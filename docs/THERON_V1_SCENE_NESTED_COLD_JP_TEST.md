# Nested cold JP scene test

The authenticated JP BIN/ISO test starts with the verified boot
profile and world, initializes the display, and enters the cold
startup schedule. Its $4190 callback enters $4200, where the
real initializer updates the live RNG and stage owner.

The stage initializer leaves the modeled busy byte set. At the
source $CC9A/$CD8C branch, the draw-gate helper clears $2DF9
before the $50AF call. The test applies that returned byte to the
stage owner. The $C807 adapter rejects the draw before the clear.
The caller then supplies the cold trace's $CE07 continuation,
with zero $2957 and $2CFB inputs. The map scan between these
boundaries is not executed by this test.

The test compares the ordered VWR stream and final VDC state
against the direct draw helper. It checks the later $CE55 flag
update, allocator mode lifetime, explicit IRQ ticks, and separate
startup timer wait. It does not publish a frame or claim a full
source execution schedule.

Run the Python test with the compiled C test binary as its first
argument and private FIRESTAFF_THERON_TRACK02_JP_RAW or
FIRESTAFF_THERON_TRACK02_JP_ISO set. Missing media returns 77.
