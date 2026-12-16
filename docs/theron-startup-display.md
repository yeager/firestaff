# Theron startup display sequence

The startup display coordinator connects the bounded System Card geometry
and cold-display projections to the retained Track 02 BAT source. The game
RAM stub at $3961 waits through $E07B, sets MWR through $E069, calls
$E29D, writes the HSR/HDR high bytes, and jumps to $4000. The game
then makes the $4006–402C cold-display calls. After $403D calls $4190,
the far call at $41A7 enters $6D:D868 in JP or $6D:D8A3 in US.
The BAT routine draws entries, waits through $4526, starts a 1600-word
VRAM DMA, waits again, and draws the shifted entry.

The caller supplies actual initial BIOS shadows and owns the VDC,
VCE control, source assets and time. Begin is called after the stub's
first wait. Each VBlank call represents one completion of a cold-display
wait. The BAT call represents the actual far-call boundary. Each BAT wait
requires an observed change of $28B7. DMA cycles and SAT DMA remain
caller-owned. Other IRQ or game writes must be accounted for by the
caller. This coordinator does not infer a startup trigger from a host
launch, publish a gameplay frame, or select scene content.

The scene assets must have been authenticated by
`theron_v1_scene_assets_read` and remain bound to the same image.
The focused C test reads the original raw BAT table for each region.
