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
| G624 profile | 6,23 east | 44.5% | 54.4% |
| G624 reflected | 8,23 west | 49.2% | 54.4% |
| G625 rear | 28,17 north | 33.4% | 63.8% |
| G626 first bite | 7,24 north | 42.6% | 74.0% |

The first four views use controlled party positions with the native
groups in place. At (7,24) the first bite appeared at idle tick 13.
Both backends produced the same material masks for those five views
and the following two bite frames. The distant front and rear checks
cover source ownership and wing colors. The profile's lower loop and
wing tips remain visibly different from the source.
