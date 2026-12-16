# Theron JP activation reference

The authenticated Akutuba map 0 tile (2,3) is initially $B4. Its ground
reference $0401 points to category 1 index 1. That teleporter record links
to category 3 index 5. The latter is a floor-party actuator with value 0,
once set, SET effect, revert set, delay 15 and target (2,3). The teleporter
has destination (6,0), level 1, absolute rotation 0 and scope 3.

The private cold capture writes $B4→$BC to the same physical tile at frame
4647. The writer is $6C:DD75, following the $DD71 load/OR and indirect store.
The restored context is (2,3) and the subsequent $6E:C2AF copy writes (6,0).
The capture does not identify the queue allocation that caused the write.
The source descriptor and observed context are consistent with a delayed
reverted party-floor event, but do not prove the event's full scheduling
or justify a general standing-teleporter rule.

## Optional verification

Set `FIRESTAFF_THERON_V1_ACTIVATION_` followed by each of
`CAPTURE`, `ISO`, `TRACK`, `CUE`, `BINARY`, and `BIOS`.
The capture directory contains the pinned trace files and launch script.
Run `python3 scripts/verify_theron_v1_activation_jp.py`. The corresponding
lowercase command-line options are also accepted. No configuration exits
77, while partial configuration or a mismatched identity fails.

Keep all media, firmware, executables and captures outside Git. The verifier
checks the JP ISO, raw track, CUE, instrumented executable and BIOS identities,
source record linkage, and ordered captured writes. The CUE hash does not
authenticate referenced audio. Emulation is for reference verification only.
