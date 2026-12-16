# Scene drawing gates after $A097

At $A1A9 the JP and US code clears $287F..$2896 to six repetitions
of FF 00 00 00 using an overlapping forward TII. The caller owns the
subsequent $43AB/$43AE, bank mapping and $C1DF operations. This
projection resumes at the first scene command after those operations.

JP $A1DF..$A254 and US $A1ED..$A262 contain fourteen ordered calls
to $AFE8 and $B06B respectively. Each has six inline bytes. The first
word points to a predicate in $A01B..$A096. A zero return advances
over the inline data. A nonzero return loads the two camera offsets
and patches the drawing entry before calling the camera transform,
$5527/$5529, and the selected entry. The adapter exposes the next
nonzero predicate, its source drawing entry, and the camera target
and runtime tile from the current world. The caller advances the
cursor after each completed draw and supplies the then-live RAM.

The authenticated reader checks both regional dispatch routines,
all predicate bytes, the clear prefix, and the fourteen call sites.
The world must retain the matching Track 02 source receipt. The
adapter does not execute the $5527/$5529 tile processing, write
scratch RAM, draw pixels, or deliver IRQs. In particular, the reported
tile is the camera target's map byte, not the result of the entire
drawing routine. The caller owns these operations and the continuation
after the last command.

The optional C test uses authentic JP/US BIN and ISO media. It executes
the predicate bytecode in a small independent interpreter across all
zero/nonzero combinations of the eleven input bytes, compares command
order and target projections, checks buffer clearing and rejects a
mismatched world identity. Set any of FIRESTAFF_THERON_TRACK02_JP_RAW,
FIRESTAFF_THERON_TRACK02_JP_ISO, FIRESTAFF_THERON_TRACK02_RAW or
FIRESTAFF_THERON_TRACK02_US_ISO. With none staged it exits 77.
