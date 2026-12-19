# Original Japanese start and recruitment observation

A private Mednafen 1.32.1 PCE Fast session reached the dungeon and recruited
Pentai using ordinary controller input. The session used a separate HOME and
Xvfb. No guest memory, game data, or input ordinals were edited. This is a
reference observation, not proof of native Firestaff execution or a completed
stage.

## Source identity

The original Japanese Track 02 ISO has MD5
`62a39bbf43415c9739c41c2481080a49` and SHA-256
`9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5`.
The CUE SHA-256 is
`0ef0f3e21612315d4a669c0a950515fb92445c7d4e1a70a2c3b15e1f7c983e77`.
System Card 3 SHA-256 is
`df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1`.
The stock Mednafen executable SHA-256 is
`5c38a2b9eb9f6103463308c78c57d632b44f8b2745cbd8db8b5df6d772941c6d`.

## Observed input

Run was mapped to Return, Button I to Z, Button II to X, and the directional
pad to the arrow keys. The startup script waited five seconds after focusing
the window, held Return for four seconds, waited three seconds, held Z for
four seconds, waited two seconds, held Z for four seconds, and waited two
seconds. It then held Z for one second sixteen times with one-second gaps.
After the final gap the initial dungeon view was captured. These are the
timings used in this session, not a required minimum hold time.

To explore, X was held before each directional press and released after the
direction. The first sequence used 0.2 seconds before the direction, 0.18
seconds holding it, 0.2 seconds before releasing X, and 0.6 seconds between
commands. The sequence was Right, Up, Up, Left, Up, Right, Up. The next
sequence used 0.12 seconds before the direction, 0.15 seconds holding it,
0.12 seconds before releasing X, and 0.35 seconds between commands. It was
Right, Up, Up, Up, Left, Up, Up. Some attempts hit walls. The sequence is
sensitive to real-time input sampling and is not a guaranteed route.

With a portrait in view, Up without X was held for 0.4 seconds to move the
hand cursor onto the portrait. Z was held for 0.3 seconds to open Pentai's
resurrection screen, then held for 0.3 seconds after a one-second wait to
confirm. The next screenshot showed Pentai in the party. Further turns and
selection attempts did not establish another recruited hero.

## Receipts

The private capture contains the startup script and screenshots outside the
repository. Selected screenshot SHA-256 values are

- Initial dungeon: `ff932c1fbbc6985c845a7b3ca206f46b52d0de4b35df61d0c97f495ba7f6586d`
- Portrait selection screen: `d9c09d84083659e5df7de601f9dbe0adde15449c15dba6edd9f0c45fb2141922`
- Pentai after confirmation: `4c5052e284569e85d7b8f140e4b65c789fcc28bbeafbae625c81a76c7fe809b0`

The isolated 2048-byte backup RAM retained SHA-256
`de8e415730226a1f0e39666b1ea291b6abec07bcaeb7223dc33ea01a71f89eaa`.
No stage was cleared and no progressed backup save was observed. The
[original manual](https://mocagh.org/ftl/theronsquest-manual.pdf) describes
automatic saving on stage completion and simplified movement with Button II.
