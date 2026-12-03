# Theron JP BaseRAM code-source window (cold run 18)

## Scope and media identity

This authentic Japanese Rev. 1 cold PCE Fast replay used the retail CUE,
System Card v3.0, and no autoloaded emulator state. The wrapper completed the
bounded trace checks but rejected the game handoff; `transition=missing`.
Capture ID: `ca792d7ed4fc4982a12c54df90514954`. Mednafen SHA-256:
`ee909b9c99ef2cc8187c88ac9d548442c4c1ab260324d65573e7b67c0d3ff2af`.

| Source | Identity |
| --- | --- |
| JP Rev. 1 raw Track 02 `TQJP02.bin` | 8,102,640 bytes; MD5 `b7afb338ad31be1025b53f9aff12d73a`; SHA-256 `d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb` |
| Authentic MODE1/2048 projection | MD5 `62a39bbf43415c9739c41c2481080a49` |
| System Card v3.0 | MD5 `ff1a674273fe3540ccef576376407d1d` |
| Capture duration / output limit | 330 seconds / 3 GiB; no output-budget marker |

The repository's authentic raw/ISO verifier confirms that the projection
starts after 224 raw sectors and matches the raw BIN's user data. The capture
records Track 02 start LBA 3738. Its sector 2 (LBA 3740), user-data offsets
9–16, maps to raw sector 226, bytes `0x81C79–0x81C80`.

## Same-run CD read to BaseRAM write join

The CD read sidecar and the physical BaseRAM target-write sidecar share
`TheronTraceCDSharedEventSequence`. The eight source reads from BIOS PC
`$EA99` / physical `$000A99`, port `$1808`, each precede the matching write
from BIOS PC `$EA9C` / physical `$000A9C` by three event-sequence counts.
Writes are six event-sequence counts apart and cover every byte in the target
window without a gap.

| Byte | Source read event | LBA / user offset | Target write event | BaseRAM destination | Value |
| ---: | ---: | --- | ---: | --- | ---: |
| 0 | 2,710,985 | 3740 / 9 | 2,710,988 | `$1F1809` (`$3809`) | `F3` |
| 1 | 2,710,991 | 3740 / 10 | 2,710,994 | `$1F180A` (`$380A`) | `85` |
| 2 | 2,710,997 | 3740 / 11 | 2,711,000 | `$1F180B` (`$380B`) | `39` |
| 3 | 2,711,003 | 3740 / 12 | 2,711,006 | `$1F180C` (`$380C`) | `00` |
| 4 | 2,711,009 | 3740 / 13 | 2,711,012 | `$1F180D` (`$380D`) | `20` |
| 5 | 2,711,015 | 3740 / 14 | 2,711,018 | `$1F180E` (`$380E`) | `DC` |
| 6 | 2,711,021 | 3740 / 15 | 2,711,024 | `$1F180F` (`$380F`) | `00` |
| 7 | 2,711,027 | 3740 / 16 | 2,711,030 | `$1F1810` (`$3810`) | `F3` |

Three repeated runs of
`scripts/verify_theron_jp_cold_ram_source_window.py` passed against these
sidecars and the authentic raw BIN. The verifier checks the raw BIN and its
2048-byte projection, the unique byte-window occurrence, the event-ordered
CD reads and RAM writes, the logical/physical RAM mapping, and every byte's
source offset. The exact window `F3 85 39 00 20 DC 00 F3` occurs once in the
authenticated raw image, at offset `0x81C79`.

Verifier boundary: the script associates the read and write files by their
shared directory and filename stem; it does not independently compare a
capture ID or sidecar hashes across both files. The same-run attribution here
comes from the retained run 18 receipt and listed trace hashes, so standalone
use must supply sidecars already known to belong to one capture. Its logical
reader/writer PC options also retain the run's fixed physical-PC checks
(`$000A99` and `$000A9C`); changing those options does not generalize the
physical mapping.

MAME `unidasm -arch h6280` disassembly at base PC `$3809` gives:

```text
$3809: TAI $3985, $2000, $00DC
$3810: TAI $3985, $2702, $10FE
```

Correction (2026-12-03): the two instructions are `TAI`, not `TII`; opcode
`$F3` is the TAI opcode. The eight copied bytes contain the first instruction
and the opcode of the second, whose remaining operands continue in the
surrounding Track 02 bytes. This statically describes alternating-address
block transfers encoded in the source window.
The capture proves the first eight bytes were read from authentic Track 02
and copied into BaseRAM at `$3809–$3810`. It does not establish the buffers'
meaning or prove either transfer executed. A separate rejected cold run 16
observed PC `$3809` with this same byte window while writing `$20C9`; that
cross-capture observation is corroboration only. The run 18 `$D365` execution
below is a different physical code window.

## Bounded `$D365` operand and branch trace

The same capture recorded `$D365` at physical PC `$0D7365`, followed by the
`$20C9` read (`$02`), `$D367 CMP #$FF`, `$D369 BEQ`, and the not-taken `$D36B`
successor in shared events 4,904,592–4,904,596. The D365 verifier and the new
source-window verifier each passed three loops. The seven identical D365
windows previously found in raw Track 02 remain unresolved as a runtime source
copy: the filtered code-RAM writer trace recorded zero writes in
`0D7000–0D8000`. Nothing joins the `$3809` BaseRAM source window to physical
`$0D7365`.

The 24-event cold-input verifier passed, with 19 System Card polls and five
non-System-Card reads. This proves controller polling only. The wrapper
recorded no BIOS `$E11D` launch branch, no CD IRQ, no game-main `$E009`
dispatch, and no main-RAM loader TII. It had 256 authenticated CD-RAM
receipts, but no accepted game transition. Native gameplay, field semantics,
active-map/pose ownership, handoff, and parity remain unproven.

## Trace identities and retained files

| Trace | SHA-256 |
| --- | --- |
| CD data-port reads | `65de526585ada7a2286258f26b77fe3bb932862e9d53c5471db9da43b22e0ac2` |
| Main-RAM target writes | `de8b7738851c8a8cf91634ce5d214e2b359fbf52ab5876ab207cf9b53d7a9cf6` |
| `$D365` follow | `3b2b210e0c356152dd02f72819cbcef95651f0507b878ec214d7d69bc1cbbe9c` |
| Main-RAM consumers | `849255f23a428b109ed1d663805ccd9774641e496ac1244c0c9422bff4384b08` |
| Scripted input | `d2226774ccbf1738f45e4abea2e066f0128fb05a148bb0a13487d8e534853764` |
| Transition receipt | `ea5cc99194c94a4273ae30dd322e175398a0e4cab029556f65c48b84fa1e1892` |

Raw sidecars remain outside Git at
`.codex-scratch/theron-run18-source-window-20261203/`. The general
main-RAM consumer trace capped at unrelated offset `$0241`; the targeted
`$20C9` operand joined successfully and was not truncated. See the [run 14
D365 report](theron-jp-d365-follow-cold-run14-20261203.md), [run 16 partial
writer report](theron-jp-d365-writer-cold-run16-20261203.md), and [D365
observer contract](theron-jp-d365-follow-trace-tool-20261203.md).
