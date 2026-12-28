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

## C29 danger reaction movement cadence

ReDMCSB `GROUP.C` F0209:1955–1960, 2040–2044 and 2168–2184
uses byte-wrapped elapsed time since the active group's last move. A
non-archenemy C29 with a legal direction cannot move until half its
MovementTicks have elapsed. If the interval has not elapsed, lines
2217–2226 consume the M004 draw and return without moving or scheduling
another behavior update. The CSB bridge now applies that check before
the F0267 move. The existing immobile sentinel is normalized to 100 as
in the source.

The F31E/J original-dungeon regression uses an original group square
with a clear west neighbor and a private copy containing a controlled
Mummy. It checks immediate deferral at byte wrap and movement at the
half-tick boundary, including the deferred RNG state. Both editions
fail against the previous runtime and pass with the correction. This
does not establish the full C30 or archenemy escape paths or a natural
timed encounter.

## C30 reaction entry RNG ownership

ReDMCSB `GROUP.C` F0209:1998–2003 computes F0228 before its
reaction switch. `PROJEXPL.C` F0228:1231–1253 consumes M006
even for an axis-aligned party. The C30 bridge now performs that
entry calculation before its attack/flee early return or visibility
gate, preserving the shared random stream. C29 uses the same entry calculation.

The original F31E/J regression controls an attacking group on an
original dungeon square with the party on the same axis. It checks
one entry draw, unchanged group linkage and no C37. Both editions fail
against baseline and pass with the fix. Existing C30 route tests and
the full focused runtime accumulator pass. This does not establish
natural projectile encounter timing or full F0209 parity.

## C29 reaction entry random state

F0209 computes F0228 at GROUP.C:2000 before selecting a C29 danger
direction. The C29 bridge now executes that calculation on the shared
random stream before its escape direction and cadence checks.

The original F31E/J controlled group cadence test checks the entry draw
and deferred RNG state at byte wrap, plus movement at the half-tick
boundary. Both editions fail against baseline and pass after the change.
The focused runtime accumulator passes. Natural encounter timing and
other F0209 event types remain outside this correction.

## C30 visible-party escape cadence

ReDMCSB `GROUP.C` F0209:2027–2044 and 2168–2184 applies the
half-MovementTicks cadence after a visible-party C30 passes both
random gates. A non-archenemy with a legal direction can be too
early to move. Lines 2217–2226 still consume M004 and may turn the
group when that draw is zero or the visible party is within smell
range. No C37 is scheduled on that return.

The CSB bridge now handles this bounded visible-party case before
moving. Original F31E/J dungeon tests control a single Mummy on an
original group square, test both turning outcomes at byte wrap and
verify movement at the half-tick boundary. Both editions fail against
baseline and pass with the fix. First-gate-zero, archenemy and
blocked-direction cases remain outside this correction. Natural
projectile encounters have not been compared.

## C30 party-blocked escape

ReDMCSB `GROUP.C` F0202:1536 and F0209:2188–2196 distinguish
a party-blocked candidate from ordinary blocked terrain. A C30 group
that can attack enters C6 immediately using the F0228 party direction,
after deleting its prior group events. The CSB bridge now handles this
case before considering movement cadence. C29 continues to scan past
the party.

The controlled original F31E/J regression places a single Mummy beside
the party on an original group square and forces the source C30 escape
direction toward the party. Both editions fail against baseline and
pass after the correction, including the C6 state and one creature
follow-up event. The focused runtime accumulator passes. Naturally
timed impacts and unsupported terrain interactions remain unverified.

## Party-blocked reaction target

ReDMCSB `GROUP.C` F0202:1536 and F0209:2188–2197 set the active
group's target to the party when a legal candidate is blocked by the
party and the attack branch is not taken. The CSB bridge now publishes
that target before continuing its direction scan.

The original F31E/J regression controls a C29 on a real group square,
forces its first candidate toward the adjacent party and checks the
retarget without moving or scheduling C37. Both editions fail against
baseline and pass with the correction. The focused runtime accumulator
passes. This checks ordinary corridor admission, not every terrain
or teleporter interaction.

