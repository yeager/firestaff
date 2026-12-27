# PC34 map9 alternate-stair food survey

The continuous normal-resource original-media replay enters map9 at `(12,0)` through the native map8 stair. Its read-only map9 frontier dump records seven terrain-connected squares in the landing chamber: `(12,0)`, `(11,1)`, `(12,1)`, `(11,2)`, `(12,2)`, `(11,3)`, and `(12,3)`. Walls enclose the component, and it contains no teleporter or switch. The `(12,0)` stair is the only stair in it.

The same authenticated map records three other up-stairs: `(16,12)` returns to map8 `(14,17)`, `(18,22)` to map8 `(16,27)`, and `(21,24)` to map8 `(19,29)`. All lie outside the landing component. Ordinary map9 movement from this native arrival therefore cannot reach another up-stair, even if creatures are ignored. This rules out an alternate map9 stair detour for the current normal-resource checkpoint. Access through a different map8 entry or a changed map topology remains unverified.

Source: local original PC3.4 media replay frontier in `.codex-scratch/normal-map9-survey/survey.log`, emitted by `dm1fd_report_frontier` in `tests/dm1_pc34_floor_descend_real.h`.
