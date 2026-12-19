# Nexus title camera pose

The Ymir `--debug` capture records 64 master SH-2 writes over VDP1 frames
8030–8037. All eight writes per frame originate in the camera setter at
`060892ce`, with return address `06010d48`. The caller is the title pose
path. The trace has no dropped rows. Its values match the captured camera
block in Work RAM-HI.

The work-RAM capture SHA-256 is
`a4babded82f6118458c7c6bfb66e8f8c2c9fbfe3572aba4106f557923e46c4e9`.
The original media and full RAM dump remain outside the repository. Verify the
retained trace with

```sh
python3 -B scripts/verify_nexus_title_camera_trace.py --work-ram <wram-hi.bin>
```

Omit `--work-ram` to verify the retained trace alone. The RAM check requires
the exact capture identified above.

A separate capture records the read at `06010d20` and the CPU registers.
The eight rows for frames 8030–8037 are retained as an excerpt. Each has
`R8=060746c0`, a read at `R8+6`, and `R3=060792b0`. The source receipt
covers all 1,145 reads and reports no dropped rows. The complete read CSV
and register CSV SHA-256 values are respectively
`527410f718e85e7154a29ed300cd860b4fc38f36a7a48322b8efe630586dd6d6` and
`178c33dff840589ee01983d7959f99a40b1c7c22293e029b58b802d2ab0bd5ef`.
The separate work-RAM capture SHA-256 is
`8e4c342f7935741d975961142c2459592d12f062b5160d29a394c4f3bd96d9b1`.
Use `--pose-work-ram <wram-hi.bin>` to check the source pointers and angle
words against that capture.

The read capture used the same boot input sequence below, with
`--trace-sh2-reads-pc 0x06010d20 --trace-sh2-read-registers` in place of
the write-trace options. The source instructions at `06010cf8..06010d2e`
copy source words at offsets 16 and 6 into the pose destinations. In this
capture the destinations alias. The third camera angle remains in the pose.

A third capture watches `06064568` from boot. Its complete 18-row trace
records the title setup store at `0601f5a0` on frame 6884, writing
`060746c0`. The source setup uses the zero-index allocator path. The
captured work-RAM SHA-256 is
`523f222550b1f25d079147a36b93c4077645b05231fd8b67a53d0ccadcb798d8`.
Use `--pointer-work-ram <wram-hi.bin>` to check the stored pointer.
`scripts/verify_nexus_title_setup_sh2.py <DM.BIN> <wram-hi.bin>` checks
the bounded setup instructions. The caller's angle is supplied from the
capture. External calls remain outside the instruction verifier.

Two additional captures follow the angle back to its producer. On frame 6884,
the master SH-2 stores `8000` at `06064546` from `060110FC`. The caller
reads the word at `06021092` and passes it through the initializer, which
writes the title pose at `060746D0`. The complete watched-write trace has
seven rows and no dropped rows. Its work-RAM SHA-256 is
`e457ac2f08d2769e4887a0712036a3368693248c085acd3de8fd1f5e4ea6ae49`.
Use `--mode-work-ram <wram-hi.bin>` to verify that capture. The retained
single-row read and pose-write excerpts have separate receipts. The bounded
instruction verifier accepts the retail DM and a pinned work-RAM capture.

```sh
python3 -B scripts/verify_nexus_title_angle_sh2.py <DM.BIN> <wram-hi.bin>
```

The initial-mode helper reproduces the first call's branch at `0601100E`
through `06011074`. It accepts the live long at `0604BE2C`, selecting
mode 3 for state 2 and mode 0 otherwise. Subsequent loop iterations use
another path. The mode-zero helper reads the literal from authenticated DM
data. Its caller must establish the live state and ensure no intervening
writer replaces the value. The real-data test uses `FIRESTAFF_NEXUS_JAPANESE_DM_BIN` and
`FIRESTAFF_NEXUS_TITLE_FIRST_FRAME_WORK_RAM`. The latter points to the
separate first-frame capture with SHA-256
`16456fb8c017a6005dfd46eb7604983ddc08f9cf9d08218a5c761e8e09d7ae38`.

A same-input capture records one master read at `0601100E` from
`0604BE2C` on frame 6884. The register snapshot confirms the address in
R2. Its final work-RAM SHA-256 is
`bd54f62e57055e59794a4f6772edf47398aba72d04800a910c220ebaa8b52d52`
and the final state word is 1. The trace does not record the loaded value
at the instant of the read. Use `--entry-work-ram <wram-hi.bin>` to verify
the final snapshot. A separate bounded write trace records the angle store
on the same frame.

The bounded state-write capture records 28 writes with no dropped rows.
Its last write is the master long store at `0601160A`, which writes 1 to
`0604BE2C` on frame 6826. The read on frame 6884 occurs after that write
within the traced interval. The source calls `06017E30` immediately before
the store. The function's return-value producer remains unverified.
Use `--writer-work-ram <wram-hi.bin>` to verify the final snapshot with
SHA-256 `84f75085d95d00c241b5f7b3c749cf5e261443a7a6474e29241d82c79845d82a`.

The capture used a separate Ymir profile with the Japanese IPL and retail
disc, and the following scheduled input. Set `YMIR`, `PROFILE` and `CUE`
to the corresponding local paths. Preserve the resulting dump before another
capture. Frame indices can vary with startup timing.

```sh
"$YMIR" --debug --fast-forward --profile "$PROFILE" --disc "$CUE" \
  --capture-boot-frames 9120 --capture-no-present --dump-memory \
  --capture-pad-input 700:right:2 --capture-pad-input 720:right:2 \
  --capture-pad-input 740:right:2 --capture-pad-input 760:right:2 \
  --capture-pad-input 780:right:2 --capture-pad-input 800:right:2 \
  --capture-pad-input 830:a:2 --capture-pad-input 7000:start:2 \
  --capture-pad-input 9000:start:60 \
  --trace-sh2-writes-begin 0x0609707c --trace-sh2-writes-end 0x060970a0 \
  --trace-sh2-writes-frame-range 8030:8045 --trace-sh2-writes-max-rows 30000
```

These captures establish the observed camera setter call, pose-source read
and title pointer store. They do not establish the complete scene state
producer or full title composition.
