# Theron live scene gate ownership

The $A1DF/$A1ED command sequence calls $AFE8/$B06B with inline
predicate, camera offsets and drawing entry. The wrapper uses $5981 to
save the previous $01/$02 pointer and patch its predicate JSR. On a
false predicate $59A3 advances the inline pointer and restores the
previous pointer. On a true predicate the wrapper retains the raw return,
patches the draw JSR, clears $271D, sets $271E=$DF and runs $506A.
The adapter stops before $B022/$B0A5 calls $5527/$5529.

The live work RAM must alias MPR1, and MPR2=$68, MPR5=$70 and MPR6=$69
must be mapped. The caller supplies a matching world pose and live
$40/$41/$3F. The source-owned code operands must be writable. The
adapter applies the wrapper's RAM and operand effects. CPU flags, stack
and interrupt timing remain with the caller.

After $5527 returns, the patched $B025/$B0A8 JSR calls the selected
drawing entry. The object bridge supports entries at gate indices 5–7
and checks the live JSR and raw gate return before delegating to the
object entry. The caller must execute $5527 and handle other drawing
entries. After the draw returns to $B028/$B0AB, the owner advances and
restores the pointer through the $59A3 behavior. The caller resumes the
gate scan at the returned cursor.

The optional `FIRESTAFF_THERON_GATE_OWNER_TRACE` test reads a private
cold JP instrumented Mednafen trace. The verified `plain.log` SHA-256 is
`74624a643afcdb50d7e904e67ab0edcb4fdb8dd6f2b48cc859cc15c29787b96f`.
Check the hash before use. Six calls cover the three object gates twice.
The test compares captured RAM except the CPU stack, mapped banks and
self-modifying operands at $B022 and the next gate boundary. It checks
the object bridge at the captured $B025 boundary against direct object
entry execution. The independent object entry trace test covers the
renderer internals. A source-derived test also exercises skipped gates.
JP/US BIN/ISO source authentication is checked. The trace covers JP only.
Private media and traces are not included in the repository.
