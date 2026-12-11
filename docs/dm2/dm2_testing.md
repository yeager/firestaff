# DM2 playability and parity testing

Use the shared [campaign test procedure](../testing/campaign_parity_procedure.md)
for build separation, original-media handling, source regressions, continuous
input replays, evidence records and publication gates. The previous stub-only
plan and extraction-to-fixtures instructions are obsolete. Current CMake
registration and test sources, [DONE-dm2](../../DONE-dm2.md) and
[TODO-dm2](../../TODO-dm2.md) define the implemented scope.

DM2 has original-media startup and selected runtime coverage across DOS,
Amiga, FM Towns and Macintosh. Full command-panel/combat/campaign/presentation
parity is still open. A native CLI boot or a source helper does not establish
a completed playable campaign. Savegame feature work and RAR handling remain
deferred.

## Select the source and edition

Pin the actual SKProject variant, function and revision used for each assertion.
SKULL.ASM, SKULLWIN, SKWIN and SKWINSPX variants are not interchangeable.
Use edition-authenticated program/graphics/dungeon data and an original-binary
trace for disputed behavior. The [source-lock notes](dm2_source_lock.md) and
individual DM2 subsystem documents are research pointers; verify their claims
against current code and registrations before treating them as current gates.
Use the matching manual, DMWeb and Greatstone as gameplay/format references.

In particular, keep the canonical File_header/GDAT path separate from legacy
G1 helpers, and retain variant-specific event IDs and coordinate owners for
map, minion and command-panel tests. The open production map-click transaction
is documented in TODO-dm2; a helper receipt or generic host overlay is not its
completion.

## Existing test entry points

Discover the configured command and environment before building:

```bash
ctest --test-dir "$build_dir" -N -R '^dm2_v1_'
ctest --test-dir "$build_dir" --show-only=json-v1 \
  -R '^dm2_v1_skproject_core$'
```

Examples present in CMake:

| CTest name | Scope to read before use |
| --- | --- |
| `dm2_v1_skproject_core` | Constructed SKProject core behavior; not an original campaign. |
| `dm2_v1_gdat_querydb_receipts` | GDAT query receipts; not complete rendering. |
| `dm2_v1_g1_direct_door_runtime_real_data` | Canonical original File_header is rejected by the legacy G1 door route. |
| `dm2_v1_g1_direct_actuator_runtime_real_data` | Canonical input versus the legacy G1 actuator boundary. |
| `dm2_v1_fmtowns_native_cli_boot` | Authentic FM Towns bounded CLI/startup route. |

Full and sanitizer builds run on the designated build host with `-j1`; original
media stays local and must not be copied there. Read supported archives through
the bounded production reader, without extracting game files into the repository
or a runtime cache. For the direct DOS admission tests, a relocated built test
executable reads the local `FIRESTAFF_DM2_DOS_ARCHIVE` variable. CLI tests use
their own registered variables and may invoke several separate starts.

Inspect output as well as exit status: the direct door test currently prints
`SKIP` and returns zero if canonical media is unavailable. It must not be
reported as real-data verification in that case.

For a campaign test, record the authenticated initial party and resources,
then extend one continuous production-input route with real item ownership,
combat, shop/minion/map operations, transport and puzzle mutations. Keep
controlled starting scenarios and resource-assisted routes labelled. Require
the edition's actual ending and separate physical display/audio/input evidence
before making the corresponding completion claims.
