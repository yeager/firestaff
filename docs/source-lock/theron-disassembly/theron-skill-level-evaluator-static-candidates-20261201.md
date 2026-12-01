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
