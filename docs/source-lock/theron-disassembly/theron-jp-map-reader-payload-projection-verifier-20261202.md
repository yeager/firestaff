# Theron JP map-reader payload-projection verifier — 2026-12-02

## Verifier correction

The original consumer-context verifier authenticated the raw JP/US Track 02
BIN, then searched its entire raw byte stream for each 64-byte instruction
window. A raw match alone did not prove that the window came from MODE1 user
data: it could also match sector headers, trailers, or cross a sector payload
boundary.

The verifier now retains raw-media hash checks and projects every authenticated
MODE1/2352 sector to its 2048-byte user-data payload (`raw + 16`, length 2048).
It accepts a candidate only if the complete 64-byte window lies inside one
projected sector payload. Output includes the all-sector projected offset,
raw BIN offset, raw sector index, and within-payload offset. The projection
does not remove the JP CUE pregap; these offsets refer to the full Track 02
record sequence.

## Authentic JP source check

Three TRV2 loops ran the verifier regression with the authentic JP Rev. 1
`TQJP02.bin` at
`/home/trv2/firestaff-theron-evidence/capture/theron-jp-active-map-cold-20261201/input/TQJP02.bin`.
The file matched the expected MD5
`b7afb338ad31be1025b53f9aff12d73a` and SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb` in each
loop. The test reconstructed bounded trace rows from the r22 report's listed
authentic source windows; it did not replay the emulator or revalidate its
runtime trace rows.

All listed candidates for `$5999`, `$599D`, and `$C208` remained exact matches
inside sector payloads: 7, 7, and 6 occurrences, respectively. Their raw and
all-sector projected offsets are:

| Logical PC | Raw BIN offsets | All-sector projected offsets |
| --- | --- | --- |
| `$5999` | `0x968c9, 0xe00c9, 0x1298c9, 0x1730c9, 0x1bc8c9, 0x2060c9, 0x24f8cc` | `0x83199, 0xc3199, 0x103199, 0x143199, 0x183199, 0x1c3199, 0x20319c` |
| `$599D` | `0x968cd, 0xe00cd, 0x1298cd, 0x1730cd, 0x1bc8cd, 0x2060cd, 0x24f8d0` | `0x8319d, 0xc319d, 0x10319d, 0x14319d, 0x18319d, 0x1c319d, 0x2031a0` |
| `$C208` | `0x97268, 0xe0a68, 0x12a268, 0x173a68, 0x1bd268, 0x206a68` | `0x83a08, 0xc3a08, 0x103a08, 0x143a08, 0x183a08, 0x1c3a08` |

For example, raw `$968c9` is in sector 262 at payload offset `$199`, giving
all-sector projected offset `$83199`. Raw `$97268` is in sector 263 at payload
offset `$208`, giving projected offset `$83a08`.

## Authentic US source check

Three TRV2 loops also ran the regression with the authentic US Track 02 image
at `/home/trv2/.codex-scratch/theron-us-consumer-capture-20261202a/media/TQUS02.bin`.
It matched MD5 `f23601102138f87c33025877767ebf76` and SHA-256
`f0474eae8f7c660b94dba7053b2a8e32b7c41330d7e7d3f255b113489731f565` in each
loop. As with the JP check, bounded trace rows were reconstructed from
previously recorded authentic source windows and offsets. These runs did not
replay or validate runtime trace rows.

The US candidates for `$5999`, `$599D`, and `$C208` remained exact in-payload
matches: 7, 7, and 7 occurrences, respectively.

| Logical PC | Raw BIN offsets | All-sector projected offsets |
| --- | --- | --- |
| `$5999` | `0x971f9, 0xe09f9, 0x12a1f9, 0x1739f9, 0x1bd1f9, 0x2069f9, 0x2501f9` | `0x83999, 0xc3999, 0x103999, 0x143999, 0x183999, 0x1c3999, 0x203999` |
| `$599D` | `0x971fd, 0xe09fd, 0x12a1fd, 0x1739fd, 0x1bd1fd, 0x2069fd, 0x2501fd` | `0x8399d, 0xc399d, 0x10399d, 0x14399d, 0x18399d, 0x1c399d, 0x20399d` |
| `$C208` | `0x97b98, 0xe1398, 0x12ab98, 0x174398, 0x1bdb98, 0x207398, 0x250b98` | `0x84208, 0xc4208, 0x104208, 0x144208, 0x184208, 0x1c4208, 0x204208` |

## Test coverage and evidence limits

The focused verifier test covers an in-payload match, a raw header-origin
match, a match crossing payload boundaries, and all existing sequence, MPR,
site-coverage, and truncation checks. It passed three local fixture loops and
three TRV2 loops each using authentic JP and US media. No raw gameplay trace or
save state was added to Git.

This verifies static byte-candidate provenance more narrowly. Repeated copies
remain possible; the verifier does not select the loaded occurrence or prove
cold CD-to-RAM provenance, active-map/pose semantics, gameplay, rendering, or
native parity. See the [r22 state-only report](theron-jp-map-reader-consumer-context-state-only-r22-20261202.md)
and [capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
