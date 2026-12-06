# Off-party movement and source process state

## Source behavior

ReDMCSB `GROUP.C` F0209:1908–1943 handles a group on another map before
looking up ACTIVE_GROUP. It draws one RANDOM4, calls F0202 with FALSE and
uses F0267 for an admitted move. It queues C37 even when movement is blocked.
Freeze Life, F0179 aspect updates and F0206 facing writes belong elsewhere.
MEDIA002 uses max(10, MovementTicks*2); MEDIA240 uses
max(abs(groupMap-partyMap)*16, MovementTicks*2).

F0202/F0139 also preserve original BUG0_67: the numeric G0380 current-group
identity can be stale. The implementation uses bounded source-data reads,
explicit native word order and an authenticated addressing policy rather
than an old host pointer or a remembered creature Type. The 20-hash DM1
registry binds timing, addressing and endian independently. Unsupported
identities fail admission; known PC-9801/X68000 metadata does not enable
those launcher routes.

GROUP.C:15 and F0209:1997 own G0380's process lifetime. Its numeric THING
and write phase survive same-program M11 pool replacement; they are not
serialized into original saves or revalidated against the old allocation.
G0385/G0386 fluxcage flags/count likewise retain their source history:
actual party-map movement tests publish their changes, and cold-map tests
can inherit them. The real party producer, crossing out of the map and
subsequent C37 consumer are covered together.

## Runtime integration

The early branch stages bounded map/thing/event mutations and commits only
admitted movement and projectile ownership. Complete bounded floor chains
replace the old 64-node cutoff for this path. Raw/free/cyclic owners reject
before the movement RNG. M11 binds the policy from authenticated graphics
and retains the process receipt across its existing pool-adoption boundary.

Transient World and Dungeon fields change the in-memory C ABI. Rebuild all
consumers together; do not combine older objects with these headers. Original
wire/hash layouts remain separate. This does not implement a native physical
C4/ACTIVE/C15 provider or complete original-save parity.

## Evidence and limits

The original coherent C7 cohort passes 256 registered cases in Release and
ASan/UBSan. The combined C7 plus moved-explosion sensor fix passes 265 selected
registered cases against those immutable C7 archives, with the candidate
M10/sensor translation units and correctly rebuilt tests that embed M10.
Release-archive overlay units use O0; the sanitizer overlay uses O1 with
address/undefined sanitizers and stack-use-after-return checks. Source,
archive and executable hashes remain unchanged through the tests.

No whole CTest case skips. The existing original-save fixture runs its
synthetic checks but internally skips four optional original-media branches
on the build host; those branches provide no original-save evidence.
The 74 public test registrations preserve the earlier statements, and the
renamed sources compile and pass separately together with the existing
16-control explosion movement test. The original-pool media executable
compiles but is not registered as a synthetic unit pass.

A local original EN PC34 public-input replay of the combined runtime reaches
Creature Cavern Gold, Room Of The Gem Gold and the Ra key. It then loses IAIDO
at tick22157, map2(16,0,E), against group68. The replay now skips optional Vi
preparation for an actually healthy champion and can use a real Katana SLASH
against an adjacent weak remnant; no stats, pose, timer or RNG are installed.
Actual misses remain misses. Media, executable and source hashes are unchanged.
This is a failed full campaign with a longer proven prefix, not completion.

Still open: complete campaign survival, all source AI/Chaos paths, native
C4/ACTIVE/C15 integration, original uninitialized-storage byte parity and the
full Firestaff/FUSE-to-rendered-and-audible-ending route. These controls do not
establish every admitted edition's complete game or presentation parity.

## Later public controller continuation (2026-12-06)

The T22157 boundary above belongs to the original integration controller.
The later [Time route and food continuation](dm1_pc34_public_time_and_worm_food.md)
uses the same public engine with genuine luring and source-validated food
lifetimes. It reaches the prisoner release, establishes real Worm sight contact and
completes the northern lure. The later route stops at T26492 behind resident36. Full campaign and ending remain open.
