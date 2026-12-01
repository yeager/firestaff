# Theron JP cold active-map capture (2026-12-01)

## Scope and media

This reference-only cold run tested whether the exact-LBA filter and current
PCE Fast instrumentation could observe the Japanese Akutuba source sector on
the real startup route. The capture used authentic Japanese Rev. 1 Track 02
in MODE1/2048 form (MD5 `62a39bbf43415c9739c41c2481080a49`), derived from the
authenticated raw BIN (MD5 `b7afb338ad31be1025b53f9aff12d73a`), and System
Card 3.0 (MD5 `ff1a674273fe3540ccef576376407d1d`). No save state was loaded; the
three configured SRAM images had the same empty-image MD5
`dbdedb0ec809227b289c2bc5b18b9c9d`. The isolated PCE Fast module binary had
MD5 `eea2b6700808adc2a020d186f8d97673`.

The capture receipt identifies this session as
`7e50c598cfd942bb83eec0759775fcc9`. It requested `run@60,i@95,i@125,i@155,
i@185,i@215,i@245`, with four-second key holds. The reference capture ran
without an autoloaded emulator state.

## Result

The wrapper **rejected** the run. The System Card status, callback-state,
I/O/RAM, and decision trace validators passed (65,536, 587, 22, and 163 rows).
The bootstrap trace did not observe the `$E11D` BIOS carry branch into the
game. The transition receipt records:

- `transition=missing` and no game `$E009` dispatch;
- zero CD IRQ callbacks, SCSI read commands, raw-sector spans, CD data-port
  reads, or authenticated CD-to-RAM receipts;
- `exact_source_lba_filter=3674`, but zero source-bound and source-unbound
  data-port reads;
- 621 host-key events and 16,220 controller transactions, with no proved
  game-owned input poll; and
- 12,460 main-RAM consumer reads, with the consumer trace marked truncated.

Thus this run **exercised the filter option**, but did not exercise it on an
LBA 3674 read and is not an accepted source-to-consumer capture. It adds no
loader provenance, active-map selection, movement, or rendering evidence.
The timeout and truncated consumer trace prevent treating absent rows as an
exhaustive census.

## Screen checkpoints

Six authentic Mednafen X11 screenshots were recorded after the scheduled
Button I holds. The first shows the VICTOR publisher logo; the second and
third show a forest image; the fourth and fifth show changing outdoor
landscape images, including a house. These images establish visible screen
changes during the same reference session only. Because the game handoff and
game-owned input poll are absent, they are not identified as gameplay and do
not establish map or renderer ownership. The sixth checkpoint is retained
with the capture artifacts but does not add a source-bound state.

The final VDC snapshots were taken at `CloseGame-before-Cleanup`, not at each
screen checkpoint. Their VRAM, VCE, SAT, and VDC-state hashes are recorded in
the transition receipt; they are not atomically paired to the visible frames
or a party pose. The emulator images remain outside the repository and are
not Firestaff screenshots.

## Next evidence boundary

First establish a cold `$E11D` game handoff and a game-owned poll on the same
event sequence. Then require an authenticated LBA 3674 data-port read and
byte-origin RAM receipt, followed by active-map selection, a tile consumer at
the captured party pose, and a time-aligned VDC/VCE/VRAM snapshot. Preserve a
no-input control. Do not infer gameplay semantics from the landscape images,
BIOS input transactions, or the end-of-run video-memory snapshot.

The raw traces, emulator, media, firmware, and screenshots remain in the
external evidence store and are not committed. See [capture
readiness](../../theron/THERON_CAPTURE_READINESS.md), the [exact-LBA filter
note](../theron-jp-akutuba-exact-lba-capture-tool-20261101.md), and the [JP
Akutuba source-sector report](theron-jp-akutuba-map-source-sector-20261101.md).

## Retained artifact identities

SHA-256 identities from the private capture bundle:

| Artifact | SHA-256 |
|---|---|
| Transition receipt | `0b2cb7e6541193e8a6efab013df0b8b28161a9f729c48caa9858d0748debcd4c` |
| Input trace | `c5cef397cad2ee12aa4e0cc707699d6d78e11bf492c5a4b44b00202623258714` |
| Final VRAM snapshot | `8eef6866adb87e06d33c144c35996bbd74cf89c3fd09221c76ea9dda477fed3f` |
| Final VCE snapshot | `e547267d73ec022f704bf86ac0254c1672b952411be792f5e2ee35d568148324` |
| Final VDC state | `c9d27e6ce73b04f6d807086dafb945feb9860c1e7df152dbcdeca987b07ecc3d` |

These final video snapshots were captured during emulator shutdown and are not
paired with the intermediate screenshots. They are integrity references, not
proof of a rendered gameplay frame.
