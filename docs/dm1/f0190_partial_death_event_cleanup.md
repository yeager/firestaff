# DM1 partial-death event cleanup

ReDMCSB `GROUP.C`, F0190, lines 852 and 865–881, repairs matching
creature events after a partial group death in ATTACK behavior. For I34E,
the unsigned creature-index calculation also admits C37 and changes its
Type to C36. Only Type changes; event timing, priority and payload survive.
Firestaff selects this policy through the existing exact English PC34
source-program admission. Legacy compatibility entry points retain their
previous policy. WANDER and events on another map or square are controls.

The selected original program is FIRES (EXEID 74, C03_GAME/MEDIA90), rather
than its launcher. Local RAM disassembly and instruction execution confirm
44 ordinal cases and 48 guard/map/location cases. No original executable or
game data is included here. A naturally occurring retail ATTACK plus pending
C37 sequence has not been demonstrated.

A separate M11 bug restored the old timeline count after compacting deleted
events: clearing the unused rows advanced the write index back to the old
count. Publish the compacted count before clearing the tail. The public
projectile-advance regression previously counted seven events instead of
five, including two cleared rows.

## Verification

Release and strict ASan/UBSan runs cover the combined implementation:

- The old M11 count behavior fails three assertions; the corrected narrow
  regression passes 38 checks, including unrelated retained events.
- Public command C37 tests pass exact-source ATTACK, WANDER, legacy,
  map/location and full event-byte preservation controls.
- The full existing M11 action/stamina suite passes 1,851 checks per mode.
- The F0247 live-frame gate passes. No skips or sanitizer errors occurred.

These synthetic runtime tests establish the named cleanup behavior. They do
not establish complete campaign parity, native event ownership, original UI
parity, or a missing function in ReDMCSB.
