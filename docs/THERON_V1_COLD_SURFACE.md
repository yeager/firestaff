# Cold JP native surface comparison

The private PCE Fast frame 4300 receipt captures the rendered surface,
VRAM, SAT, VCE and VDC state after `VDC_RunFrame`. The test authenticates
all six files before comparing the native VDC renderer with the captured
active area. The 320 by 200 pixels correspond to surface origin (10, 23)
for this receipt's display geometry and pixel format.

The comparison uses PCE Fast's default 36-per-channel-step color map.
All 64,000 active pixels match for this snapshot. This establishes the
stable-frame renderer for this capture only. It does not establish that
the native game produces the captured VRAM, that all frames are stable,
or that the scene scheduler is complete.

Set `FIRESTAFF_THERON_FRAME4300_PREFIX` to the private capture prefix
to run the optional test. Keep the capture and original media private.
