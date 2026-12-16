# Theron case 1 drawing through the native VDC

The adapter executes the bounded first A=1 dispatch described in
THERON_V1_SCENE_CASE1.md. It decodes the selected eight-byte $4842
surface table entry and issues the rectangle followed by the two outlines
through the existing VDC bridges. It checks the complete tile range, surface
width, table index and VDC increment before the first write. The caller
supplies the stage, flags, bounds and source table. The adapter does not derive
them from the map or execute later dispatches.

The test observes every native VWR commit and compares addresses and words
against an independent pixel oracle in source command order, for both
last-stage and ordinary colors. It also checks rejected inputs leave the device
unchanged. The bridges expand each command into tile writes. Their VWR order
is a native bridge transport order, not an instruction-by-instruction replay of
the original CPU's VDC traffic. Display timing and other device effects remain
caller-owned.
