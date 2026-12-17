# Nexus scene face visibility

The SH-2 routine at `0x0608eece` transforms each normal and writes a
sort bucket and a facing flag at `0x0608ef92`. It selects the second
face vertex when the first has zero depth. When both depths are zero,
it writes `0xffff0000`. The bucket calculation increments MACH before
XTRCT. The resulting value is multiplied by 16 and clamped to 31.

The native helpers reproduce these arithmetic operations. Callers must
supply the camera-space vertices and direction from the same scene
instance. The flag alone does not establish clipping, material ownership,
or permission to submit a draw.

## Capture verification

Build `src/nexus/nexus_v1_face_visibility.c` as a shared library and
capture SH-2 read register snapshots at `0x0608ef82` alongside memory
writes covering the transformed vertices, direction, normal stack, and
flag output. Use the same frame interval for both traces. The verifier
uses the master CPU only and checks the first two MAC products against
the register snapshot before accepting a reconstructed input.

```sh
cc -shared -fPIC -O2 -Iinclude src/nexus/nexus_v1_face_visibility.c -o visibility.so
python3 scripts/verify_nexus_ymir_face_visibility.py \
  --dumps /path/to/ymir/dumps --library ./visibility.so --require-matches 150
```

The Japanese retail frame 1605 capture yielded 155 matching flags and
20 skipped inputs whose shared workspace could not be reconstructed
reliably. The current Nexus debug build completed the capture successfully. These
results validate the selected trace records only.
