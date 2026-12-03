# Theron delayed-door target provenance guard (2026-12-03)

The native Track 02 source-actuator dispatcher now changes a delayed door only
when the live door still matches a category-door record in the authenticated
world source ledger. The match covers dungeon, level, coordinates, valid source
origin, source reference, next reference, source index, category, position,
raw-record length, and every raw record byte. A mismatched or missing record
leaves the event pending and does not change the door.

The regression uses the authentic US Track 02 delayed-door scenario and
independently corrupts sixteen live identity fields: runtime dungeon, level,
X and Y; source dungeon, level, X and Y; source reference, next reference,
source index, position, raw-record length and final raw byte; origin-valid flag;
and category. Each due event is rejected while the door
remains closed; after restoring the authentic record, the original four-tick
door transition proceeds. The focused real-media CTest passed three repeated
loops on TRV2 with both authenticated US and JP Track 02 files supplied.

The dispatcher also requires the live source actuator itself to continue
matching its authenticated ledger record before an event is eligible for
dispatch. The regression mutates one byte in the live actuator's raw source
record after queueing; the due event remains pending and the door stays closed.
Restoring that byte allows the existing four-tick transition to proceed. This
actuator-provenance case passed in the same three TRV2 real-media loops.

This is a native data-integrity guard and a scoped regression result. It does
not establish that retail delayed-door timing, actuator interpretation, or
all door behavior matches Theron's Quest, and it does not establish full
gameplay parity. The authentic media hashes and admitted runtime bindings are
listed in the [real-data inventory](../theron/THERON_REALDATA_INVENTORY.md).
