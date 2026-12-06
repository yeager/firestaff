# Public PC34 Time route and Worm food provenance

Reviewed 2026-12-06. These original-media Firestaff checks exercise the
public M10/M11 engine with actual player commands. Native event/provider
experiments are not linked into these binaries. Full campaign and ending
verification remain open.

## Real-input continuation

The earlier public controller attacks Trolin group68 after the Ra key and
loses IAIDO at tick 22157. The revised player tactic makes actual sight/smell
contact at `(18,1)`, keeps observed distance close enough for following, leads
the living group through the northern corridor and the original TP30 loop,
then returns around the group to the Gold route. A bounded 512-decision policy
waits the real movement gate before each fresh path census, rejects current
monster owners and verifies TP30's raw/typed fields before using its tile.
It neither places monsters nor changes health, random state or event time.

Actual contact occurs at tick 22030; group68 commits to `(17,4)` at tick 22332.
The northern passage succeeds at tick 22385 with party HP 53/60/40. Existing
Star1462, pit, source mechanism and living-group ownership checks remain.
The fourth Gold and actual map3 descent then pass, followed by the first
supply floor, first Gold, Teowand and the real western food route.

## Captured source drop order

The new command sequence changes later legitimate RNG history. Older
baseline-specific food assertions must therefore be revalidated against their
actual creature lifetimes, rather than treated as universal loot rules.

Read-only GDB observations capture current public F0191 entry RNG, count,
health and attack; each descending F0190 damage draw; and the actual F0186
materialization source cell, pre/post-RNG and published count. An independent
clone follows ReDMCSB `GROUP.C` F0191:961–966, F0190:838–850 and F0186:605–643,
with the original Worm table in `DUNGEON.C`:543–546. It does not call the
engine's RNG or drop kernel. Each Worm has one mandatory and two optional
Rounds; each accepted allocation retains the source cell-choice draw order.

| Lifetime | F0191 tick | Entry RNG | F0186 pre-RNG | F0186 post-RNG | Expected cells |
|---|---|---|---|---|---|
| West Door57 | 24752 | `e4208207` | `e0d87159` | `79fd116d` | 1,1 |
| West Door57 | 24778 | `83ff9fee` | `b31ef0e1` | `8e23fb52` | 3 |
| Prisoner Door55 | 25259 | `4dc30067` | `7f4c96b9` | `f5a2ae14` | 1,1 |
| Prisoner Door55 | 25267 | `9ddecb61` | `9e22e618` | `ed655bf5` | 3 |

Both two-Worm lifetimes therefore produce exactly 2 then 1 Rounds, cells 1,1,3,
under this continuous route. The west lifetime's actual packed Things are
`6821`, `6874`, `e876`; its free-record, native JUNK34 material, unique
floor-owner and complete C04/AI/event retirement checks pass. The permanent
route adds per-birth cell assertions alongside these guards. The second
lifetime uses a reused C04 slot; it is independently observed and validated.
The three actual prisoner Rounds are consumed through ordinary pickup/mouth
input, retaining original food 350 and native owner retirement checks.

The observed west replay retains all 3,488 nondiagnostic log lines exactly;
the prisoner observation likewise retains its complete prior replay trace.
Executable, media and controller hashes are unchanged by observation. The
current layout is checked before reading debugger fields; effective drop
cells come from the actual source-cell argument, not an assumed raw C04
ACTIVE/cell interpretation.

## Evidence boundary

The v2 Release and strict ASan/UBSan cohorts produce identical 3,663-line logs
without diagnostics. They complete the western food checkpoint and reach the
later Door55 loot assertion at tick 25268. The complete replay still exits 1.
The v3 Release and strict ASan/UBSan continuations produce identical 3,808-line
logs without diagnostics. They consume the three actual prisoner Rounds,
verifies the prisoner death and seven departure effects, and observes all four
resident C04/ACTIVE/C37 releases. Both stop later at tick 25762, map 3 `(0,4,S)`,
while waiting for live Worm contact. These results establish the covered Firestaff route and source
steps; original-executable lockstep, complete native ownership, further
campaign, save and ending parity remain unverified.

Local receipts are retained under `.codex-scratch/public-map2-trolin-v1`
and `-v2`/`-v3`, including `PUBLIC_PREDEATH_SOURCE_RNG_PROOF.json`, independent
verifiers, exact executable/source manifests and complete replay logs.
Original game media and unpacked binaries remain local.

## Actual sight-contact continuation

A read-only v5 diagnostic leaves all 3,808 ordinary v3 log lines unchanged.
It shows real WANDER movement, ACTIVE owners and continuing C37 deadlines;
there is no observed event starvation. DEFS.H WANDER may follow smell without
becoming APPROACH, so the state alone does not establish a sight contact.
The ordinary move to `(0,5,S)` still fails this contact at T25764.

The v6 controller continues to `(0,6,E)` only while that floor is actually
empty and source-passable. It retains the original ATTACK/APPROACH predicate.
Group33 at `(1,6)` genuinely enters ATTACK at T25739; actual input then leads
it around the northern loop. The later eastern path stops at T26492,
`(4,6,E)`, HP53/50/15, with resident36 at `(5,6)`. All four released groups
remain source-live; map4 and the full campaign are still unverified.

Release and strict ASan/UBSan produce identical 3,875-line logs without
diagnostics, with unchanged hashed inputs. Local receipts are retained in
`.codex-scratch/public-map2-contact-diagnostic-v5` and
`.codex-scratch/public-map2-contact-v6`. The former is observation only;
the latter is a real-input controller change over the same public engine.

## Living bypass and actual map4 arrival

The v9 continuation handles only the observed eastern resident36. It prefers
an already open living escape; otherwise ordinary UI input uses the carried
ready Vi potion, paid Fireballs, Katana action and retreat. Each new approach
reads the actual group owner and movement gate before selecting one real
edge. A 512-decision bound never asserts passage. All four original released
groups must retain two positive-health creatures, unique map3 physical owners
and exact raw/typed count, cells, possessions and all health words before and
after decisions. An actual death rejects this route; no death/drop fallback
or repaired creature state is accepted.

The actual replay uses two successful Fireballs and opens a living bypass
when resident36 moves to `(6,5)` at T26548, with live health96/111. The native
stairs handoff arrives at map4 `(1,8,W)`, command T26572/post T26573,
HP53/50/22, retaining 26 original inventory lifetimes and unique Gold, Ra,
Teowand, flask and Stars owners. The original all-four-live final contract
remains unchanged. There are no new resident deaths or food births.

The full replay still exits1 at T26633, map3 `(5,10,E)`, HP53/51/23, after
legitimately returning upstairs for the original Bow. Living resident34 at
`(6,10)` blocks the next corridor. This is a verified map4 checkpoint over
the public engine, not a complete campaign or native-ending proof.

Release and strict ASan/UBSan have identical 3,972-line logs, SHA256
`e49fa3b5eccc26cacef153b6964edb82138c5c0e7de4ff1f9d2cbabaffd4c132`,
without diagnostics, timeout or changed hashed inputs. The frozen v8 trace
also matches after normalizing only its unused death-ledger diagnostic label;
the published v9 accepts living outcomes exclusively. Local receipts are in
`.codex-scratch/public-map3-living-bypass-v9`. Only the test controller and
documentation change; public engine libraries, source capacity and ABI remain
unchanged. Original media never leave the local machine.
