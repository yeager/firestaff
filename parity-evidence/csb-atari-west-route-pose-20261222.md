# Atari CSB west-route pose check (2026-12-22)

The original English ST 2.1 STX ran in Hatari 2.6.1 with the local TOS 2.06
image. Captures used the original 320x200 game raster from the emulator's
832x588 screenshot. Transient RAM dumps and screenshots stayed under
`/dev/shm/firestaff-hatari`; no game media or emulator state is in Git.

Two frames initially appeared to match native boot-probe poses `(11,14)`
north and `(11,13)` north at every RGB pixel. That inference was wrong:
stone passages at different map positions can have identical 320x200 frames.
The associated checkpoints were removed from the original-frame test.

The emulator RAM bytes at `0x36cb6..0x36cbb` in this Hatari run behave as
three big-endian 16-bit direction, X and Y values:

| Original-STX Hatari action | Direction | X | Y | Observed full-frame SHA-256 |
| --- | ---: | ---: | ---: | --- |
| Apparent north-step frame | 2 | 13 | 13 | `bf6ac8f601affe0d53681b26e59d9f0cf1d4ea8a4fce73f0437885006d1718e4` |
| One left turn | 1 | 13 | 13 | `4554f79f2e1cd0c925464350cc5fd821d8fce40d2c426f4ec4979f418bcfa8e0` |
| One forward step | 1 | 14 | 13 | `30c9d8996c48779126d3afe231112c3a9eb83010635ceff07651e08919674446` |

The turn changes only the candidate direction word; the forward step
changes only the candidate X word. A separate earlier original-STX dump at
the previously established east passage pose contained direction 1, X 14,
Y 7 at the same offsets. This supports using these bytes to check pose in
this emulator process, rather than identifying a dungeon position from the
image alone. ReDMCSB `CLIKMENU.C:F0366` moves the party and
`CHAMPION.C:F0284` changes facing direction. The RAM offsets are diagnostic
for this STX/Hatari setup, not a runtime dependency or a cross-edition ABI.

The native original-media Entrance/Mirror regression still passes after
removing the ambiguous checkpoints. The west-route Hatari captures need
pose validation before they can prove same-pose visual parity. A natural
closed G0196 ornament panel remains uncaptured.
