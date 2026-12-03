# Theron JP first-person visual checkpoint (2026-12-01)

## Scope and media

This reference-only Mednafen 1.32.1 PCE Fast run tested whether a cold
authentic JP launch could reach the first-person dungeon HUD. It used the
private JP CUE at
`/home/trv2/firestaff-theron-evidence/capture/theron-jp-active-map-cold-20261201/media/TQJP.cue`
(SHA-256 `0ef0f3e21612315d4a669c0a950515fb92445c7d4e1a70a2c3b15e1f7c983e77`),
whose Track 02 `TQJP02.iso` is MODE1/2048 with MD5
`62a39bbf43415c9739c41c2481080a49` and SHA-256
`9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5`.
System Card 3.0 has SHA-256
`e11527b3b96ce112a037138988ca72fd117a6b0779c2480d9e03eaebece3d9ce`.
The instrumented Mednafen executable has SHA-256
`522f0f2a2848a6a7d6627199e3d309078c1247a536cb6afb9030c8653fb252b7`.
No save state was loaded. Xvfb supplied a private virtual display only.

## Input and visual result

The replay applied `run@120:240`, `i@420:240`, then twenty one-frame Button I
events at frames 720 through 3000 in 120-frame intervals. All 22 scheduled
events appear in the input sidecar. A screenshot from the same emulator run
shows the Theron first-person dungeon HUD. The 1280×800 PNG is retained at
`/home/trv2/.codex-scratch/theron-rank-capture-20261201/r6/progress2.png`
and locally at
`.codex-scratch/theron-authentic-rank-save-20261202/diagnostic-r6-screen.png`;
its SHA-256 is
`35b0cbb59083795e5d4286c70683a6444e7d036d303aa21230618e0fc168f574`.

## Limits

This is a visual reference checkpoint, not a source-to-consumer capture or a
Firestaff runtime screenshot. The PCE input-read trace reached its 1,048,576
read-row cap at frame 2752; therefore later scripted events are present in
the sidecar, but their guest reads are not all recorded. The skill-rank trace
contains only its header and no candidate window. No state was saved for this
run, and the screenshot is not paired with an inspector-accepted state. The
capture does not establish a `$E11D` handoff, rank values, active-map identity,
tile ownership, or renderer parity.

Compressed input trace SHA-256:
`a4671214fee317607af3d2da0609a0c4ce6c725b66b8258800bc43501d2b3b45`.
Rank-trace sidecar SHA-256:
`5fdd125ce32ccdd5df1af94b9d0e006b3b66807211dafc7e8702e976f778916b`.
Both sidecars and the emulator log remain in the private TRV2 capture
directory. They are not committed with user media or firmware.

## Next evidence gate

Repeat this route with a bounded input trace that retains guest reads through
the final Button I events. In that same session, capture the BIOS-to-game
handoff and candidate rank/helper windows, and produce a save state that the
source-locked inspector accepts. Only then use the state for rank analysis.
