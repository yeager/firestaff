# Shield HIT action routing

Original English PC34 F0407 sends HIT (action 12) directly to its common
completion. It does not call the F0402 melee routine. The common work still
applies defense, cooldown, stamina, experience, status drawing and a TRUE
performed result. ReDMCSB MENU.C has the correct routing; its missing HIT
case is not an omitted melee implementation.

Firestaff inferred F0407 melee membership from the G0492 damage-factor
table. HIT has factor 20 in that lower-level table, but this does not make
it a F0407 melee action. With a real shield menu, the wrong route attempted
melee and returned FALSE. Use the original explicit 17-case membership and
complete HIT through the existing common work. Keep the lower-level F0402
HIT factor and hit probability unchanged at 20.

## Verification

A bounded local execution of original FIRES dispatch covers 47 cases.
All 681 complete instructions in the identified F0407 body agree between
pcrecomp and Capstone. Independent source/table/caller anchors identify the
routine and jump table. HIT reaches the common tail; the 17 actual melee
actions reach F0402 or its door path. The probe does not execute external
callees or the common effects, and it is not original-game lockstep. Original
executable bytes remain local in RAM.

The synthetic public-runtime regression equips handshield subtype 28,
opens source action set 41 and triggers its actual HIT row in front of a
living physical group. The old code fails melee admission and the TRUE
result. The correction passes all 44 classifier cases and checks unchanged
live/raw group data, no damage receipt, exact stamina-bit/common F0304 RNG
and XP, defense 16, C11 at T+4, and exactly one input phase.

Release and strict ASan/UBSan pass that regression, the existing F0407-tail
and native melee source-binding tests, and all 1,851 M11 action/stamina checks
per mode. There are no skips or sanitizer diagnostics. CMake configuration
registers the test only with BUILD_TESTING enabled. This verifies the named
source and runtime behavior; complete campaign and edition parity remain open.
