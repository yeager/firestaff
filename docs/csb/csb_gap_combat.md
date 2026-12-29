# CSB V1 Combat Audit

Audit date: 2026-08-31
Primary reference: local ReDMCSB WIP `PROJEXPL.C`, `GROUP.C`, `DUNGEON.C`, and
`DEFS.H`.

## Current implementation status

| CSB-specific rule | Firestaff boundary | Evidence | Status |
|---|---|---|---|
| CHANGE7_20 projectile speed | S20/S21 uses all-map `+1`; A31/A35/F31 uses source party-map `+1`, otherwise `+3` | `csb_v1_f0219_runtime_projectile_cadence_pc34_compat` | 64 synthetic dispatch cases pass both modes |
| F0222 Lord Chaos lookup | PROJEXPL.C F0222 returns the first group Thing only when its type is C23. F0224 and F0225 use the actual Chaos identity, not a Grey Lord proximity flag. | Native F0224 and F0225 group checks | Original-media controlled F0224 cases cover C23 versus C26; live Grey Lord encounters remain open. The standalone Boolean helper has no production caller and does not implement F0222. |
| BUG0_69 teleport direction | direction is constrained before the group lookup | `csb_v1_lord_chaos_teleport_dir_pc34_compat`, `csb_v1_combat_bugfix_helpers_pc34_compat` | Covered |
| Creature teleporter admission | Withdrawn unused Lord-only whitelist. Live F0202 depends on wariness, scope and F0139 destination-map allowance | `csb_v1_f0202_runtime_teleporter_target_pc34_compat` | 16 synthetic runtime checks pass both modes; full campaign remains open |
| square-event/endgame raw boundary | CSB start/end raw event receipt | `csb_v1_f0426_f0445_startend_raw_pc34_compat` | Bounded route verified |

## Non-claims

No row above proves a full combat campaign, source-identical AI scheduling,
CSBGAME.DAT compatibility, or pixel equivalence. The next credible evidence is
a real-media combat capture containing Grey Lord behaviour and a save/reload
transition, replayed through the native Firestaff runtime. Synthetic fixtures
remain useful only for isolation; they cannot satisfy that parity claim.

## Immune groups and initial fireball bursts

F0190 rejects damage for base defense 255 after the F0191 damage draw.
The native explosion bridge now counts such a slot as processed, while
leaving its health unchanged. Otherwise F0213's required-owner path
mistook the valid immune group for a failed application and rolled back
the entire mixed F0266 projectile transaction.

The accumulator's kinetic/fireball cases verify that the burst and
projectile cleanup complete and that the C23 Chaos health stays intact.
This is a controlled fixture, not a natural combat replay.
