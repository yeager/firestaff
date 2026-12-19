# Nexus VDP2 normal background enable state

The bounded gameplay compositor accepts any subset of NBG0, NBG1 and NBG2
in BGON. Disabled layers contribute no pixels and do not require a valid
active-layer scroll state. Other display profiles remain subject to the
existing register checks. The scanline builder retains the same frame-wide
BGON requirement and supplies empty lanes for disabled backgrounds.

The real-data regression uses the hash-pinned Ymir frame 300 capture. It
derives eight BGON combinations from its registers and checks layer counts
and equality between static and scanline composition. The unmodified frame
still undergoes the independent RGB reference comparison. The modified
register cases establish compositor behavior and have no corresponding
original Saturn screenshot.

Run `nexus_v1_vdp2_scene_gameplay_real` with
`FIRESTAFF_NEXUS_FRAME300_EVIDENCE_DIR` pointing to the verified frame 300
evidence directory.
