# Fixed-possession allocation and RNG ordering

Status: M10 and M11 now reserve each item before cell RNG and publish it before the
next entry. The streamed helper's bounded worm-pool regression covers 32 seeds,
four capacities and centered/off-center cells (256 cases), including exact RNG
state. The creature behavior executable passes 2,489 checks, and thirteen F0191
explosion integration cases pass. The M11 runtime gate passes 138 checks,
including zero/one free junk slot with centered/off-center worm drops and exact
RNG state. M10 now routes F0186 reservations through DUNGEON.C F0166, keeps the
last three junk records for champion bones, and invokes I34E-policy F0165 when
the ordinary pool is exhausted. Its MEDIA070 near-party and MEDIA278
enabled-sensor exclusions are active. Bounded world tests cover a protected
exhausted pool and one eligible remote single-slot reclamation, exact
optional/cell RNG order, raw
and decoded Next ownership, and subsequent random draws. Full integrated
F0191/F0186 death-route RNG and original-emulator capture remain open.
M10 and M11 share an allocation-owned F0267 destination operation. Bounded
cases cover teleporter insertion, full-list rejection, malformed columns,
missing raw backing and floor-plate event publication through pit dispatch.
General sensor/link rollback, full M10 death
RNG and original captures remain open. CSB uses the streamed protocol and the
F0190 caller RNG; upstream reseeding and nested sensor RNG remain separate gaps.
This is not an original-emulator capture.

## Original contract

ReDMCSB `GROUP.C`, F0186, lines 610-645 performs each table entry in order:

1. Draw the optional-drop decision when the table entry has the random flag.
2. Classify the item and update the weapon-sound selection.
3. Allocate through F0166; continue immediately if allocation fails.
4. Initialize type and cursed state, then draw the destination cell.
5. Move the item through F0267 before processing the next entry.

For PC 3.4's MEDIA016 branch, a centered source draws one random cell;
an off-center source first draws whether to randomize, then conditionally
draws the cell. Neither cell draw occurs after failed allocation.

## Current native status

`F0824_DM1_GROUP_ResolveFixedPossessionDrops_Compat` remains a precomputed
receipt helper; callers that use it do not model allocation-time RNG. The
production M10, M11, and CSB materializers use
`F0824_DM1_GROUP_MaterializeFixedPossessionDrops_Compat` instead. It performs
each optional decision, reservation, cell draw, and publication in source
order. Failed reservations skip the cell draw, and the publish callback runs
F0267 before the next table entry. M10 passes the live `world->masterRng`
through that sequence, so destination effects can influence later decisions.
The M10 integration exercises the production F0166/F0165/F0267 path. Focused
I34E policy tests cover eligible remote sensor-free objects, the party
neighborhood exclusion, and enabled-sensor square exclusion. A C006 pit-death
case confirms that an exhausted pool does not reclaim the active sensor item
near the party. These are bounded source-shaped checks; they do not establish
the complete death-path RNG stream, all nested F0267 sensor effects during
eligible reclamation, or original-emulator parity.

M10 and M11's F0188 group-slot drops now also follow the source's per-item order:
snapshot `Next`, draw the cell, then call F0267 from the off-square source
before drawing the next item's cell. This replaces direct floor-list insertion
and admits destination sensor and chained-move behavior. Before the first
random draw, both runtimes validate every raw ordinary-item record and its
`Next` link across the captured chain, so a malformed later record cannot leave
an earlier item partially moved. The shared off-square F0267 entry rechecks
raw/decoded `Next` ownership for each item. ReDMCSB F0188/F0189 does not clear
the group's Slot head while retiring it; both runtimes preserve that field. If
a bounded native F0267 move rejects an item, the failing item and unprocessed
Slot tail are retained. An M10 synthetic regression covers a carried weapon
matching an F0276 C004 object floor sensor on the drop square, including the
raw/decoded Thing chain and the delayed remote pit event through the timeline
owner. Runtime coverage for group-slot drops on teleporter, pit, stairs, and
other sensor destinations remains open, as do full death-path RNG and
original-emulator comparisons.

