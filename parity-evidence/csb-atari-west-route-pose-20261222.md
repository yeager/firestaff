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

## RAM-validated west passage and imaginary wall

A later original-STX Hatari run checked the diagnostic direction/X/Y words
after every command. Input was repeated when a turn had not settled. The
party reached `(11,14)` west, `(11,13)` north, `(11,13)` west, `(8,13)` west,
`(8,14)` south and `(8,15)` south. The source fake-wall byte at `(8,14)` is
`0xc1`: square type six, imaginary bit set, open bit clear. ReDMCSB
`CLIKMENU.C:F0366:286-287` admits movement when the imaginary bit is set.

| RAM-checked Hatari pose | Full 320x200 RGB SHA-256 |
| --- | --- |
| `(11,13)` north | `bf6ac8f601affe0d53681b26e59d9f0cf1d4ea8a4fce73f0437885006d1718e4` |
| `(11,13)` west | `224b144dee3119006685281452da366b4b9f6757ce4f0bdfc8aab19f8d18795c` |
| `(8,13)` west | `af4f26eae03e25e90392f497d54635bbcd5e3049b36b0eed4a3de03b006495af` |
| `(8,14)` south, inside imaginary wall | `bb405c055b655c64280e5fe973dabfdb6262f7125b5218c3c09b138912e37e03` |
| `(8,15)` south | `0bec69affbe4180a693b930e5510bdbee5f8fb9d55237b354436f89f58047e43` |

The native original-STX boot probe produced the same complete RGB hash at
each listed pose. The focused original-media regression now locks these
five comparisons. This verifies the visual result of crossing the authentic
imaginary wall with an empty party. It does not activate the button door at
`(7,15)` or the remote G0196 wall sensor.

## Recruited party at the western button door

After selecting the first Mirror champion's Resurrect option in the same
original STX, a RAM-checked Hatari route reached `(8,15)` south. With the
pointer aligned at source `(152,151)`, the complete Hatari and native RGB
frames share SHA-256
`7ccbac48e9c01791f4e3d282673bbe6498abd8098c5acffb0b7517394dee9a4c`.
One right turn leaves the party at `(8,15)` west, facing the closed C05
button door at `(7,15)`. Its full-frame hash is
`b98b5c61bb48de89885d54738df3ab950a04eca1b1af4788d669272a0e70997a`
in both implementations. Hatari RAM checked both positions and directions;
the native boot probe checked them independently. The door click and its
open panel were checked in a later Hatari run. ReDMCSB
`CLIKVIEW.C:F0377:385` queues `F0268`'s door toggle after the leader
clicks the front switch. The pointer was aligned to source `(167,82)` by
observing its actual sprite in the emulator frame.

| Recruited party at the west button | Full 320x200 RGB SHA-256 |
| --- | --- |
| `(8,15)` west, pointer over switch | `ed59a61682498974fcefbd29077c6c08489fdc1e857c620bcd3a5b138c48a5b0` |
| `(8,15)` west, door fully open | `a6795a350d29c9037b6251a6bbcce9e67fb0206d23c8b1d76749d7386eef98a7` |
| `(7,15)` west, first step through | `54135cd1daddd141ad630fc7ae874a6fbc4a1fd5208b043d67abc2240fec2ccf` |

The original-STX Hatari frames and native boot-probe frames share the
complete RGB hash at all three checkpoints. Hatari RAM checked the final
party position and direction. The focused original-media regression locks
the hashes and native party poses. The western stair and G0196 wall sensor
remain to be reached and compared in the emulator.

## Western stair transition

One further west step from `(7,15)` enters the stair at `(6,15)`.
ReDMCSB `CLIKMENU.C:F0364` applies the stair move and `DUNGEON.C:F0154/F0155`
resolves the destination on map 1. An original-STX Hatari RAM capture after
the step read direction `3`, X `5`, Y `12`. The native original-STX boot probe
independently reports `map=1 party=5,12,3 champions=1`; the focused test
checks its map and party pose.

This arrival is not a fixed full-frame RGB checkpoint. Original
`DUNGEON.DAT` contains seven initial monster groups within the nearby
map-1 rectangle X `1..4`, Y `10..14`, including `(3,12)` and `(3,13)`.
Independent Hatari and native captures at the same party pose show different
group arrangements and effects. The Hatari arrival frame SHA-256 was
`b53942a5bfd4e3ba09efddbafedc78b2f1b33ab3e92941fdf2f9775d07205322`;
two native captures differed from it and from each other. Match the monster
state and simulation tick before using a stair-arrival image as a visual
parity assertion. The route onward to the G0196 sensor remains open.

A later original-STX Hatari run reached the same stair pose with two visible
monsters in front of the single recruited champion. The next west command
showed the game's Chaos Creators end credits. The former party-pose RAM
address then contained unrelated values; it must not be interpreted as a
map-1 movement trace after death. ReDMCSB `CLIKMENU.C:F0366:291-313`
blocks movement into a group and schedules an adjacent-party reaction.
`CHAMPION.C:1662-1667` marks the party dead when the last champion's
health reaches zero. A separate native original-media boot probe remained
at `map=1 party=5,12,3` after the same west command, consistent with a
blocked step, but the independent runs had different elapsed combat time
and monster states. Recruit more champions or resolve the encounter in
Hatari before using this route to reach the remote G0196 wall sensor.
