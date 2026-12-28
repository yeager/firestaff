# PC34 original executable: bounded PCRECOMP probe

This probe used the original `DM.EXE` member of the local DOS English Version 34 archive. The executable and all generated decoder output stayed in a private directory outside Git. No executable bytes were uploaded or run.

## Reproduction boundary

PCRECOMP was checked out at `a23ba8b9f765946714590b475222050608df9bfa`. The `decode16.py` and `analyze.py` SHA-256 values match those recorded in [the earlier assessment](pcrecomp_dm1_assessment.md). The original ZIP member is 11,471 bytes with SHA-256 `4c79b43276f1eb3191d496ba71f8e4c03380d252193561bc6bba6017ef554db4`.

The original is an LZEXE 0.91 packed DOS MZ image. Its header declares exactly 11,471 bytes: 32 header bytes, 11,439 load-image bytes, zero relocation entries, entry `02AC:000E` (file offset `0x2AEE`), and overlay number zero. There are no trailing file bytes for PCRECOMP's overlay scanner. A 256-byte decode window beginning at the packed entry shows loader instructions including `rep movsb`; it is not game logic. Running `analyze.py` directly on this packed image found zero candidate functions.

The pinned PCRECOMP `tools/drm/unlzexe.py` decoded it without executing it. The resulting private image is 18,704 bytes with SHA-256 `be5b99b2fa0016b0fc0d075c27987d1a9f8d057d25b0346b4273af9ab34ee40c`: 1,024 header bytes, 17,680 resident bytes, 122 relocation entries and entry `0000:0000` (file offset `0x400`). Its declared MZ image ends exactly at the file end; the relocation table ends at offset 516 within the 1,024-byte header. The first 256 bytes at the unpacked entry begin with DOS startup, including `int 21h` function `30h` (DOS version query). This is a static decode, not execution or a proof of runtime behavior.

Commands (with the original ZIP member copied only to a private, ignored path):

```bash
python3 tools/drm/unlzexe.py DM.EXE DM.unpacked.EXE
python3 tools/disasm/decode16.py DM.EXE 0x2AEE 0x100
python3 tools/disasm/analyze.py DM.EXE
python3 tools/disasm/decode16.py DM.unpacked.EXE 0x400 0x100
python3 tools/disasm/analyze.py DM.unpacked.EXE
```

The unpacked `analyze.py` pass completed in under one second over the 17,680-byte resident range. It reported 107 candidate functions, zero overlays, 7,349 instructions within candidate functions, and 95 extracted strings. These are heuristic PCRECOMP counts, not validated DM1 function boundaries. The categorizer labeled 106 candidates unknown and one `gfx`; its output still carries Civilization-specific headings. Strings in the unpacked image include `VGA Graphics`, `EGA Graphics`, `Tandy Graphics`, `Mouse`, `IBMIO`, and `No compatible graphics adapter found.` Together with the startup decode, this supports treating `DM.EXE` primarily as a DOS setup/selection component for further investigation. It does **not** locate a dungeon viewport or gameplay input routine, nor establish a correspondence with ReDMCSB's `DUNVIEW.C` or `MOVESENS.C`.

## Follow-up: game-code member

The archive also contains `FIRES`, `ANIM`, `EGA`, `IBMIO`, `SELECTOR`, `SWOOSH`, `TANDY`, and `VGA` MZ members, plus data members. `FIRES` is the strongest game-code candidate. The launcher contains the literal `FIRES`; `FIRES` is substantially larger than the other MZ members and its unpacked strings include spell messages, save/load messages, and paths to `DATA\\DUNGEON.DAT` and `DATA\\GRAPHICS.DAT`. These strings identify game-facing code but do not by themselves locate the viewport or input routines.

