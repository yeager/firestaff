# Theron JP First-Person Cold Input Poll Receipt (2026-12-02)

## Scope

This report records an authentic Japanese Rev. 1 cold PCE Fast replay after
increasing the instrumented controller-read limit and holding each scripted
Button I event across the observed BIOS polling interval. It supersedes the
input-cap result in the earlier [empty-preview state source-bind report](theron-jp-first-person-empty-preview-state-source-bind-20261202.md)
for the later replay only. It does not revise that report's state-inspection
or source-span findings.

The run used authentic JP Rev. 1 Track 02 and the canonical System Card on
TRV2. It launched the CUE cold with no save-state autoload. The instrumented
Mednafen 1.32.1 PCE Fast binary was reused from an isolated build and recorded
controller reads; this is emulator reference evidence, not Firestaff runtime
evidence. The media identity and capture files are retained in ignored
task-local scratch, not in Git.

| Input | Identity |
|---|---|
| JP Rev. 1 raw Track 02 BIN | MD5 `b7afb338ad31be1025b53f9aff12d73a` |
| JP Rev. 1 CUE | SHA-256 `0ef0f3e21612315d4a669c0a950515fb92445c7d4e1a70a2c3b15e1f7c983e77` |
| MODE1/2048 ISO projection on TRV2 | MD5 `62a39bbf43415c9739c41c2481080a49` |
| Canonical System Card image | raw MD5 `ff1a674273fe3540ccef576376407d1d`; runtime body MD5 after header removal `38179df8f4ac870017db21ebcbf53114` |
| Instrumented Mednafen 1.32.1 binary | MD5 `3a99b4424e2baf7a6b7c3c12a1b99d77` |

## Input plan and result

Startup input remained `run@120:240,i@420:240,i@780:240`. The subsequent 20
Button I events were each held for 100 frames and separated by 20 neutral
frames. A prior one-frame control event at frame 1140 was applied but missed
the guest poll; the next BIOS input read at frame 1149 returned a neutral
mask. This showed that a one-frame press was too short for the observed poll
schedule.

Three independent cold replay loops then passed
`scripts/verify_theron_scripted_input_consumption.sh` with an 8,388,608-read
producer limit. Each recorded 23 of 23 scripted events as applied, followed
by a controller read whose scripted mask matched. Each had 19 System Card
poll witnesses and four non-System-Card witnesses. The paired game-region
input-read candidates at `$44C1` and `$44D2` appeared; `controller_read_witness_pc`
was `$44D2`. The evidence is limited to observed PC/read witnesses and does
not establish what the game did with the values.

| Loop | Observed input reads | Trace lines | Trace SHA-256 |
|---|---:|---:|---|
| 2 | 1,042,052 | 1,044,803 | `eee5d1c94ad1835b371947053ad7715870858ee22ea49e30521d6278abd41a25` |
| 3 | 1,042,030 | 1,044,781 | `70e594615aac9c31d21587d7f8d2ef39a779d1a9b75de12560b2584a6a508375` |
| 4 | 1,042,052 | 1,044,803 | `eee5d1c94ad1835b371947053ad7715870858ee22ea49e30521d6278abd41a25` |

Loops 2 and 4 were byte-identical. The same-run loop 3 screenshot is 864×696
and has SHA-256
`f66487b587ca99ffe81177711f9809ad13714692e9b1672712f354b963705953`; it
shows the first-person Theron dungeon HUD and corridor. It is an emulator
reference frame, not a native Firestaff frame. The two retained input logs are
gzip-compressed in ignored scratch; the table hashes identify their decoded
original bytes.

## Boundaries

This receipt verifies scripted-input consumption at System Card and observed
non-System-Card controller-read sites during an authentic cold emulator run.
It does not verify a complete System Card-to-game handoff, input effects,
movement, active-map or pose selection, source-loaded code/data ownership,
Firestaff save admission, native rendering, or complete Theron parity. In
particular, the earlier zero-preview state remains rejected by Firestaff's
default inspector. Preserve the distinction between these BIOS/non-System
Card poll witnesses and a verified gameplay action.

The older [state-only input trace report](theron-jp-first-person-state-only-input-traces-20261202.md)
describes separate emulator-generated-state runs and remains historical.