## C37 fully blocked wander

ReDMCSB `GROUP.C` F0209:2153–2184 and 2217–2226 continues
through the facing fallback when a wandering group cannot move and
cannot see the party. The M004 gate is evaluated even though the
zero visible distance then permits facing, and another M004 chooses
the direction for F0206. The CSB bridge now performs this fallback
for non-archenemy C0 groups with no adjacent party.

The controlled original F31E/J regression uses a real group square,
with its four ordinary neighboring corridors changed to walls in
private memory. It checks facing, random state, unchanged linkage
and a follow-up event. Both editions fail on baseline and pass
after the correction. Adjacent-party attack handling and archenemy
double moves remain outside this correction.

## C37 wander blocked by the party

ReDMCSB `GROUP.C` F0209:2188–2196 enters C6 when a wandering
group's attempted step is blocked by the party and the creature can
attack. The source uses the F0228 party direction and does not delete
events for C37. The CSB bridge now handles this before the movement
cadence check.

The controlled original F31E/J regression uses a real group square,
a Ruster with zero smell range facing away from the adjacent party,
and a forced westward wander. It checks C6, the target and one
creature follow-up event. Both editions fail against baseline and
pass after the correction. The focused runtime accumulator passes.
Other behavior states and special terrain remain outside this test.

## C37 deferred wander facing

ReDMCSB `GROUP.C` F0209:2180–2184,2217–2221 marks a
legal but premature move with elapsed time -1. The source then
consumes the M004 facing gate and calls F0206 with the selected
candidate direction. The CSB random-wander path now turns before
scheduling its remaining cadence.

The original F31E/J regression controls a Ruster on a real group
square with the party outside its facing and smell range. It checks
unchanged linkage and LastMoveTime, the F0205 quarter-turn result,
and shared random state. Both editions fail against baseline and
pass after the correction. The focused runtime accumulator passes.
Scent-directed and archenemy deferrals remain outside this fix.

## C37 deferred scent-directed facing

ReDMCSB `GROUP.C` F0209:2150–2184,2217–2221 applies the same
facing fallback to a legal scent-directed move deferred by cadence.
The non-archenemy CSB bridge now consumes the M004 gate and calls
F0206 with the selected direction before scheduling the remaining
cadence.

The controlled original F31E/J regression uses a Mummy on a real
group square, facing away from the adjacent party. F0201 selects
a legal secondary step after the party blocks the direct step.
The test checks the requested facing, F0205 quarter-turn and
unchanged linkage and LastMoveTime. Both editions fail against
baseline and pass after the correction. The focused runtime
accumulator passes. Historical scent and archenemy paths remain
outside this verification.

## C37 scent barrier admission

ReDMCSB `GROUP.C` F0209:2150–2152,2263–2267 disables
imaginary-barrier traversal for F0201 scent directions. The secondary
probe's boolean expression short-circuits, so it consumes no M005
draw. The CSB bridge now uses the same false flag for every scent
probe without that draw.

The original F31E/J regression controls a Mummy on a real group
square, with the party behind it and imaginary fake walls on both
secondary steps. The other step is a solid wall. Both editions fail
against baseline and pass after the correction. The focused runtime
accumulator passes. This tests controlled terrain and does not
establish natural scent-history behavior.

## C37 fully blocked scent facing

ReDMCSB `GROUP.C` F0209:2217–2221 evaluates M004 when
F0201 finds no scent step and the party is invisible. The elapsed
time comparison then selects a fresh random facing for F0206.
The CSB bridge previously faced the primary scent direction.
It now preserves both random draws and uses the fresh direction.

Controlled original F31E/J Mummy regressions at map 1 (17,6)
check the requested facing, random state, and unchanged location.
Both fail against the previous runtime and pass after the change.
The focused runtime accumulator passes. These checks do not prove
natural scent-history generation or archenemy behavior.
