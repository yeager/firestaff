# Japanese title VDP1 colour-bank sprites

The bounded word-surface adapter consumes mode-0 normal or distorted sprites
from the fingerprinted Japanese TITLE.BIN. It preserves the VDP1 colour-bank
code for subsequent VDP2 interpretation. The caller must bind the packet,
source offset and clipping state to the same scene instance. The adapter
does not determine command order or authorize presentation.

The frame-8037 real-data test uses the hash-pinned VDP1 VRAM snapshot and
checks the five normal sprites at command addresses 0x1560 through 0x15e0
against the corresponding TITLE.BIN spans. It compares native word output
with the same sprites represented using an explicit 16-entry colour table.
The table is derived from the captured bank code for this differential test.

Set FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN to the retail file and
FIRESTAFF_NEXUS_YMIR_TITLE_VDP1_DIR to the retained
pr212-authenticated-frame8037-20261031/dumps directory. The test skips when
these inputs are absent.

The Japanese menu's three-row layout also has a static producer in DM.BIN.
The SH-2 loop at 0x0603ffd0 reads 18-byte records at 0x0604bc50 and emits
the selected row's two markers and every row's label. The command builder
at 0x06083a30 reads a runtime sprite descriptor table. Its allocation and
animation state remain necessary to produce live commands.
