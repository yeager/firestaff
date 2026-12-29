# Couatl bite in Modern

On PC34 map 4, the live Couatl group at 0x102a turns toward a party
standing at (7,24). Its ACTIVE aspect selects the G626 bite without
a host damage flash. ReDMCSB DUNVIEW.C F0115:5330-5331 gives side
and back bitmaps precedence over the attack bitmap.

The source viewport now reads the Couatl's checked ACTIVE direction and
aspect, as it already does for the single Oitu and Vexirk. Modern
uses the bite pose only for the selected attack bitmap. The native
regression advances real ticks and checks three G626 frames through
the CPU and optional OpenGL presenters.

This verifies the map 4 single-member encounter. It does not establish
all Couatl group formations or retail attack timing parity.

## Map 4 silhouette check

The two rightmost columns measure intersection over union between
the original creature writer and the Modern creature material at
896×544. The writer includes the black shadow in the PC34 art.
Modern casts a separate floor shadow outside the creature mask.

| View | Party position | Previous | Current |
| --- | --- | ---: | ---: |
| G623 front | 28,15 south | 28.4% | 61.1% |
| G624 profile | 6,23 east | 44.5% | 56.4% |
| G624 reflected | 8,23 west | 49.2% | 56.7% |
| G625 rear | 28,17 north | 33.4% | 63.8% |
| G626 first bite | 7,24 north | 42.6% | 74.0% |

The first four views use controlled party positions with the native
groups in place. At (7,24) the first bite appeared at idle tick 13.
Both backends produced the same material masks for those five views
and the following two bite frames. The distant front and rear checks
cover source ownership and wing colors. The profile's lower loop and
wing tips remain visibly different from the source.

The revised G624 profile lifts and narrows the upper arch and bends
the spine forward above the low loop. The head, fin and wing roots
retain their positions. Before this change the two controlled side
views both scored 54.4%. On the active route the profile scores
were 53.8%, 56.1% and 54.5% from far to near. The regression test
requires at least 55% for the profile at all three distances.

## Active approach and retreat on map 4

Halk enters at (28,19) facing north. Group 0x102d stays under the
native simulation throughout. After one idle tick, step forward,
wait one tick, then step forward again. Wait until tick 11 and step
back on the first G626 bite. The attack ends before the next legal
backward step on this route. The last row uses a controlled camera
at (28,19) on the same tick as G845, without editing the attacker.
The tick numbers count from the controlled map entry.

| Tick | View | Indexed size | Source pixels | Mask IoU |
| ---: | --- | ---: | ---: | ---: |
| 1 | G840 profile | 49×40 | 683 | 55.5% |
| 2 | G841 profile | 73×61 | 1,510 | 57.9% |
| 4 | G624 profile | 112×93 | 3,546 | 56.5% |
| 11 | G626 bite | 64×90 | 2,557 | 74.0% |
| 12 | G845 bite | 42×59 | 1,093 | 73.9% |
| 12 | G844 controlled bite | 28×39 | 493 | 71.9% |

The six CPU and OpenGL material masks agreed at 896×544. The
centred active creature uses I34E G0219 set 1, the F0115 offsets
and F0675 scaling. Existing off-map checks use stored GROUP records
and have different ownership counts. These measurements use the
native engine and local PC34 data. Retail timing remains unverified.
