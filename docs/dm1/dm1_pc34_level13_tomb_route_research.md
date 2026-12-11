# Dungeon Master PC34: Level 13, Tomb and Firestaff route

## Current status

The natural Hall-of-Champions campaign has now passed the original Tomb route through the Firestaff pickup. Attempt25 (exit 0; 265.80 seconds; peak RSS 40,944 KiB) verified all six upward stair transitions from Level 13 and reached Tomb runtime map 6 `(27,26,d1)` at tick 68598 with three RA Keys, Ruby Key, Master Key and Axe. Original-media attempt2 of the joined Tomb/Firestaff route passed (exit 0; 244.79 seconds; peak RSS 41,628 KiB), ending at map 6 `(14,15,d2)` tick 69297. It verified the three RA locks, Ruby door and scroll/button branch, fourth RA Key and socket, east Master Key door, and original Firestaff pickup. The original Firestaff `0x1467` and Axe `0x141e` were each uniquely carried at the endpoint. The Winged Key passage, Level 14/Dragon route, Power Gem exchange and ending remain unverified.

The earlier Arena visit is now verified in the same campaign: the party took Skeleton Key `0x28cf` from the original chest, then consumed it through native C003/C004 interactions to open the two Arena shortcut fake walls `(6,20)` and `(10,18)`. On return from Level 13, both walls remained open at the Arena landing `(8,19,d2)`. Native movement reached the real party-entry plate at `(14,20)`, which toggled the final stair pit `(13,20)` from `0x58` to `0x50`; the party then used the original stair `(12,20)` and arrived in the Tomb at `(27,26,d1)`.

The latest run also passes the original Level 11 Clockwise sequence and Level 12 Topaz/Emerald encounters. Topaz-room Animated Armour group 54 was defeated and its original Topaz Key recovered; original Armour group 20 was defeated and its Emerald Key recovered. The moving-pit crossing, Master Key pickup and natural Level 13 entry also pass. Test-only resource refills were used where logged; party position, inventory and enemy state were advanced through native game actions.

The PC34 timeline-capacity correction follows ReDMCSB's source formula for the new-game counts (`467` events) and enabled the native Clockwise map handoff. C14 sensor scheduling was also corrected so sensor-inserted events keep their owners' event indices synchronized. These fixes preserve real inputs and world state; they are not route teleports.

## Sources and numbering

- Ian Clark's walkthrough describes using a Skeleton Key at the first Level 13 visit, returning through the Arena to the Tomb, using the RA Keys and Ruby Key, opening either Master Key side, taking the Firestaff and Winged Key, and using the Winged Key to enter Level 14: [DMWeb walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/).
- Greatstone numbers maps from one; Firestaff's PC34 runtime map indices start at zero. Thus runtime map 12 is Level 13 / Greatstone `map_13`, runtime map 6 is the Tomb / `map_7`, runtime map 7 is the Arena / `map_8`, and runtime map 13 is Level 14 / `map_14`. See [Greatstone map-file notes](http://greatstone.free.fr/dm/d_mapfile.html), [Level 7 / Tomb](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_7.html), [Level 8 / Arena](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_8.html), [Level 9](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_9.html), [Level 10](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_10.html), [Level 11](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_11.html), [Level 12](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_12.html), [Level 13 / Chaos](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_13.html), and [Level 14 / Dragon](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_14.html).
- Coordinates, handles and sensor fields below come from the local DOS PC34 `DUNGEON.DAT`, loaded in memory through Firestaff's `F0500/F0502/F0504` and `F0511/F0512` routines. Only decoded metadata is recorded; no game-data bytes were copied or saved.

Thing-cell bits 15:14 select the wall face used by an actuator. A sensor's separate `TargetCell` describes its remote effect, not its approach face. Wall lock approaches below follow the Thing-cell and adjacent PC34 terrain.

## Carried-item checkpoint

At the verified Level 13 arrival `(map12,5,3,d2)`, the party has the following unique carried items:

| Item | PC34 identity | Original source location |
|---|---:|---|
| First RA Key | `0x28fe` | map 2 `(28,30)` |
| Level 9 RA Key | `0x2850` (actual handle discovered from the live chain) | map 8 `(11,16)` |
| Level 12 RA Key | `0x28a8` | map 11 `(1,23)` |
| Ruby Key | `0x28a7` (map-chain handle `0xa8a7`) | map 10 `(22,19)` |
| Master Key | `0x2913` (map-chain handle `0x6913`) | map 11 `(11,12)` |
| Level 11 Skeleton Key | `0x28a6` | map 10 `(25,4)`; consumed at the Level 13 entrance lock |
| Axe | `0x141e` | acquired during the natural HoC route |

The Arena chest at map 7 `(3,2)` contains a different original Skeleton Key, `0x28cf`, in container `0xA406` (identity `0x2406`). The chest has only that Junk-subtype-16 item. This key is used to prepare the Arena shortcut; it is not the Level 11 key used at the Level 13 lock.

Use `dm1cavern_owners(state, handle) == 1` for unique physical ownership and `dm1fd_inventory_has_thing` to establish that required keys are actually carried. A floor owner does not satisfy a carried-key guard.

