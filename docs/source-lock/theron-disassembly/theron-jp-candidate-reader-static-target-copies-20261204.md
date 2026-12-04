# JP candidate-reader static target-copy audit (2026-12-04)

## Authenticated source and method

This audit uses authentic Japanese Rev. 1 `TQJP02.bin` (8,102,640 bytes,
MD5 `b7afb338ad31be1025b53f9aff12d73a`, SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`). The
MODE1/2048 user-data projection is 6,596,608 bytes with MD5
`62a39bbf43415c9739c41c2481080a49`. Offsets below are direct offsets in that
hash-verified projection; no additional `0x70000`-byte prefix is removed.
Repeated matches are static source candidates; they do not prove which copy
is loaded at runtime.

The exact projection and 21 candidate windows were revalidated in three loops
with [`verify_theron_jp_static_reader_target_copies.py`](../../../scripts/verify_theron_jp_static_reader_target_copies.py)
against the authenticated raw BIN. This verifies source offsets and bytes;
runtime reachability and loaded-copy identity remain separate requirements.

For source navigation, projection sector `s` maps to candidate disc LBA
`track02_start_lba+s`. Its first payload byte is at raw BIN offset
`526848 + 2352*s + 16`; add the byte offset within that 2048-byte payload for
the raw offset of a particular candidate. The verifier retains `3590` as its
legacy reference-geometry default; always pass the INDEX 01 LBA from the CUE
that accompanies the raw BIN. For the current authentic `TQJP.cue`, Track 02
starts at LBA `3738`, so use `--track02-start-lba 3738`. With this CUE, the
candidate windows in projection sector 59 have starting LBA candidates
`3797, 3925, 4053, 4181, 4309, 4437, 4565`. These are source-location
candidates, not evidence that any occurrence was loaded or executed.

## Caller and target candidates

The seven `$C5AE` caller candidates occur at projection offsets
`0x1DDAE + n*0x40000`, `n=0..6`. The first six contain
`A6 40 A4 41 20 5C 5D F0 14` (`LDX $40; LDY $41; JSR $5D5C; BEQ +$14`).
The seventh instead contains `A6 40 A4 41 20 5F 5D F0 14`, which calls
`$5D5F`. The sixteen-byte candidate body beginning at projection offset
`0x1755C + n*0x40000` is identical in all seven copies:
`36 BD 0B 2E 85 37 A9 FF 9D 0A 2E A9 FF 9D 0B 2E`. This confirms recurring
static bytes at the `$5D5C` candidate and a distinct call target in the seventh
caller; it does not determine the entry semantics or identify the loaded
instance.

The seven `$C5DC` caller candidates at `0x1DDDC + n*0x40000` all begin
`A6 40 A4 41 20 60 C1` (`LDX $40; LDY $41; JSR $C160`). The corresponding
same-window target candidates at `0x1D960 + n*0x40000` begin
`44 EC 4C 4A 5D 44 E7 20 BB 5D 60 86 B6 84 B7 73` in copies 0–5. Copy 6
instead begins `44 EC 4C 4D 5D 44 E7 20 BE 5D 60 86 B6 84 B7 73`. The
caller-to-target offsets align by the logical address difference `$C5DC-$C160`
within the projection, but the variant target bytes show that
address arithmetic alone cannot identify shared behavior.

## Bounded HuC6280 disassembly

On TRV2, `unidasm -arch h6280 -basepc` was run on 32-byte excerpts at the
candidate offsets above. Three repeated loops produced identical combined
listing SHA-256 `e6253e1aba288b8d2ae0535e45b4022c01a693e61ece1beb829c82c1b9f8d5c2`.
The first `$C160` excerpt decodes as
`BSR $C14E; JMP $5D4A; BSR $C14E; JSR $5DBB; RTS`; copy 6 changes those
destinations to `$5D4D` and `$5DBE`. This is a plausible code sequence, but
the excerpt was selected by static address arithmetic and is not an observed
runtime code page.

The candidate excerpt at `$5D5C` decodes as `ROL $BD,X`, then an undefined
`$0B` opcode, followed by bytes that disassemble from `$5D5F` as `ROL $3785`.
The seventh `$C5AE` caller targets that `$5D5F` boundary. Because this
unmapped candidate's instruction stream is ambiguous, neither the `$5D5C`
nor `$5D5F` excerpt is treated as an authenticated routine. The target may be
data, a different mapped copy, or an incorrectly associated static window;
the disassembly alone does not distinguish these cases.

## Evidence boundary and next step

These are source-byte and static caller-target correlations only. They do not
bind the logical addresses to a runtime MPR page, choose a physical occurrence,
name the `$40/$41/$3F` fields, or prove map, pose, heading, or tile semantics.
The `$C5AE` seventh-call target and `$C160` seventh target variant must remain
separate candidates. Do not change the native first-floor fallback from this
audit.

The next useful capture must record instruction fetches at `$C5AE`, `$C5DC`,
`$5D5C`, `$5D5F`, and `$C160` together with physical PC, all MPRs, fetched
bytes, JSR destination/return context, and the authenticated source projection
identity. A retail start-pose claim still requires a same-route active-map,
party-coordinate, heading, and tile-consumer join. See the [caller dataflow
audit](theron-jp-candidate-reader-static-caller-dataflow-20261203.md),
[candidate reader report](theron-jp-candidate-2040-2041-readers-run18-20261203.md),
and [start-pose source audit](theron-runtime-start-pose-source-audit-20261203.md).

## CUE-specific runtime source join

The isolated cold run 8 used the matching `TQJP.cue` (Track 02 INDEX 01 LBA
3738) and the raw BIN identified above. Its candidate at projection offset
`0x1F955F` therefore maps to candidate LBA `4748`, raw offset `0x2C4ECF`;
the legacy default geometry would report the wrong LBA for this capture. The
run's V5 context and target-write traces contain the complete 64-byte window
at logical `$5D5F`, physical `$105D5F-$105D9E`, and the CD-read-to-RAM-write
verifier matched all 64 bytes to authentic Track 02 reads at LBA 4748. This
binds the captured bytes to the supplied media. It does not repair the missing
BIOS `$E11D` launch branch, CD IRQ, or accepted transition, and it does not
assign routine, caller, or pose semantics. See the [run 8 evidence report](theron-jp-5d5f-cold-source-join-run8-20261204.md).
