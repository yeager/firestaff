# Natural JP motion and BRAM observation

A cold, isolated PCE Fast run of the original Japanese Rev. 1 disc reached the dungeon using host keyboard input. The observer recorded a genuine execution of the mapped `$C1FC` TII and its subsequent `$C203` boundary. It did not inject guest state or supply game data.

## Receipt

The mapped instruction was `TII $20B4,$2040,$0002`, with MPR1 `$F8` and MPR6 `$6E`. One paired observation changed `$2040/$2041` from `02/03` to `01/03`, matching the staged `$20B4/$20B5` bytes. `$203F` was `01` on both sides. Another paired transfer occurred during initialization with zero bytes. The trace contained no observations at the selected `$D334/$D349` command sites. The movement is therefore a source-qualified copy, not proof that a particular key chord caused it.

Three paired `$E051` entry/return observations were recorded. Two changed the 2048-byte BRAM hash and one did not. The changes occurred in startup or menu context, before the observed dungeon transfer. The resulting private HUBM file contained a `DMS-SG.001` record of size `$01A9`. This does not establish a progressed or stage-clear save, nor does the in-memory hash alone establish disk persistence.

The host input used Return for Run, Z for I, X for II and arrows for direction. After a five-second wait, Return was held for four seconds, followed by two four-second Z holds and sixteen one-second Z holds with one-second gaps. After entering the dungeon, X was held 0.2 seconds before each 0.5-second Right, Up, Left and Down press. Each arrow was released 0.2 seconds before X. The observer has no frame or host-event timestamps, so the exact chord associated with the copy is unknown.

## Provenance

SHA-256 values for the observed run follow. Original media, firmware, raw traces and the save remain outside the repository.

| Artifact | SHA-256 |
| --- | --- |
| Mednafen 1.32.1 source archive | `de7eb94ab66212ae7758376524368a8ab208234b33796625ca630547dbc83832` |
| Original `src/pce_fast/huc6280.cpp` | `362dbafa3b655c863f9948eef709b351ab9d8fda60c26da6749d002c2f9c7ab3` |
| Original `src/pce_fast/huc.cpp` | `555207ca004229d6ef9f902865501a4355de1bd84429cd41f4e84c2ce0d93b74` |
| Observer patch | `05f4474fdb9c296b003a7a9ec7a40a8fde19217d14c2d48dc488f701a86e7c7a` |
| Patched `huc6280.cpp` | `2fbbec14df969180ecc0a716af2c47cd8b0102c190236e7e073b50c1554035ab` |
| Patched `huc.cpp` | `85df1820fa27a55eb48a74b22d066108fcb8fa99ed131918752aefbe861e89ff` |
| Observed executable | `4f5b610ade879c859513b11da0c61608596c885847241d66ae14dc9227d83537` |
| JP CUE | `0ef0f3e21612315d4a669c0a950515fb92445c7d4e1a70a2c3b15e1f7c983e77` |
| JP Track 02 MODE1/2048 | `9af44aa835cc34c06904a7fa09aa21e38df2d92e2577fa112e66b6f1daeab4d5` |
| System Card 3 | `df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1` |
| Private trace | `d84b0534f2a8bfb5b383eea36030d2df66063887801a6a37989f495b6c2660ed` |
| Private final BRAM | `de8e415730226a1f0e39666b1ea291b6abec07bcaeb7223dc33ea01a71f89eaa` |

The published patch uses zero context against the pinned source files. The observed build used the same resulting source with a contextual patch of SHA-256 `e10132c492935bc23fe2c46cb958463901d28d211f9e068cbcd03f11195bd104`.

The binary hash identifies the observed build. Compiler, platform and build paths can change the binary hash on reproduction.

## Reproduction

Use operator-owned media and firmware. Run the following on a dedicated Linux build host with the Mednafen build dependencies, Xvfb and xdotool. Set `ARCHIVE` to the upstream 1.32.1 tar.xz and `WORK` to a new private build directory outside the checkout. The verifier requires a configured source tree for its headers.

```sh
mkdir -p "$WORK"
tar -xJf "$ARCHIVE" -C "$WORK"
patch -d "$WORK/mednafen" -p1 < scripts/mednafen_1.32.1_theron_motion_receipt.patch
(cd "$WORK/mednafen" && ./configure --enable-pce-fast && make -j1)
```

Before patching, source verification can be run with a separately configured pristine source tree.

```sh
sh scripts/verify_theron_motion_source.sh "$PRISTINE_CONFIGURED" "$ARCHIVE" "$WORK"
sh scripts/capture_theron_motion_receipt.sh "$WORK/mednafen/src/mednafen" "$SYSCARD" "$CUE" "$WORK/capture"
python3 scripts/verify_theron_motion_receipt.py "$WORK/capture/motion.trace" --require-move --require-bram-change
```

The capture command creates a new private home and Xvfb display. The input schedule is timing-sensitive. A failed requirement or absent trace is inconclusive and must not be treated as a successful reproduction.

The observer reads only mapped base RAM, the specified instruction bytes and the internal BRAM array. It writes host-side trace records only. It samples selected instruction boundaries and is not a complete memory-write or controller-poll trace. The verifier checks event ordering and mapped addresses and rejects truncated or incomplete pairs. Neither tool proves a game-driven stage-clear save, collision correctness, active map identity or native gameplay parity.

## License

The patch targets the separately obtained Mednafen 1.32.1 source, which is distributed under GPL-2.0-or-later. The patched Mednafen source and its executable remain subject to that license. Firestaff does not bundle Mednafen, firmware, game data, raw captures or the resulting executable. The repository's standalone scripts and documentation use the repository license.