## Level 13 first visit and verified return so far

The Level 13 Skeleton Key wall sensor is at runtime map 12 `(1,8)`: sensor Thing `0xCCB9` (index 185), type 4, item data 183, once-only, target fake wall `(1,9)`, target cell 0. Approach it from the west corridor at `(0,8,d1)`, facing east. From arrival `(5,3,d2)`, a static-safe approach follows `(5,4)`, `(5,5)`, west along row 6 to `(0,6)`, then `(0,7)`, `(0,8)`. The real `0x28a6` key is consumed by the visible wall interaction and the fake wall opens.

There is no direct Level 13-to-Arena teleporter in the local PC34 map data. All six upward stair handoffs have now been observed natively in the current campaign:

| Transition | Stair entered (runtime map, x,y) | Observed landing (runtime map, x,y,direction) |
|---|---|---|
| Level 13 → 12 | `(12,3,8)` | `(11,8,18,d0)` |
| Level 12 → 11 | `(11,8,16)` | `(10,18,26,d0)` |
| Level 11 → 10 | `(10,18,24)` | `(9,18,24,d0)` |
| Level 10 → 9 | `(9,18,22)` | `(8,16,27,d0)` |
| Level 9 → Arena (Level 8) | `(8,16,25)` | `(7,8,19,d2)` |
| Arena → Tomb (Level 7) | `(7,12,20)` | `(6,27,26,d1)` |

Attempt25 reached the fifth landing at tick 68555, verified the pit plate interaction at tick 68593, and completed the sixth stair at tick 68598. The transition was a native F0705 handoff, with the carried-key/Axe guard still satisfied. This verifies the route to the Tomb entrance, not the locks or pickups inside it.

The prior resolver correction for Level 11-to-Level 10 is north-facing (`d0`): ReDMCSB `CLIKMENU.C F0364:124-140` resolves through F0154 and calls `DUNGEON.C F0155:1560-1582`; the destination stair's `0x08` orientation selects floor neighbor `(18,23)`, so F0155 returns north.

### Arena shortcut and unresolved sixth stair

The Arena shaft's original fake walls `(6,20)` and `(10,18)` block the direct main-map route to stair `(12,20)`. Skeleton-key sensors 266/265 at `(6,21)` target those two walls: C003 sensor266 checks the specific item without removing it; C004 sensor265 consumes it. Both use icon 183, are once-only with delay 1 and target cell 2. Their west-face approach is `(5,21,d1)`.

The shortcut setup is verified in the same original-media campaign: the party took `0x28cf` from the chest with rendered chest-slot input, then the native wall input consumed it and opened both fake walls. It returned to `(5,20,d3)` and descended the original Arena stair `(4,20)`. The current fifth-stair landing is at `(8,19,d2)`, inside the shaft; a native live-state walk from there to `(7,12,20)` remains unverified.

Greatstone's Arena map supports the eastern connection through `(8,20)`, `(9,20)`, `(10,20)`, `(10,19)`, the opened `(10,18)`, `(10,17)`, and corridor `(14,17..20)` to stair `(12,20)`. It is layout evidence, not proof that the current PC34 state can traverse it with its live groups and timed terrain.

PC34 sensor231 is a repeatable C003/data-0 party-entry plate at Arena `(14,20)`, targeting pit `(13,20)` with toggle effect. ReDMCSB `MOVESENS.C F0276:1674-1689/1775-1786` supports this behavior. Attempt25 recorded the real plate entry and pit change `0x58→0x50`; this closed the pit before the native stair transition. The event and resulting map handoff are now verified.

## Verified Tomb route and remaining western passage

Attempt2 exercised this route in the original PC34 media from the live Tomb arrival. The three carried RA Keys opened their eastern sockets; the Ruby Key opened the repeatable Ruby door; native movement and wall interactions opened the ordinary door at `(23,1)` and scroll-button branch (button Thing `0x0331`, fake wall `(28,5)`). The run collected original scroll Things `0x1c16`, `0x1c18`, `0x1c19` and `0x1c1a`, then the additional RA Key `0x287a`; the fourth RA socket consumed key `0x149` and opened its target. The eastern Master Key sensor `0x4cb7` opened door `(15,15)`. A rendered wall pickup removed original Firestaff `0x1467` from `(14,16)` and left it uniquely carried. See the attempt log `.codex-scratch/natural-tomb-firestaff.log`; this is native run evidence, distinct from the map/source references below.

The northern/western route to the Winged Key is still a source-plan: Ian Clark's order is to recover it through the passage/button sequence, then return to the Level 13 stairs. No native evidence yet verifies that passage, the Winged Key pickup, or the Level 14 entry.