An M10 source-shaped C006 pit-death regression reaches the production
F0190/F0186 caller with one exhausted ordinary junk slot. Its only floor
candidate is in the party neighborhood and has an enabled sensor, so I34E
F0165 rejects it; the test verifies the old sensor/object chain remains intact,
the failed allocations consume no cell RNG, and the final three junk records
stay reserved. Separate world tests verify raw/decoded reuse for an eligible
sensor-free candidate. The same F0186 regression also confirms that its first
reclaimed item, once dropped near the party, cannot be recycled for subsequent
entries. This does not establish original-emulator death-path parity or every
F0165 search policy.

Affected materializers include:

- `orch_drop_creature_fixed_possessions_compat` (M10 death aftermath, now
  converted to the streamed materializer).
- `m11_materialize_creature_fixed_possession_drops` (M11 runtime, now converted
  to the streamed materializer).
- The CSB native runtime materializer calling F0824 (now uses the F0190 caller
  RNG; upstream caller seed provenance still requires further verification).

The F0186 melee receipt also uses the precomputed resolver. Its payload is not
proof of allocation-failure parity. Existing successful-pool tests do not cover
the complete death-path RNG contract.

## Required correction and evidence

### CSB RNG ownership boundary

The CSB F0186 materializer previously reseeded from dungeon seed, time, location,
creature type and `0xF0186`; F0188 independently reseeded with `0xF0188`.
Both now consume F0190's caller RNG, with an external RNG snapshot restored on
transaction rollback. The runtime tick regression now checks all six mandatory
armour-drop cells against the damage caller's stream. A temporary negative
control restoring F0186 hash-reseeding fails four of those six checks; removing
the mutation and rebuilding passes again. Eight carried-weapon death cases also
match the caller stream's next cell draw, floor ownership and terminal Next.
Direct AArch64 GDB observation of the malformed carried-chain case verifies
RNG `080bb0e3` before and after the rejected death. Removing the RNG restore as
a temporary negative control instead leaves `f4ba09f2` and the debugger gate
fails. Restoring/rebuilding passes (one observed rollback, zero mismatches),
alongside 822 runtime assertions. This is native fixture evidence, not an
original-emulator trace or proof of global RNG parity.

Reproduce on AArch64 with GDB Python support:

```sh
TMPDIR=/dev/shm gdb -q -batch \
  -x scripts/probes/csb_f0190_rng_rollback_aarch64.gdb \
  .codex-scratch/parity-build/test_csb_v1_runtime_tick_accumulator
```
This does not establish global original RNG parity. The profile already has
`csbwin_random_seed` and its validity flag; native consumers such as the C161
revival route advance that state with the source recurrence. Its initialization
and ownership must be established for each native edition, not inferred from
the field name or substituted with the dungeon seed.

The F0190 transaction snapshots the entire profile and dungeon bytes, so a
shared-state correction must retain rollback on malformed chains. F0186's
floor-sensor and object-consequence calls must execute before the next drop
decision and share any RNG changes, rather than overwrite them from a stale
local copy. Test fixed drops followed by carried drops and a subsequent random
action, plus rollback. A no-crash phase-7 drop test is not evidence for this.

The F0190 `csb_v1_runtime_pack_dead_group_creature` receives a caller RNG and now
shares it with fear and fixed/carried drops. Upstream fall, projectile, melee and explosion
owners also hash-reseed, so this does not by itself establish global parity.

Fresh runtime initialization sets the profile seed to zero; native FM Towns
boot overrides it to 31459, matching ReDMCSB BASE.C:193-194. Atari BASE.C:178-180
uses OS Random(); authentic fresh Atari seed initialization is not established
by the generic zero. Amiga startup needs separate reference verification.

Use a per-entry resolve/allocate/cell/move protocol, preserving optional-decision
order and the weapon-selection update before allocation. Do not merely count
free records up front: F0166 allocation/reclamation and F0267 side effects are
part of the original sequence.

Cover mandatory and optional worm drops with zero, one and sufficient available
records, centered and off-center cells, exact final RNG state, raw/decoded
ownership and subsequent optional-drop outcomes. Extend to mixed item classes
and allocation reclamation. Compare original-media/emulator behavior separately;
bounded source-shaped fixtures alone cannot establish platform-wide parity.
