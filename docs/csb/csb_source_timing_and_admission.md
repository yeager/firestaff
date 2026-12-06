# CSB timing and teleporter source verification

ReDMCSB `PROJEXPL.C` F0219:755–760 gives Atari S20/S21 a one-tick
projectile delay on every map. Amiga A31/A35 and FM Towns F31 compare the
source map with the party map: one tick when equal, three otherwise.
`MOVESENS.C` F0267:439, 892–898 restores that source map after destination
linking. CSB's actual C49 dispatcher now derives this rule from its admitted
edition before publishing both the C14 clock and successor event.

The structural 64-case dispatcher matrix covers eight admitted variants,
same-map and teleporter crossings, source/destination party-map placement
and both legacy comparison flags. Baseline has 56 clock assertion failures;
the correction passes every case in Release and strict ASan/UBSan.
Destination ownership and C05 bytes are preserved.

The raw inactive F0145 accessor also stopped treating C04 byte 4 as a DB
tag: `DEFS.H`:1311–1337 defines CreatureType there and Cells at byte 5.
Its source test fails 29 assertions against baseline and passes against the
correction in both modes. This accessor has no production caller and does
not implement active-group indirection.

The unused creature-type teleporter whitelist was not an original rule and
has been removed with its tests and unsupported documentation claims.
`GROUP.C` F0202:1524–1533 instead uses wariness, C05 scope and F0139's
target-map creature allowance (`DUNGEON.C`:1050–1079). That rule already
exists in the live C37 path. A new admission/rejection test binds the same
heap-owned dungeon singleton as production and deliberately provides only
two SquareFirstThing slots. It requires source-row compaction before final
destination insertion, with one original physical C04 owner and unchanged
creature type and health. All 16 checks pass baseline and candidate in both
modes; this is preservation evidence, not a newly fixed admission rule.

Existing speed (27 checks), teleporter retention (5), teleporter impact (4)
and retained graphics helpers (16) pass both versions in both modes. No
sanitizer or leak diagnostics appeared. Incremental builds used new objects
and copied archives; 32 protected archives retained their hashes. Candidate
archives no longer export the retired whitelist functions.

These are synthetic source-comparison checks, not original-executable
lockstep or complete campaign evidence. The first borrowed-handle-only
fixture exposed a separate legacy fallback that leaves empty source rows
allocated. Production boot binds the singleton and uses native compaction;
the fallback remains open. Fresh-game allocation of the original 300 spare
SquareFirstThing entries also remains open. Live Grey-Lord encounter
behavior, full RNG/lifetime ownership and ending parity are not established.
These Firestaff corrections do not establish missing ReDMCSB functions.