| Purpose | Sensor/item at runtime map 6 | PC34 handle and decoded detail | Interaction approach / target |
|---|---|---|---|
| Three eastern RA-Key sockets | `(27,14)`, `(27,19)`, `(27,22)` | `0x8D14`/276, `0x8CC9`/201, `0x8E89`/649; type 4, data 190, once-only; targets `(26,14)`, `(26,19)`, `(26,22)` | Verified in attempt2: used the three carried RA Keys and observed openings. |
| Ruby Key “Danger” door | `(3,4)` | sensor `0x8D3A`, index 314, type 4, data 189, `onceOnly=0`; target door `(4,4)` | Verified in attempt2 from `(3,5,d0)`: door opened; sensor remains repeatable (`onceOnly=0`). |
| Additional RA Key pickup | `(28,8)` alcove | full handle `0x287A`, Junk type/index 10/122, Thing-cell 0 | Verified in attempt2 after opening the Ruby door and scroll route; original item was picked up. |
| Fourth RA-Key socket | `(3,7)` | sensor `0x0C95`, index 149, type 4, data 190, once-only; target door `(2,7)` | Verified in attempt2 after the extra RA pickup; key `0x149` consumed and target opened. |
| Optional Turquoise-key doors | `(8,4)`, `(12,4)`, `(16,4)`, `(20,4)` | sensors `0x8CB2`/178, `0x8CB4`/180, `0x8CB5`/181, `0x8CB6`/182; type 4, data 180; target one cell west | Optional loot branch; one Turquoise Key, not required for Firestaff. |
| Master-key chamber, either side | `(13,16)` or `(15,16)` | `0xCE9C`/668 has Thing-cell 3; `0x4CB7`/183 has Thing-cell 1. Both type 4, data 191; targets `(13,15)` and `(15,15)`, target cell 0. | East lock verified in attempt2: approach `(16,16,d3)`, opened door `(15,15)`. West lock not needed. |
| Firestaff | `(14,16)` wall | original weapon Thing `0x1467` (weapon index 103) | Verified in attempt2 by rendered wall-item pickup from `(14,15)`; original item uniquely carried at endpoint. |
| Winged Key | `(0,1)` floor | identity `0x2884`, map-chain handle `0xA884`, index 132 | Source-plan only: reach through Ian's western passage/button sequence and pick up from an adjacent passable square. |

The same native run recorded ordinary door `(23,1)` opening, scroll button Thing `0x0331` opening fake wall `(28,5)`, and pickup of original scrolls `0x1c16`, `0x1c18`, `0x1c19`, `0x1c1a`. The end checkpoint is map 6 `(14,15,d2)`, tick 69297, with Firestaff and Axe uniquely carried. The attempt does not establish a Level 14 transition or Firestaff completion.

The two natural Arena-to-Tomb stairs are runtime map 7 `(7,23)→map6 (22,29,d3)` and `(12,20)→map6 (27,26,d1)`. The latter lands close to the eastern RA-Key locks.

## Return from the Tomb and entry to Level 14

The proposed return from Tomb to Arena and descent back to Level 13 follows paired PC34 stairs:

| Transition | Stair entered | Resolved landing |
|---|---|---|
| Tomb → Arena | `(6,27,26)` | `(7,12,20,d1)` |
| Arena → Level 9 | `(7,8,19)` | `(8,16,25,d2)` |
| Level 9 → 10 | `(8,16,27)` | `(9,18,22,d2)` |
| Level 10 → 11 | `(9,18,24)` | `(10,18,24,d2)` |
| Level 11 → 12 | `(10,18,26)` | `(11,8,16,d2)` |
| Level 12 → 13 | `(11,8,18)` | `(12,3,8,d2)` |

At runtime map 12, stair `(6,11)` resolves to Level 14 runtime map 13 `(6,9,d1)`; alternative stair `(3,10)` resolves to `(3,8,d2)`. These transitions are decoded from PC34 source data and remain to be played and receipt-verified as part of the complete route.

The Winged lock is on runtime map 13 `(4,9)`: sensor Thing `0xCC74` (index 116), type 4, data 185, once-only, target `(2,9)`, target cell 1. Its wall face requires approach `(3,9,d1)`, facing east; the south neighbor `(4,10)` does not face the sensor. Use the actual Winged Key and verify the target passage opens. The wall lever at `(12,1)` is sensor `0x4E84` (index 644) for revealing the main Dragon level after entry. Greatstone also shows later three-sensor door `(22,6)` (data 125/126/127), beyond the Level 14 entry checkpoint.

## Source interpretation and remaining work

ReDMCSB `DEFS.H` identifies wall sensor type 4 as `C004_CLICK_WITH_SPECIFIC_OBJECT_REMOVED`; the shared sensor record stores type/data separately from target coordinates and target cell. Require native key removal and the remote door/fake-wall mutation for each lock. Firestaff's decoder evidence is in [the sensor audit](../dm1-v1-dungeon-audit/dungeon_sensors.md); original visible wall interaction follows the rendered viewport input route audited in [the input-route report](../reports/dm1-v1-original-input-route-redmcsb-audit-2026-05-05.md).

Continue from the verified Firestaff checkpoint through the western Tomb passage to the Winged Key, preserving the actual pose, inventory and groups. Then verify the real Level 13 stair return, Winged Key C004 interaction and Level 14 handoff. The Square Key, Zo Kath Ra/Power Gem, Firestaff upgrade, Dragon encounter and ending remain source-only or unverified against original PC34 media; keep each as a separate guarded native checkpoint.
