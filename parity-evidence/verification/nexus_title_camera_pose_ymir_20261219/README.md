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

This proves the observed camera setter call and writes. The trace does not
establish the complete scene state producer or full title composition.
