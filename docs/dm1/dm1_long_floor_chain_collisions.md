# Long floor chains and native projectile contact

## Source behavior

ReDMCSB MOVESENS.C F0266:286-305 traverses the square's complete Thing
chain, invokes F0217 for eligible projectile contact, deletes its event
through F0214 and restarts the scan after a successful impact.
PROJEXPL.C F0218:628-640 similarly traverses through END. Neither source
routine imposes a 64-object limit.

A Thing reference has four type bits and ten index bits. Its two cell bits
do not identify additional physical rows. Consequently 16,384 is a finite
upper bound for an acyclic chain, including legacy typed-only fixtures
without raw pool counts. This bound is a host safety limit, not a new game
rule or permission to accept cyclic chains.

## Reproduced integration defect

The published `e4b0289d9` kernel has independent 64-node limits in the
F0267 receipt unlink, F0266 preliminary projectile scan, F0266 actual-impact
scan and the F0218 ownership authenticator. The first two were exposed by
an ordinary C04 move behind 64 real text records. Fixing those alone does
not restore projectile contact: the authenticator and actual-impact scan
each independently prevent the later C14 from being processed.

The correction uses the representable-row bound in these four
places. An exact-bound chain ending at END is accepted; a traversal that
exceeds the bound is rejected by authentication before impact mutation.
The integrated snapshot passes 143 selected Release and 112 ASan/UBSan
checks without skips on 842 frozen relevant source files. Source and
executable hashes match before and after each run.
The separate permanent original-PC34 campaign also passes on this kernel
in 98 seconds, reaching map5(21,21,N), tick30117, HP63/55/42 with no poison
or wounds. Its 84 source and executable hashes are unchanged; the southern
AND puzzle and all three distinct Iron-key owners match the previous
kernel's endpoint. This is regression evidence, not a naturally long-chain
contact reproduction.

## Actual focused evidence

These are synthetic source-shaped controls, not original-media campaign
or original-binary parity evidence. The fixture includes the actual M10
translation unit to reach its existing static F0267 boundary; it does not
copy the movement implementation or introduce a production test API.

The impact fixture creates its C14 through F0212 with magical object FF86,
kinetic energy 12 and attack 4. Actual F0219 dispatch at tick 101 changes
the initial C48 into an eligible C49 before the ordinary group move.

| Snapshot | Short contact | Long contact | Long authentication |
| --- | --- | --- | --- |
| Published kernel | Pass | Fail | Fail |
| First two limits plus authentication corrected | Pass | Fail | Pass |
| All four limits corrected | Pass | Pass | Pass |

The corrected short and long executions produce byte-identical collision
receipts for the decoded/raw group and C14, runtime projectile, active AI,
RNG, complete remaining queue and TickResult. Both leave the creature alive
at HP92 with RNG `000f0206`. C14 Next and EventIndex are FFFF in both raw
and decoded records; the runtime projectile is inactive, its physical owner
is absent and its C49 has been removed. The group completes the real move
with one physical and active owner.

A separate malformed control first creates and advances the same real C14,
then deliberately links it back to Text0. Authentication rejects that cycle
with count zero and unchanged World, decoded/raw C14 and square heads.
Ordinary raw unlink, typed-only unlink and no-projectile group controls are
separate from this impact evidence. All ten consolidated candidate cases
pass in both Release and ASan/UBSan through a standalone CMake harness using
the public headers and matching cached dependency archives. This checks the
proposed test target and its sanitizer compile/link path, separately from
the broader integrated checks above. Public source and archive hashes
are unchanged by those isolated runs. Complete DM1 early-impact parity,
off-party AI and the natural ending remain open.
