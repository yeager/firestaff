# Nexus V1 Saved State

## Status: engine and Firestaff-native save exist

The Firestaff-native FNXS serializer persists the bounded runtime state. It
must not be confused with a decoded Saturn save record.

## State covered by FNXS

- Resume level, party coordinates, facing, game time, and state hash.
- Champion pool, party membership, leader, authenticated PLRD-derived
  champion fields, inventory, and runtime values.
- Serialized world state and the optional `NGLT` light-runtime section.

The native format is little-endian, version 3, CRC-protected, and bounded by
the serializers in `src/nexus/nexus_v1_save_load.c`.

## Continuous position in native saves

The FNXW world section version 3 optionally stores the normalized 16-byte
Saturn placement, height and heading. Call
`nexus_v1_world_bind_game_saturn_pose` after setting the world's party to
the live game's position, before serializing it. The binding rejects
inconsistent positions and directions. The FNXS checksum covers this record
as part of the world section. Version 1 and 2 worlds remain readable by the
world parser without a continuous pose. The launcher rejects pose-less
resumes before changing the current session because the source viewport and
movement require that pose. The retail action and save-event owner remains
unresolved.

`nexus_v1_save_game_to_path` binds the pose to a copy of the supplied world
and writes the native save. The retail provenance test can exercise a full
file round-trip by setting `FIRESTAFF_NEXUS_SAVE_TEST_PATH` to an unused
scratch path and `NEXUS_V1_RLOWFIX` to the original roster file.

Desktop F5 and F9 use `nexus_quicksave.fnxs` in the Nexus save directory.
This host quicksave is available for the current movement-only retail route
when the continuous pose is bound and no input or world transition is pending.
It is disabled once a retail action owner is enabled, until the associated
world state can be saved as well. Loading uses the Nexus launcher admission
path. Existing numbered slots and original Saturn BKR files are untouched.
The retail title's Continue action can also resume this host quicksave when
its FNXS header is valid. The launcher checks the complete save and continuous
pose before resuming. The original Saturn card selection panel and BKR
loading remain unimplemented, and Continue currently opens the single host
quicksave directly.
`nexus_v1_save_movement_session_to_path` validates the matching game and
mechanics poses and rejects pending input, teleports and level changes before
writing the snapshot.

## Authentic Saturn transfer verified; state semantics remain unresolved

Four authentic Mednafen Backup RAM images in the private real-data corpus
contain a `DMNEXUS__01` entry with a 20,480-byte payload. A 2026-10-29 Ymir
cold-boot trace and SH-2 caller analysis source-bind retail lookup, transfer to
WRAM-L at `0x00204000`, and checksum validation. A second trace identifies the
writer and timing of the four-byte difference at payload offset `0x58`: PC
`0x0602ec94` stores a stack-derived value nine frames after the byte copy. Its
meaning and role in load-time relocation are not established. The payload
fields and later consumer that applies loaded state to the retail engine are
not identified. Preserve the payload as opaque
read-only bytes: do not infer champion or world fields by analogy with FNXS or
another Dungeon Master version. Saturn save import remains blocked until those
fields and the post-load state mapping are source-bound.

## Save replacement

Both FNXS writers close the temporary file successfully before replacing the
previous save. Replacement uses the platform's rename operation with overwrite
support. A failed write or replacement removes the temporary file and preserves
the destination. The header rejection test also checks replacement failure
against an existing directory.

Slot scanning validates the canonical FNXS payload checksum before offering a
save in the menu. Files with a zero checksum retain the existing legacy
behavior. Optional extension data is validated when the full save is loaded.
