# Independent authentic JP first-person replay and state-only inspection — 2026-12-04

## Capture

An isolated Mednafen 1.32.1 PCE Fast profile booted the authentic Japanese
Rev. 1 CUE and Track 02 with the retail System Card. The operator held RUN for
four seconds to leave the card prompt, held Button I for four seconds to
select New Game, held Button I for four seconds to select FILE1, and then used
twelve one-second Button I holds with one-second releases through the
introduction. The resulting screenshot sequence reached the first-person
Akutuba view. This is a separate profile from the earlier save-acquisition
session, which remains at Game Over.

The emulator was stopped cleanly with autosave enabled. Its state is retained
outside the repository at
`.codex-scratch/theron-jp-firstperson-independent.mca` (229,294 bytes;
SHA-256
`fd72f3410d9a8a922156c0e323d72912b80077f811027fdbd9001df90a30b6c6`). The
profile's pre-run BRAM remains the known empty 2 KiB image (MD5
`dbdedb0ec809227b289c2bc5b18b9c9d`); no progressed `.sav` or `.mcs` was
produced. The emulator process exited cleanly. The state and screenshots are
private reference artifacts and are not committed.

## State inspection

The normal state inspector rejects this file because its embedded preview is
empty. The explicit `--diagnostic-empty-preview` path reports a Mednafen
1.32.1 state (`0x00103201`, 20 sections, 415,252 uncompressed bytes) and
matches authentic Track 02 bytes at user range `[0x9a11d,0x9a609)` uniquely
inside `HuC.ROMSpace + 0x68 * 8192`, at relative offset `0x1891d` and state
offset `0x2c423`. The current MPR slot 3 maps physical CD RAM page `$74`, giving
physical address `$0E891D`.

The state-only inventory also records VCE color-table, VDC VRAM and SAT hashes,
and VDC register values. It finds no contiguous BaseRAM map0-map3 copy. These
facts establish source-byte presence in the state and a bounded machine-state
inventory only. They do not prove which runtime consumer uses those bytes,
active-map identity, party pose, input effect, a cold CD-to-RAM handoff, or
rendering semantics. The state is not an accepted Firestaff save and is not
gameplay-parity evidence.

## Reproduction and verification

Use a private isolated Mednafen profile with the authentic JP CUE and System
Card. Hold the controls for several seconds at the boot prompt and title/file
menus; short taps may not advance those screens. Keep the emulator state,
screenshots and media outside Git. Run:

```sh
python3 tools/inspect_theron_mednafen_pce_fast_state.py \
  .codex-scratch/theron-jp-firstperson-independent.mca \
  .firestaff/data/theron/TQJP02.bin --diagnostic-empty-preview
```

The default inspection path must continue to reject the zero-preview state.
See [capture readiness](../../theron/THERON_CAPTURE_READINESS.md#jp-independent-first-person-state-only-capture-2026-12-04)
and [open save work](../../../TODO-theron.md#2026-12-04--acquire-a-progressed-authentic-jp-bram).
