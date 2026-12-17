# Cold CD recovery

The recovery step handles the $E9CA reset sequence, the simple $E20B
error outcomes and the $EC73 restart through $F318 restoration of
$F8–$FF. It executes one source instruction per call using the live bus.
The caller owns clock advancement, interrupts and device progression.

RESUME leaves $EC62 or $EC6B for the finish owner. BOUNDARY stops at
$E213 for the complex error dispatcher or $EC0B for restarted command
initialization. These paths require further source support.

The tests exercise the reset delay, carry-based return, saved
zero-page restoration and the complex-error boundary using scripted
ports. The source verifier checks the original firmware windows and
accepts an explicit path or FIRESTAFF_THERON_SYSCARD3_RAW.
