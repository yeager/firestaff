# Theron JP System Card callback branch capture — run 1

**Date:** 2026-12-02 · **Capture ID:** `6ea21ffeb70c472ab108ea1a3a8e23e2`
**Result:** scoped source-joined traces pass; the capture does not establish a
game handoff or gameplay.

## Setup and authenticity

This was a 240-second cold PCE Fast run on TRV2 using authentic Japanese
Theron's Quest Track 02 media and the System Card 3.0 BIOS. The capture wrapper
verified the raw Track 02 and its MODE1/2048 ISO projection: 3,445 raw sectors,
3,221 projected sectors, and a 224-sector prefix (raw MD5
`b7afb338ad31be1025b53f9aff12d73a`; ISO MD5
`62a39bbf43415c9739c41c2481080a49`). The raw BIN remained on TRV2 and was used
for source-byte joins; no game media was copied into the repository. The
isolated PCE Fast build completed and installed before the capture.

The scripted plan was
`run@120:240,i@420:240,i@720:1,i@960:8,i@1200:1,i@1440:11,i@1680:1,i@1920:1,i@2160:1,i@2400:1,i@2640:240`.
The input verifier accepted all 11 events and observed a System Card controller
poll after each. It counted zero non-System-Card polls.

## Source-joined results

The decision trace passed with 2,625 rows across six distinct PCs. The v2
branch-successor trace passed with 1,314 rows, each joined to a preceding
source-checked decision row. It includes these observed callback successors:

| Source PC | Successor | Count |
| --- | --- | ---: |
| `$E166` BNE | `$E168` | 1 |
| `$E16B` BCS | `$E16D` | 1 |
| `$E166` BNE | `$E176` | 1 |

The exchange-operand verifier reported 1,311 rows: 1,237 `$E1C2` comparisons
and 74 `$E1E8` scan rows. The scan addresses used `pointer + Y`, which is
invalid for source opcode `B2 EC` (`LDA ($EC)`). Exclude those rows from
verified operand evidence; the `$E1C2` comparison rows retain their scoped
joins.
The return-follow verifier passed 45 source-mapped rows and joined its
`$4000` indirect target to the bootstrap trace. The bootstrap verifier accepted
65,536 bounded bootstrap rows and 8,192 target rows in allow-missing-launch
mode. The System Card status, callback-state, and I/O/RAM verifiers also passed:
65,536 status rows, 382 callback-state rows, and 441,624 I/O/RAM rows.

An independent source check was subsequently run on the 8,192-row target-follow
sidecar. It matched 2,081 fetch rows in `$4000-$40E3` to authentic JP Track 02
bytes, using the source window beginning at raw BIN offset `0x2973a0`.
This verifies the bounded fetch-to-disc-byte relation within that window; it
does not identify the fetched code as game-owned or establish a launch.

The branch sidecar SHA-256 is
`012e4bc857ec65e6b60340f15d7254cc636c7a27bfc7dab535f4a334343dddc1`;
the decision sidecar SHA-256 is
`130011f1ac83b3ae0b64fade4ae05377a9dd5450e3e570e7d152825cd40b6ac8`;
and the operand sidecar SHA-256 is
`8cb0106cacb86a0014bd733a60a1f668c5d752b95aa6d884cd599cbcdcc60726`.

## Capture boundary

The first wrapper validation stopped because the copied TRV2 decision
verifier had not yet been updated to allow `$E166` and `$E16B` in the operand
scope. After copying the corrected verifier, the decision, branch-successor,
and exchange-operand validators passed individually, along with the other
validators listed above. The full wrapper was not rerun.

The handoff gate remains open. The return-follow verifier reported zero
`$E209` and zero `$E11D` observations. The bootstrap launch branch was absent,
and the input trace ended at System Card polls rather than a game-owned poll.
The observed successors identify the executed branch destinations in this
capture; they do not assign meaning to callback bytes, prove the BIOS command's
meaning, establish game ownership, or demonstrate native gameplay or parity.

All raw capture files and game media remain on TRV2 under the private capture
cache. See the [trace-tool contract](../theron-syscard-branch-successor-trace-tool-20261202.md#callback-boundary-branch-extension),
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md), and
[Theron TODO](../../../TODO-theron.md#2026-12-02--capture-the-system-card-callback-return-branches).
