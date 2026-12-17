# Nexus title scene camera

The retained TRV2 capture provides a bounded comparison of native scene transforms with the Saturn SCU DSP output. The verifier checks the SHA-256 hashes of the capture files, retail DM.BIN and LEV00.DGN, and the independent frame 8037 WRAM reference.

Frames 8035 through 8038 each contain 63 paired matrix transfers. The native camera transform reproduces the first 12 words. The remaining 62 transfer addresses agree with the recorded SH2 pointer writes. For frame 8037, walking the captured scene root at `0x06049b10` with the recorded parent matrix reproduces all 62 output matrices. The camera block also matches the independent reference.

The root address and parent matrix come from the capture. Their construction during live startup remains unverified. Geometry matching against LEV00 yields 24 unique matches, 35 ambiguous matches, one unmatched node, one invalid mesh and one meshless node. A geometry match alone does not establish material or instance ownership.

## Verification

CTest builds the `nexus_title_camera_test_bridge` shared library from the native scene sources. A standalone shared library can also be built from the scene camera, scene node, scene mesh bind, fixed projection and SH2 trigonometry sources. Run `scripts/verify_nexus_title_scene_camera.py --help` for the required paths. The library must export the scene camera decode and transform, scene node transforms, and scene mesh match functions.

The test wrapper `tests/test_nexus_title_scene_camera_real.py` accepts paths through these environment variables.

- `FIRESTAFF_NEXUS_TITLE_CAMERA_BUNDLE` points to the retained capture directory.
- `FIRESTAFF_NEXUS_TITLE_CAMERA_LIBRARY` points to the native shared library.
- `FIRESTAFF_NEXUS_TITLE_CAMERA_DM_BIN` points to retail DM.BIN.
- `FIRESTAFF_NEXUS_TITLE_CAMERA_LEV00` points to retail LEV00.DGN.
- `FIRESTAFF_NEXUS_TITLE_CAMERA_REFERENCE_WRAM` points to the independent frame 8037 WRAM dump.

The wrapper returns 77 when the evidence paths are not configured. The verifier rejects changed input files. Captures and retail data are not included in the repository.

CTest supplies the bridge path to the wrapper. Set the four evidence and retail-data variables and run `ctest -R ^nexus_title_scene_camera_real$` from the build directory. The library variable is needed only for a standalone wrapper invocation.
