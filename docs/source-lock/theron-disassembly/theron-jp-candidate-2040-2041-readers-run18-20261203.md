# JP candidate BaseRAM `$2040/$2041` reader windows — runs 17 and 18

## Scope and input identity

This analysis re-reads two bounded main-RAM consumer traces from cold runs 17
and 18 against the authenticated Japanese Rev. 1 raw Track 02 BIN. The BIN MD5 is
`b7afb338ad31be1025b53f9aff12d73a` and SHA-256 is
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`. The
run 17 and run 18 consumer-sidecar SHA-256 values are respectively
`a3c940cc1cb8e30d9b3c70926e2157143f5eb437c3b1a19a485c9fed6a54e831` and
`849255f23a428b109ed1d663805ccd9774641e496ac1244c0c9422bff4384b08`. Their
associated shared-event sidecars carry distinct capture IDs: run 17
`7df544874b5e42f5a949f0bd02e86f5c` and run 18
`ca792d7ed4fc4982a12c54df90514954`. Run 18's wider capture association is
documented in the [run 18 report](theron-jp-ram-code-source-window-run18-20261203.md).

The analyzer passed three consecutive loops over each raw BIN/trace pair.
Both captures independently yielded the same summary: 32 reads of physical
BaseRAM `$1F0040/$1F0041`, grouped into 20 distinct
address/value/reader/code-window contexts. Eighteen contexts' exact eight-byte
reader windows occur in the authenticated MODE1/2048 projection; two reads at
PC `$CB11` / physical PC `$002B11` have no byte-window match. This repeats the
observed reader patterns across two captures, but does not bind any loaded
Track 02 copy or resolve the trace's global truncation marker at offset
`$0241`.
Matched code windows recur at multiple static Track 02 offsets, so none
identifies which source copy was loaded.

The source-matched code at `$C5AE` loads the candidate bytes into X/Y and calls
`$5D5C`; a nearby path at `$C5DC` loads them and calls `$C160`. Their exact
eight-byte windows are respectively at MODE1/2048 projection offsets
`0x1DDAE` and `0x1DDDC` among multiple recurring copies:

```asm
$C5AE: LDX $40
$C5B0: LDY $41
$C5B2: JSR $5D5C
$C5B5: BEQ $C5CB
```

```asm
$C5DC: LDX $40
$C5DE: LDY $41
$C5E0: JSR $C160
$C5E3: BRA $C5EC
```

The `$A007` reader window occurs at projection offset `0x21807` and continues
through calls `$506A` and `$50F1`:

```asm
$A007: LDX $40
$A009: LDY $41
$A00B: LDA $3F
$A00D: JSR $506A
$A010: JSR $50F1
$A013: AND #$E0
$A015: TAX
$A016: LDA #$03
$A018: JMP $59A3
```

The `$A097` reader occurs at `0x21897` and adds the candidate bytes and `$3F`
before masking and storing the low bit:

```asm
$A097: LDA $40
$A099: CLC
$A09A: ADC $41
$A09C: CLC
$A09D: ADC $3F
$A09F: AND #$01
$A0A1: STA $28
```

This is disassembly of source-matching instruction bytes and observed reads;
it does not establish what the callees do, that `$2040/$2041` are party
coordinates, that `$3F` is a map selector or width, or that these routines
read the active map for a pose-bound tile. Both sidecars contain the global
truncation marker at offset `$0241`; this report does not treat the
candidate-address reads as complete movement or gameplay coverage. No runtime
behavior changed.

The consumer records do not include the MPR state needed to bind runtime code
pages for callees `$5D5C`, `$506A`, `$50F1`, and `$C160`. A useful next capture
would retain MPRs and bounded instruction-fetch windows at those targets and
join them to the same candidate-reader events. This would test the active
callee source mapping; field and gameplay semantics would still require
separate evidence.

Run the analyzer with the authentic local BIN and either retained sidecar:

```sh
python3 scripts/analyze_theron_jp_candidate_pose_field_reads.py \
  .firestaff/data/theron/TQJP02.bin \
  .codex-scratch/theron-run17-source-window-20261203/theron.trace.main-ram-consumer
```

Run 18 uses the corresponding `theron-run18-source-window-20261203` path.

See the [start-pose audit](theron-runtime-start-pose-source-audit-20261203.md)
and [map-reader context report](theron-jp-map-reader-caller-scratch-observer-20261202.md)
for the remaining active-map, pose, and tile-consumer gates.
