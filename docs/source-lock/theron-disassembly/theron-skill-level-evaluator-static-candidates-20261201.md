# Theron skill-level evaluator static candidates — 2026-12-01

## Authentic source matches

The source is the locally supplied retail Track 02 media. US TQUS02.bin has
MD5 `f23601102138f87c33025877767ebf76`; JP Rev. 1 TQJP02.bin has MD5
`b7afb338ad31be1025b53f9aff12d73a`. The existing real-media BRAM regression
locks each region's persistent-XP reads and temporary-XP additions in all
seven dungeon copies. Extending those matches to the surrounding candidate
routine finds these raw-file offsets:

| Region | Logical decode base | First raw offset | Remaining raw offsets (seven dungeon copies) |
|---|---:|---:|---|
| US | `$6EBA` | `$09AE3A` | `$0E463A`, `$12DE3A`, `$17763A`, `$1C0E3A`, `$20A63A`, `$253E3A` |
| JP | `$66A7` | `$09A4F7` | `$0E1CF7`, `$12B4F7`, `$174CF7`, `$1BE4F7`, `$207CF7`, `$2514F7` |

The MAME 0.285 `unidasm -arch h6280` listing for each of the 14 candidate
windows was reproduced three times. Listings are edition- and copy-specific;
the repeated run for each individual window was byte-identical. The focused
first-copy listings are preserved as
[US](theron-us-skill-level-evaluator-candidate-20261201.asm) and
[JP](theron-jp-skill-level-evaluator-candidate-20261201.asm).

## What the bounded code shows

In both regions, the candidate reads a skill's four persistent experience
bytes into `$B1..$B4`, adds a second skill's persistent XP for selected
categories, and calls a region-specific helper to include the two temporary
XP bytes. It then starts a rank counter at one, repeatedly shifts the
32-bit total right, and continues while the shifted value is at least
`$01F4` (500). The resulting counter is returned in `$B6`. The static code
also applies additional class/category adjustments through `$5B62` and
`$5B64`.

This establishes an authentic candidate algorithm, not a complete native
contract. The caller that selects categories, live MPR/source page, return
consumer, and runtime meaning of the helper calls are not joined in one
capture. US calls `$5B8F` and `$CF8E`; JP calls `$5B8D` and `$CF7B`. The `$5B8F`
helper has a separate static source note describing an X-plus-four-times-A
index operation, but its use in this rank candidate has not been runtime
bound. The candidate itself has no direct operand for the 64-word block at
US UD `$1DA890`; whether a helper consumes that or another table remains
unresolved. Do not infer the final skill level, class level, or threshold
table from this window, and do not apply DM1 formulas.

## Static helper-address alias audit

A follow-up three-loop MAME `unidasm -arch h6280` audit tested a deliberately
limited hypothesis: whether each helper target can be read from the same raw
Track 02 copy by applying the candidate window's raw-offset-to-PC delta. In JP,
the 64-byte windows at projected `$5B62` and `$5B8D` offsets differ in dungeon
1 and are byte-identical across dungeon copies 2–7. The projected `$CF7B`
window differs in copies 1 and 7 and is identical across copies 2–6. The
first-copy `$5B62` decode enters a handler that stores arguments and jumps to
`$C518`; copies 2–7 disassemble as different register/I/O sequences. This is
not enough to identify which copy, if any, backs the live call. The US
projected `$5B62`, `$5B64` and `$5B8F` windows also vary among copies; the
first-copy `$5B62/$5B8F` windows do not decode as a matching helper body.

For reproducibility, each 64-byte window used
`raw_offset = candidate_raw_offset + (helper_pc - candidate_pc)`, followed by
`unidasm WINDOW -arch h6280 -basepc HELPER_PC -count 64`. Disassembly output
was byte-identical across three runs per window. For the JP projections, the
SHA-256 prefixes of the first 32 source bytes were `$5B62`: `157cf4dc51`
(dungeon 1), `a651f3613f` (dungeons 2–7); `$5B8D`: `82bafc68f2` (dungeon 1),
`ce09cc9efc` (dungeons 2–7); and `$CF7B`: `cc38da86c2` (dungeon 1),
`8944a10da3` (dungeons 2–6), `0080dcaeb6` (dungeon 7).

These are static offset projections, not observed MPR mappings. Same-address
bytes vary by copy and region, so neither the projected instructions nor the
previous `$5B8F` index-helper observation may be assigned to the skill-rank
call without a same-session physical-bank trace. The capture gate below still
requires runtime bank, caller, helper entry/return, XP and consumer evidence.

## Next source gate

Add an opt-in HuC6280 trace for the candidate PCs and helper calls. In one
authentic US and one authentic JP gameplay session, record instruction PC,
physical bank, all MPR values, input XP bytes, helper entry/return state, and
the rank value consumed by the skills display or gameplay. Use an isolated
emulator profile with authentic media and the verified BRAM; do not use the
shared Mednafen profile or publish emulator files. Only implement native XP
to-rank derivation after this joins the exact call path and returned rank.

The `pcrecomp` repository is a methodology reference for tracing and
differential validation; its documented lifters target x86 and do not replace
the HuC6280 disassembly used here. Greatstone's Theron conversion is a
CSBWin dungeon, not this retail executable. DMWeb/manual descriptions confirm
that skill ability develops with experience but do not supply this routine's
rank formula.
