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
