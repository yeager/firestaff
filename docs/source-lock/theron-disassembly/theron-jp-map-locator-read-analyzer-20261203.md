# JP map-locator data-read analyzer (2026-12-03)

## Purpose

`scripts/analyze_theron_jp_map_locator_context.py` validates byte-level reads
from the authentic Japanese Rev. 1 Track 02 locator table. It joins captured
reads to the preceding `$50D2` or `$50D6` instruction context, verifies the
pointer-plus-Y effective address, checks HuC6280 MPR3 logical-to-physical
mapping, and compares each read value with the authenticated source bytes.

The source BIN is identified by its 8,102,640-byte size, MD5
`b7afb338ad31be1025b53f9aff12d73a`, and SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`. The
114-byte table spans logical `$6A91-$6B02`; its raw Track 02 offset is
`0xB1061`, and its SHA-256 is
`30fd48219520053e4588aecc357bd211a6c3a3f3cb217dfb40c41544426431db`. The
instrumented MPR3 `$74` window maps these bytes to physical
`0x0E8A91-0x0E8B02`.

## Evidence boundary

The analyzer fails on missing or truncated read rows, malformed mappings,
non-monotonic event order, missing same-frame reader context, a pointer-plus-Y
mismatch, or a byte mismatch against the authentic JP image. A pass establishes
only that the captured CPU read and effective address agree with this source
table. It does not identify which loaded source copy supplied the executed
reader, interpret the table entries, or prove active-map selection, pose,
tile, gameplay, or native parity.

The movement-context instrumenter now emits `map_locator_list_read` rows from
the mapped `$6A91-$6B02` span only while `$50D2` or `$50D6` is the current
instruction PC, MPR3 is `$74`, and the logical-to-physical mapping agrees. The
observer has a separate counter and truncation marker. Its structural test
applies the source instrumenter twice to check that the patch is idempotent.
The existing cold run 1 predates this observer and recorded no such rows; its
rejected handoff remains bounded negative evidence only.

## State-only V5 capture (2026-12-04)

An isolated PCE Fast replay from a generated Mednafen state produced an
authentic JP-media trace at TRV2. The trace SHA-256 is
`cc1e3e9e21f0c963c3136e8bd9a702ecdaaac86cba62ad35e8d2c183199e06d8`; the
loaded state MD5 is `90888568a0f5dda080751efa5ba352e0`, and the authentic raw
Track 02 MD5 is `b7afb338ad31be1025b53f9aff12d73a`. The bounded analyzer joined
884 table reads (442 each at `$50D2` and `$50D6`) to same-frame contexts and
verified source windows for `$50D2`, `$50D6`, and `$4FA7`. Each window has six
matching Track 02 payload occurrences, so this evidence does not select the
executed source copy.

The replay loaded a generated state and recorded two scripted input events;
the wrapper timed out by design after its bounded observation window. It does
not establish cold-start or CD handoff, that the inputs moved Theron, active
map or pose ownership, rendering, or native gameplay parity. The capture and
state remain private on TRV2 and are not repository assets. A gameplay/cold
capture with a source-identity join is still required.

## `$50E4` to `$4FA7` caller/callee capture (2026-12-04)

A follow-up isolated replay used the same generated state with the updated V5
observer. Trace SHA-256:
`2eba3a3c195a6ff080ef26cb1124ec08b54c499e1dd5c7d8b86039965cb176e9`. The
analyzer joined 868 locator reads (434 each at `$50D2/$50D6`) and validated 434
ordered `$50E4` to `$4FA7` pairs. Each caller window encodes `JSR $4FA7`; each
callee's MPR1-mapped stack bytes derive return candidate `$50E7`, and caller
and callee use the same MPR page. Both 64-byte windows match six repeated JP
Track 02 payload occurrences; the loaded copy remains unidentified.

The generated-state boundary remains unchanged: the run is not cold-start or
CD-handoff evidence, and it does not prove that input caused movement, identify
active-map or pose semantics, join tile/video consumers, or establish native
gameplay parity. The raw trace and state remain private on TRV2.

Caller/callee matching is one-to-one: each `$50E4` observation consumes a
distinct later `$4FA7` context, and the analyzer rejects a trace where one
callee row would have to satisfy multiple callers.

## Tooling checks

The schema tests use a tiny byte fixture created in a temporary directory; it
is test tooling data and is not game evidence. With authentic media available,
set `THERON_TRACK02_BIN` to the user-owned JP Rev. 1 Track 02 BIN to include
source-projection checks. No game media is stored in this repository.
