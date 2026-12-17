# Source-scoped Theron floor movement handoff

The JP and US $C1FC instruction is TII $20B4,$2040,2. The following
$C203 stores the party mask $02 at $B3, and $C212 reads facing $3F
into $B1. A private JP cold trace observes (2,3) to (3,3) with facing
1 at frame 4408. The shared transfer has other callers and does not
by itself establish movement acceptance. See the existing native-motion
and party-pose source locks.

The bounded handoff requires caller-owned live $B4/$B5 and $BA/$BB
at the $C2AF copy, and the later $C48E party-store inputs. Existing
source helpers project those operations. The two coordinate pairs must
agree, and the caller's $3F facing and selected movement command must
agree with the adjacent destination in the authenticated world. Only
ordinary open floor with no destination object or monster is admitted.
The existing source actuator queue handles departure and arrival, and
the existing world tick runs after publication.

This API does not execute the input, collision, $C1FC, or intervening
source control flow. The caller must establish that both source stores
were reached with these live values. It cannot replace the compatibility
command route without that producer. Special squares and unresolved
consumers remain outside the handoff. No input cadence or general
movement parity is claimed.

The regression loads authentic JP/US BIN/ISO dungeon data and supplies
explicit test staging at clear floor edges for four facings and four
commands. It checks publication, tick, invalid gates and mismatched
party-store values. These selected positions are test positions.
