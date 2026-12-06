# F0845 excess mana correction

ReDMCSB `CHAMPION.C`, F0331, lines 2354–2357 decrements mana above its
maximum by exactly one. This branch is outside the edition, rest and clock
conditions. The compatibility helper `F0845_LIFECYCLE_ApplyManaRegen_Compat`
previously used `current / maximum`; with maximum 100, mana 500 became 495.
It now becomes 499, matching the source.

The focused regeneration test uses an independent literal-decrement oracle
with maxima 0, 1, 100 and 32766, mana through 32767, both rest states and
both clock states. It also checks unchanged stamina and lifecycle state.
With the same corrected test, the old helper fails eight checks; the fixed
helper passes all 150. Both results were reproduced in Release and strict
ASan/UBSan builds, without sanitizer diagnostics. The unchanged needs kernel
and composition suites also pass in both modes (18 cases and 90 assertions).
These are source and kernel checks, not original-executable lockstep tests.

This helper has no production caller in the current tree. M11 already uses
`dm1_needs_apply_time_effects_with_policy` and preserves one-point excess
decay. This correction therefore does not establish a change to live gameplay
or complete campaign parity. It is a Firestaff correction, not a missing
ReDMCSB function.
