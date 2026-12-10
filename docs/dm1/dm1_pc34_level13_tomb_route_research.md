# PC34 Level 13, Tomb and Firestaff route research

Route plan from original PC34 data, 2026-12-10. The stair chain and Tomb
interactions below still need native verification. The existing assisted
Hall-of-Champions route reaches Level10 Snake; a separate staged route
reaches Level13.

## Sources and numbering

- The published Ian Clark route says to use a Skeleton Key at the first Level 13 Chaos visit, return upward to the Arena, ascend to the Tomb, use the three carried RA Keys, open the Ruby Key door, use the Master Key at either side of the Firestaff chamber, take the Firestaff and Winged Key, then use the Winged lock to enter Level 14. [DMWeb: Ian Clark walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/)
- Greatstone’s map pages are one-based (`map_13` is the game’s Level 13); Firestaff’s PC34 runtime map indices are zero-based. The current verified arrival `(map12,5,3,d2)` corresponds to Greatstone map 13. [Greatstone map-file documentation](http://greatstone.free.fr/dm/d_mapfile.html), [Greatstone Level 7 / Tomb map](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_7.html), [Level 8 / Arena map](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_8.html), [Level 9 map](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_9.html), [Level 10 map](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_10.html), [Level 11 map](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_11.html), [Level 12 map](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_12.html), [Level 13 / Chaos map](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_13.html), [Level 14 / Dragon map](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_14.html)
- Coordinates and Thing handles below were read in memory from the local DOS PC34 `DUNGEON.DAT` using Firestaff’s `F0500/F0502/F0504` loaders and `F0511/F0512` links. Only derived coordinates, decoded sensor fields and handles are recorded here; no game-data bytes were copied or saved.

Thing-cell bits15:14 select the wall face used by an actuator. A sensor's
separate TargetCell describes its remote effect, not its approach face.
The approaches below follow the Thing cell and adjacent PC34 terrain.

## Carried-item checkpoint at the current Level 13 arrival

Check these real unique owners before route entry and retain them through the Tomb route:

| Item | PC34 Thing | Original source location |
|---|---:|---|
| First RA Key | `0x28fe` | map 2 `(28,30)` |
| Level 9 RA Key | actual dynamic handle, confirmed as `0x2850` in the current campaign | map 8 `(11,16)` |
| Level 12 RA Key | `0x28a8` | map 11 `(1,23)` |
| Ruby Key | identity `0x28a7` (map-chain handle `0xa8a7`) | map 10 `(22,19)` |
| Master Key | identity `0x2913` (map-chain handle `0x6913`) | map 11 `(11,12)` |
| Skeleton Key | keep its live carried handle; source is the Arena chest | map 7 `(3,2)` |

Use `dm1cavern_owners(state, handle) == 1` for the one-owner invariant, and also `dm1fd_inventory_has_thing` for the keys that must be carried. The owner census includes party, hand, map chains and other physical owners; an item left on a floor must not satisfy a carried-key guard.

## Level 13 first visit: Skeleton lock and return route

PC34 map 12 has the Skeleton Key wall sensor at `(1,8)`: sensor Thing `0xCCB9` (index 185), type 4, item data 183, `onceOnly=1`, target `(1,9)`, target cell 0. The target square is a closed fake wall. The west adjacent square `(0,8)` is corridor; a concrete wall interaction approach is `(0,8,d1)` facing east. From the verified arrival `(5,3,d2)`, a static-safe route to that approach follows `(5,4)`, `(5,5)`, west along row 6 to `(0,6)`, then `(0,7)`, `(0,8)`. Click the rendered wall sensor with the live Skeleton Key and require its native consumption and target fake-wall change.

The local PC34 map data does **not** contain a direct Level 13 → Arena teleporter. Instead, the opened fakewall at `(1,9)` connects through the west corridor to the up stair at `(3,8)`. Sensor/stair decodes for the following maps give a concrete natural return chain matching Ian’s “emerge at the end of Level 8” instruction. Treat this as the next route to validate through native stair receipts; do not encode a synthetic map jump from the lock. The floor coordinates/targets are exact PC34 data; walking between them still needs live movement evidence.

| Return upward from first Level 13 visit | Stair entered (runtime map, x,y) | Native resolved landing (map, x,y,direction) |
|---|---|---|
| Level 13 → 12 | `(12,3,8)` | `(11,8,18,d0)` |
| Level 12 → 11 | `(11,8,16)` | `(10,18,26,d0)` |
| Level 11 → 10 | `(10,18,24)` | `(9,18,24,d2)` |
| Level 10 → 9 | `(9,18,22)` | `(8,16,27,d0)` |
| Level 9 → Arena (Level 8) | `(8,16,25)` | `(7,8,19,d2)` |
| Arena → Tomb (Level 7) | `(7,12,20)` | `(6,27,26,d1)` |

After the Firestaff/Winged Key pickup, return through Arena and descend using the paired PC34 stairs: `(6,27,26)→(7,12,20,d1)`, `(7,8,19)→(8,16,25,d2)`, `(8,16,27)→(9,18,22,d2)`, `(9,18,24)→(10,18,24,d2)`, `(10,18,26)→(11,8,16,d2)`, `(11,8,18)→(12,3,8,d2)`. On Level 13, take `(12,6,11)→(13,6,9,d1)` to Level 14; alternative down stair is `(12,3,10)→(13,3,8,d2)`. This is a proposed all-native route derived from PC34 stair records, not yet a played/verified route. Preserve the observed pose at each landing and use normal movement/action cooldowns.

## Tomb / Firestaff locks and items (PC34 map 6; Greatstone `map_7`)

| Purpose | Sensor/item at | PC34 handle and decoded detail | Interaction approach / target |
|---|---|---|---|
| Ruby Key “Danger” door | `(3,4)` | sensor `0x8D3A`, index 314, type 4, data 189; target door `(4,4)` | `(3,5,d0)` is the adjacent corridor face, looking north at the lock. Open with the carried Ruby Key. |
| Three eastern RA-Key sockets | `(27,14)`, `(27,19)`, `(27,22)` | `0x8D14`/276, `0x8CC9`/201, `0x8E89`/649; all type 4, data 190, once-only; targets `(26,14)`, `(26,19)`, `(26,22)` | Each wall has corridor immediately south; approach `(27,y+1,d0)` facing north and activate with one carried RA Key. Require the exact key consumption and target door opening each time. |
| Additional data-190 lock (route ambiguity) | `(3,7)` | sensor `0x0C95`, index 149, type 4, data 190, once-only; target `(2,7)` | It shares the RA-key data with the three eastern locks but appears as an additional socket. The walkthrough does not disambiguate it; establish whether this is an optional/alternate lock before spending a fourth key. |
| Turquoise-key doors | `(8,4)`, `(12,4)`, `(16,4)`, `(20,4)` | sensors `0x8CB2`/178, `0x8CB4`/180, `0x8CB5`/181, `0x8CB6`/182; type 4, data 180; targets one cell west | Optional loot branch; one Turquoise Key, so choose only the desired door. Not required for the Firestaff route. |
| Master-key chamber, either side | `(13,16)` or `(15,16)` | `0xCE9C`/668 or `0x4CB7`/183; type 4, data 191; targets `(13,15)` or `(15,15)` | The first sensor has west cell3, giving approach `(12,16,d1)`; the second has east cell1, giving `(16,16,d3)`. Use the carried Master Key on one side and enter the chamber. |
| Firestaff | `(14,16)` wall | original weapon Thing `0x1467` (weapon index 103) | Adjacent corridor is `(14,15)`; face south and use the rendered wall-item pickup. Require one party owner and removal from the wall. |
| Final RA Key | `(28,8)` wall | original Junk Thing `0x287A` (index 122) | The north neighbor `(28,7)` is the available corridor approach; face south for the wall pickup. This is the additional RA Key located in the Tomb, after the three entry keys. |
| Winged Key | `(0,1)` floor | original Junk Thing identity `0x2884` (map-chain handle `0xA884`, index 132) | Floor pickup from an adjacent passable square after following Ian’s opened western passage/button sequence. |

The two natural Arena-to-Tomb upward stairs are PC34 map 7 `(7,23)→map6 (22,29,d3)` and `(12,20)→map6 (27,26,d1)`. The second lands close to the eastern data-190 sockets; preserve the real stair transition and party pose rather than setting a map index.

## Return to Level 14

The Winged lock is on PC34 map 13 (Greatstone `map_14`) at `(4,9)`: sensor Thing `0xCC74` (index 116), type 4, data 185, once-only, target `(2,9)`. The sensor has west cell3: use approach `(3,9,d1)` facing east. The south neighbor is corridor but does not face this sensor. Use the actual Winged Key and require the target passage to open.

To enter this map from Level 13, the native stair at map 12 `(6,11)` resolves to map 13 `(6,9,d1)`, just east of the Winged lock. The alternative `(3,10)` lands at `(3,8,d2)`. The local map lists a wall lever at `(12,1)` (sensor `0x4E84`, index 644) for revealing the main Dragon level after the Winged passage. Greatstone’s Level 14 page also shows the later three-sensor door at `(22,6)` (data 125/126/127), but that is beyond the requested Level 14 entry checkpoint.


## ReDMCSB interaction interpretation

The local source audit of ReDMCSB `DEFS.H` identifies wall sensor type 4 as `C004_CLICK_WITH_SPECIFIC_OBJECT_REMOVED`; the shared `SENSOR` encoding stores `typeData` as 7-bit type plus upper data bits, and remote target coordinates/cell in the final word. Thus the key-lock rows above are hypotheses based on decoded PC34 sensor records, but a valid test must record the native specific-object removal and the remote door/fake-wall mutation. Firestaff’s existing sensor audit records the bit layout and matching decoder (`docs/dm1-v1-dungeon-audit/dungeon_sensors.md`); its original-input audit pins visible wall interaction to the viewport click route through ReDMCSB `CLIKVIEW.C` (`docs/reports/dm1-v1-original-input-route-redmcsb-audit-2026-05-05.md`).

## Recommended test order and unresolved checks

1. At `(map12,5,3,d2)`, assert the five carried source keys above remain uniquely owned; record live enemy/game state without resetting it.
2. Use the actual Skeleton Key at `0xCCB9`; record the wall receipt, consumed key, changed fake wall and every native move/stair/teleporter until the Arena is actually reached. Do not equate opening the wall with arrival on map 7.
3. Follow the proposed native chain through maps 11→10→9→8→7, preserving every actual landing pose, then use `(7,12,20)` to enter Tomb map 6 at `(27,26,d1)`. Verify carried Ruby/Master and all three RA handles before consuming them.
4. Open the Ruby-key door, then the three known data-190 sockets in the route required by the live map. Track the extra `(3,7)` data-190 socket separately; do not silently consume a fourth RA Key.
5. Use one Master-Key side lock, retrieve `0x1467` by visible wall pickup, then recover Winged Key identity `0x2884` (its map-chain handle is `0xA884`) through the passage/button sequence. Keep unique ownership receipts for both.
6. Return through the Arena and the explicit paired stair chain above to Level 13, then descend via `(6,11)` and use `0xCC74` to reach Level 14. Assert every real transition, carried key, and final pose.

Greatstone describes the intended order and object names, but it is the Amiga 2.0 resource view; the sensor handles/targets above are from local DOS PC34 and should be confirmed by native interaction receipts before being treated as verified behavior.
