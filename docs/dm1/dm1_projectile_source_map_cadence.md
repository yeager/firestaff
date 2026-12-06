# DM1 projectile source-map timing

ReDMCSB `PROJEXPL.C` F0219:755–760 selects the next projectile delay from
CurrentMapIndex versus PartyMapIndex: one tick on the party map, three
elsewhere. F0267 (`MOVESENS.C`:439, 892–898) restores the source map after
linking the projectile on its destination map. The timing comparison thus
uses the map where this step began. The successor event still owns the
destination map and coordinates.

The authenticated DM1 F0219 compatibility path previously compared the
destination map, and its timestamp could also be overridden by the legacy
process-wide CSB comparison flag. It now captures the source map before
output mutation and sets the source-rule timestamp. Direct legacy scheduling
retains its existing comparison policy. This rule includes DOS I34, whose
source branch is MEDIA183; CSB Atari MEDIA265 has a separate uniform delay.

The regression executes 108 combinations of source, destination and party
maps, both comparison flags and separate or aliased input/output. It checks
destination fields, C14 identity, C49 type, priority and the legacy scheduler.
Baseline fails 60 cases; the corrected source passes all 108 in Release
and strict ASan/UBSan, with no sanitizer diagnostics. Protected build
libraries and headers remained unchanged during these isolated builds.

Existing source-phase, off-party runtime and legacy advance-source tests also
pass in both modes, without skips or diagnostics. Two source-phase assertions
had encoded the old destination-map rule; they now use the independently
traced source-map rule. Their failing original-oracle run was retained during
verification. The unchanged off-party runtime test exercises actual timer
dispatch, but is narrower than the 108-case helper matrix.

These are synthetic source-comparison checks of the authenticated helper.
They do not prove original-executable lockstep, complete dispatcher ownership
or complete campaign parity. The correction fixes Firestaff's comparison
with ReDMCSB; no missing ReDMCSB function is implied.
