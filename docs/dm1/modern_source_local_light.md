# Modern source-driven local lighting

The experimental Modern local light uses the active PC34 dungeon light level,
including carried torch and magical light contributions. Enable it with
`FIRESTAFF_DM1_MODERN_SOURCE_LOCAL_LIGHT=1`.

The renderer approximates the light as a warm point near the camera. It uses
bounded inverse-square attenuation, a smooth cutoff and soft visibility
sampling. The position and color are artistic approximations. The source
provides a light level, not a physical emitter position or spectrum.

The CPU and GPU paths share the attenuation parameters. The focused shadow
test checks their lighting behavior. An optional original-media test uses an
authentically collected and equipped HoC torch, then places the party at a
controlled corridor pose to compare frames with the light enabled and disabled.

Run the original-media probe with
`FIRESTAFF_TEST_DM1_SOURCE_LOCAL_LIGHT_PROBE=1` and
`FIRESTAFF_DM1_DATA_DIR` pointing to the authorized PC34 archive. Use the
offscreen SDL video driver for headless execution.
