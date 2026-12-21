# DM1 PC 3.4 first-turn viewport capture audit

This is a diagnostic original-media comparison, not a promoted exact-pose
parity claim. The DOS archive remains local and unchanged; no screenshot or
game binary belongs in Git.

## Reproducible capture boundary

The local DOS PC 3.4 archive was extracted into a disposable
`.codex-scratch` stage. Its extensionless executable overlays were renamed
inside that stage to DOS `.EXE` names. The original `DM.EXE` reports
`Can't locate file VGA.EXE` when DOSBox-X mounts this stage read-only, even
when DOS can list `VGA.EXE`. A writable mount of the disposable stage starts
the game. The capture script now permits this only with
`DM1_DOSBOX_WRITABLE_SCRATCH_STAGE=1` and a resolved stage path inside
`.codex-scratch`; its default remains read-only. The original archive SHA256
was unchanged before and after the captures.

DOSBox-X 2026.08.02 launched `DM -vv -sn -pm` under Xvfb with software
presentation. After a stable initial frame, an X11 click at original screen
coordinate `(305,135)` targeted ReDMCSB `COMMAND.C`'s PC 3.4 turn-right
mouse zone `(291..318,125..145)`. Host drawable captures excluded the
cursor plane and normalized to 320×200. The raw screenshot health gate
accepted two distinct frames; their 224×136 viewport PPM SHA256 values are:

| Diagnostic frame | Original crop SHA256 |
| --- | --- |
| Initial | `b70d1b099efd954ca3ad475322431ec4be6c9940293f14f55ab89d7e581d8ee5` |
| After right-turn click | `7433457165aedae693d38ba3e2efe8b79fd71851dd2fb0c2e61d73fb2a38fda8` |

The same archive passed to Firestaff's wall-collision capture probe produced
the expected host tuples `(map0,1,3,S)` and `(map0,1,3,W)`. Its new optional
`--presented-palette` mode reads the active SDL indexed RGB8 palette and
indexes it with the complete framebuffer byte, matching the actual presenter.
The older default export remains unchanged for existing readiness fixtures.

| Host tuple | Presented-palette crop SHA256 |
| --- | --- |
| `(0,1,3,S)` | `701689e73fc0b3f4aa027182a9c1f5059ae90279d164dd42329c7b96092c5d4c` |
| `(0,1,3,W)` | `1e71ed8799806ff0594943c52a0a99a12c3f6f441888a750f7f6be0f7c2c6d81` |

Both 30,464-pixel crops have identical color-class geometry under one
one-to-one mapping. Original gray values `0,20,32,182,203,255` correspond
to Firestaff presented values `0,109,146,73,182,255` at every initial-frame
pixel; the right-turn frame uses the same mapping for its five present
colors. A later original capture after a longer 15-second wait had the exact
same initial crop hash, so this is not a transient startup fade in the
sampled interval. The RGB difference is real in these diagnostic frames;
its ownership remains unresolved. ReDMCSB `VIDEODRV.C:G8151_LIGHT0` and
Firestaff's active indexed palette need comparison with the original PC 3.4
runtime palette state before any production palette change.

## Remaining proof

The original command queue write/pop, `F0365` turn dispatch, party tuple,
`F0128` redraw, and `F0097`/VGA present boundary were not instrumented in
this DOSBox-X capture. The matching color-class geometry is strong visual
evidence but does not authenticate those source runtime events. Preserve the
local screenshots as diagnostic artifacts only, and obtain a source runtime
transcript before promoting pixel parity or assigning the RGB difference to
Firestaff's game renderer.
