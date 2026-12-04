# JP map-reader consumer-context capture r22 — state-only reference

## Scope and provenance

Three isolated 45-second Mednafen 1.32.1 PCE Fast replays loaded the same
emulator-generated first-person state and replayed `right@61:1,up@181:120`.
The state was created for reference analysis; its zero preview dimensions
remain rejected by Firestaff's save-state inspector. The capture wrapper
passed its bounded state-only checks in all three loops. Each emulator process
reached the configured timeout (subprocess status 124); this is not a cold
boot or a complete capture-package acceptance.

The selected JP Rev. 1 Track 02 source was authenticated by MD5
`b7afb338ad31be1025b53f9aff12d73a` and SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`. The
wrapper verified its MODE1/2048 CUE projection against the raw BIN in every
loop. The System Card image had MD5
`ff1a674273fe3540ccef576376407d1d`; its normalized ROM body matched the
canonical Japanese v3.0 MD5 `38179df8f4ac870017db21ebcbf53114`. The private
state SHA-256 is
`212a58e41a90c284588e47240eccb938ff2c67e3fd8dc0d842243bf5d9a3553e`. The
instrumented Mednafen executable SHA-256 is
`79f670111d3b757f4a6219e1e037a6886013e64570c8cd9aaf556a5e9c05d9bd`.

## Consumer-context verification

The new source verifier passed on each complete context trace. It checked the
v4 trace header, increasing event sequence, logical PC/MPR/physical-PC mapping,
64-byte instruction windows, all three required PCs, per-PC truncation, and
exact windows in the authenticated raw Track 02 BIN.

| Loop | `$5999` rows | `$599D` rows | `$C208` rows | Total rows | Context trace SHA-256 |
| --- | ---: | ---: | ---: | ---: | --- |
| 1 | 2,238 | 2,238 | 403 | 4,879 | `002dbc010d6aa3ad9612754927725186f591f33eae585ebe1f07c8e348243e3d` |
| 2 | 2,225 | 2,225 | 398 | 4,848 | `8ab96e1a08941de44a4c05ad7d30c88a7d56d2fee4e09d10537920c407aed8e1` |
| 3 | 2,375 | 2,375 | 425 | 5,175 | `3c421555068b54589c3d3c64d99645ef71f814f4fb9412bc97cd097784528242` |

All three runs reported the same exact static source candidates:

| PC | Observed MPR and physical PC | Matching JP Track 02 offsets |
| --- | --- | --- |
| `$5999` | MPR2=`$68`, `$0D1999` | `0x968c9`, `0xe00c9`, `0x1298c9`, `0x1730c9`, `0x1bc8c9`, `0x2060c9`, `0x24f8cc` |
| `$599D` | MPR2=`$68`, `$0D199D` | `0x968cd`, `0xe00cd`, `0x1298cd`, `0x1730cd`, `0x1bc8cd`, `0x2060cd`, `0x24f8d0` |
| `$C208` | MPR6=`$69`, `$0D2208` | `0x97268`, `0xe0a68`, `0x12a268`, `0x173a68`, `0x1bd268`, `0x206a68` |

The row counts vary with emulator timing, while all three per-PC windows and
their candidate sets pass in every loop. The raw traces remain outside Git; the
hashes above identify the retained context traces.

## Follow-up: diagnostic state inspection (2026-12-04)

The same private state (SHA-256 above) was re-read with
`tools/inspect_theron_mednafen_pce_fast_state.py --diagnostic-empty-preview`
against the hash-authenticated JP Rev. 1 BIN. The inspector validated the
state's 415,252-byte, 20-section structure and identified a unique copy of the
source descriptor/map span in HuC CD RAM: source user range
`[0x9a11d,0x9a609)`, mapped to ROMSpace bank `$74` at physical `$0E891D`.
Saved MPR3 is `$74`; no contiguous copy was found in BaseRAM. Main BaseRAM
offsets `$3F-$41` contain `01 02 03`, so offsets `$40/$41` hold `02/03` in
this state. These remain unlabelled candidate bytes: the inspection does not
confirm party coordinates or bind the state to an active map, pose, guest
consumer, or renderer. The diagnostic preview is `0x0`, and the state remains
rejected by Firestaff's normal save-state inspector. This revalidation adds no
cold-load, movement, gameplay, or native-parity evidence.

## Input observations and limits

In each loop, both scripted events were applied and read, with a guest-side
non-System-Card poll at `$44C1`. The context verifier does not establish that
the repeated Track 02 occurrence selected at runtime was one particular offset.
The state was autoloaded, so no cold CD read, loader-to-RAM provenance, or
game-owned cold handoff was observed. The transition receipt says
`transition=missing`; the separate main-RAM consumer trace hit its sample cap
in every loop. No VDC-I/O trace or paired in-game screenshot was produced.

These loops verify that the bounded consumer-context logger and source verifier
work on a real, emulator-generated state with authentic Track 02 bytes. They
do not establish active-map selection, pose, movement semantics, tile
selection, rendering, cold-loader behavior, or native parity. The capture
remains state-only reference evidence. See [capture readiness](../../theron/THERON_CAPTURE_READINESS.md),
the [verifier](../../../scripts/verify_theron_map_reader_consumer_context.py),
and [Theron TODO](../../../TODO-theron.md).

## Follow-up: hash-authenticated sector-payload source matching

The original r22 verifier matched each instruction window against all raw BIN
bytes, including sector headers and trailers. Its runtime rows remain as
captured, but that source-match method was too broad. A later
[source-verifier hardening report](theron-jp-map-reader-payload-projection-verifier-20261202.md)
projects every authenticated MODE1/2352 sector to its 2048-byte user-data
payload and rejects windows crossing a payload boundary. Three source-only
TRV2 loops using authentic JP Track 02 revalidated all 7/7/6 candidate offsets
reported here. The original runtime traces were not rerun with the revised
verifier; repeated payload copies still do not identify the loaded source
occurrence or establish cold loading, gameplay, or rendering.
