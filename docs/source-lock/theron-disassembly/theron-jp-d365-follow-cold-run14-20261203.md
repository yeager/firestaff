# Theron JP `$D365` comparison follow (cold run 14)

## Scope and media identity

This cold PCE Fast replay used authentic Japanese Rev. 1 Track 02 and System
Card v3.0. No emulator save state was autoloaded. Three configured 2 KiB
profile BRAM files had MD5 `dbdedb0ec809227b289c2bc5b18b9c9d`, matching the
known menu-only image; the capture does not establish a saved dungeon state.
The wrapper's raw/ISO projection verifier passed.

| Input | Identity |
| --- | --- |
| Track 02 raw BIN | MD5 `b7afb338ad31be1025b53f9aff12d73a` |
| Track 02 MODE1/2048 projection | MD5 `62a39bbf43415c9739c41c2481080a49` |
| System Card v3.0 | MD5 `ff1a674273fe3540ccef576376407d1d` |
| Mednafen binary | MD5 `15137c87df4a382ba4b26e18cf696656`; SHA-256 `ee909b9c99ef2cc8187c88ac9d548442c4c1ab260324d65573e7b67c0d3ff2af` |
| Capture ID | `e2fc5aa880f446adb7dd5054c9792dca` |

The bundle is stored outside Git on TRV2 at
`/home/trv2/firestaff-theron-evidence/capture/theron-jp-active-map-cold-20261201/run14-d365-follow-20261203/`.
The capture ran for 300 seconds with the cold 24-event replay plan used by
run 11.

## Verified D365 execution

| Observation | Value |
| --- | --- |
| `$D365` fetch | Event `4486776`, physical PC `$0D7365` |
| Runtime code bytes | `A5 C9 C9 FF F0 51 C9 00` |
| `$20C9` read | Event `4486777`, physical BaseRAM `$1F00C9`, value `$02` |
| `$D367 CMP #$FF` | Event `4486778`, A=`$02`, source match |
| `$D369 BEQ $D3BC` | Event `4486779`, `ZNFlags=$00000003`, source match |
| Immediate successor | `$D36B` at event `4486780`; branch not taken as expected |

The wrapper ran the D365 observer and same-event BaseRAM verifier and printed
`PASS`; three additional verifier loops over the retained trace also passed.
The `$20C9` join confirms the fetched comparison value and branch route for
this execution. It does not identify which of seven byte-identical Track 02
copies was loaded or establish `$C9` gameplay semantics. The configurable
code-RAM writer trace watched physical range `0d7000-0d8000` and recorded only
its header, providing no observed writer provenance.

## Cold input and handoff boundary

The wrapper's input verifier passed all 24 events: each had a following
controller read and scripted-mask read. Nineteen witnesses were System Card
polls and five were non-System Card polls; this is polling evidence, not input
causality. The projection, System Card status, callback-state, I/O/RAM, and
decision verifiers passed. The transition receipt records:

- `transition=missing`
- BIOS-to-`$4000` launch branch not observed (`$E11D`)
- `cd_irq_callbacks=0`
- `authenticated_cd_ram_receipts=256`
- `game_main_ram_e009_dispatches=0`
- `main_ram_loader_tii_transfers=0`

The wrapper exited 1 because it rejected this incomplete handoff. This result
is reference-emulator instruction and operand evidence; it does not prove a
retail game handoff, active-map/pose ownership, visible response, gameplay,
or native Firestaff parity.

## Trace identities

| Trace | SHA-256 |
| --- | --- |
| D365 follow | `0367e9e76c7a273c56fa87d2a648486b89ba45e62fdfb4fb810d5001c903c256` |
| Main-RAM consumer | `827f50a206a9ffdeb9af6f555240411d657ea1a9c664d5e2c77ee467e8017da8` |
| Scripted input | `5bc7c951615949a2cfff26abe15b5a9a22de5cb9a488abdd3d1993061c8b0a6b` |
| Input verification | `417570148502a1ec1961a8758c855dc01d6daf60d289d52db663b7f0e29f001f` |
| Transition receipt | `f4ae34a040a4244af7fdf46e45426204a3f282e03f32e2063874700ac3b57a7d` |
| Code-RAM writes (`0d7000-0d8000`) | `e32a6f5fb023a98bb8d73da82c3d9d9999605783061e2e4c90dac3938638c389` |

See the [D365 observer contract](theron-jp-d365-follow-trace-tool-20261203.md),
[run 13 D365 capture](theron-jp-d365-follow-cold-run13-20261203.md),
[run 11 source-copy boundary](theron-jp-pce-fast-frame3800-consumer-run11-20261203.md),
and [capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