The original `FIRES` member is 94,779 bytes, SHA-256 `ebf84045c3edbce7690b826eadbea2e278fbb4c0a3cc19a470552586f37712eb`, and carries the `LZ91` signature. Its packed MZ image occupies the entire file, with a 32-byte header, zero declared relocations, entry `1665:000E`, overlay number zero, and no trailing file bytes. The pinned `unlzexe.py` decoded it privately to a 178,224-byte MZ image, SHA-256 `fc79ac65046e3d96c189ac3dd20ad40bacb8debee2cd1c7d2c33ca2d8f82fe94`. The unpacked header is 10,240 bytes, with 2,518 relocations; the 167,984-byte resident image ends at file end and starts at entry `0000:0000` (file offset `0x2800`). The relocation table fits within the header.

Only the first 256 bytes at that unpacked entry were passed to `decode16.py` (`0x2800 0x100`). It decoded 93 instructions, beginning with DOS startup and `int 21h` function `30h`. No full `FIRES` analyzer pass was run because the 168 KB resident image calls for a targeted question and the dedicated large-analysis host. The next step for a viewport or input claim is to locate a candidate routine in this unpacked image and compare it with a named ReDMCSB function, with execution or trace evidence where needed.

## Targeted map5 wall-sensor decode

The preserved I34E `FIRES.MAP` binding in
`parity-evidence/pass273_dm1_v1_fires_public_symbol_unblock.md` names
`F0275_SENSOR_IsTriggeredByClickOnWall` at link `1126:1405`. With the
unpacked MZ header at `0x2800`, the candidate file offset is `0x14e65`.
The pinned PCRECOMP revision and decoder hash above were rechecked before
decoding only `0x500` bytes from that offset in the privately retained
original `FIRES.unpacked.EXE` (SHA-256
`fc79ac65046e3d96c189ac3dd20ad40bacb8debee2cd1c7d2c33ca2d8f82fe94`).
The private decode text has SHA-256
`a33a8087ef4404097c4a978bd575eb37f74b99ce854cc5686c214bca6e1f1237`.

The candidate begins with a 16-bit function prologue and decodes the
Thing type `3` for wall sensors. Its ten-entry sensor dispatch table at
segment `1126:1892` includes type `1` targeting IP `1522` (file
`0x14f82`). That branch extracts the sensor effect from byte `+4`,
compares it with `3` (HOLD) at file `0x14f97`, and branches to the skip
path for HOLD. Other effects continue to dispatch. This agrees with
ReDMCSB `MOVESENS.C` F0275 C001 and the original-media fixture where
wall sensor376's SET opens map5 fake wall `(23,23)` from inside the food
chamber. It is a bounded static original-byte correspondence, not an
original FIRES execution trace. No pinned F0276 address was found for a
parallel floor-sensor decode; source F0276 and the native fixture remain
the evidence for sensor196's C002 HOLD behavior.

## Targeted viewport presentation decode

The pinned PCRECOMP decoder was run again on the authenticated I34E
`FIRES` member, unpacked with its `unlzexe.py`. The unpacked SHA-256
matches the value above. The public I34E map binding for
`F0097_DUNGEONVIEW_DrawViewport` is `20D6:1E31`, giving file offset
`0x25391` after the `0x2800` MZ header. Decoding the first `0x180`
bytes yields a prologue, a mouse-coordinate bounds check, a palette
selection branch and a viewport-driver call.

At file offset `0x2545F`, the indirect far call uses driver offset
`0x24`, consistent with the viewport blit entry in ReDMCSB
`DRAWVIEW.C` lines 850–857. The nearby loads from data offsets
`0x3D2A` and `0x3D2C` match the viewport bitmap pointer binding
in the public map. The branch at `0x25402` compares the party map
index at `0x3C8A` with `0xFF`, consistent with the entrance case in
the palette switch. These observations support the existing source
binding. They do not establish the behavior of the indirect driver or
an executed VGA capture.

The private decode text SHA-256 is
`e56b7937cb7b6558810e2869c1eedac08e6a9ec8e6ae6147b31a1c2cd8c2c033`.
Keep the original executable and decoder output outside Git.
