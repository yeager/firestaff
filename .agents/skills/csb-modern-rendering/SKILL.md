---
name: csb-modern-rendering
description: Work on Firestaff CSB Modern 3D rendering, source-backed assets and focused visual verification. Use for CSB Modern shader, material, geometry or asset-tool changes.
---

# CSB Modern rendering

Read the repository's AGENTS.md and check the worktree and agent coordination
before editing. Limit changes to CSB Modern. Preserve Original mode and
gameplay state. Check matching DM1 and DM2 assets before authoring a duplicate.

Use ReDMCSB and locally owned media in .firestaff/data to identify the
source object, aspect, palette and placement. Keep generated artwork and
original media out of Git unless the repository explicitly permits the
artwork. Keep editable authoring sources and verify exports before import.
Use Tripo only within the user's authorized credit budget.

The GL renderer shares PBR, lighting and post-processing across scene
geometry and actors. Test material changes with the original F31E and F31J
palettes. Treat a projected upper-body focus as an approximation. The
optional planar pass needs a source-backed horizontal surface and is disabled
in live CSB. Fountain ornaments and Water Elementals do not establish one.

Run focused CMake targets with -j1 and tests with -j2 in a task-specific build
directory outside the source tree. The Linux OpenGL build registers
csb_v22_modern_gl_original_E/J, csb_v22_planar_gl_original_E/J and
csb_v22_golem_index_gl_original_E/J with CTest. A missing local edition or
GL context returns skip 77. The same probe
supports --check-wide-extent when changing output bounds. Compare disabled
and enabled output and report whether tests used hardware, software GL or
controlled geometry. Document remaining live-display and performance limits
in TODO-csb.md and DONE-csb.md.

Evaluate external authoring tools for license, dependencies and measurable
benefit before integrating them. The optional Infinigen study and LYGIA
assessment are in docs/csb. Keep external tooling outside the game runtime.

The OpenAI Game Studio 3D asset pipeline recommends stable pivots, consistent
orientation, material reuse and runtime size budgets. Apply these checks to
the existing Tripo-to-C importer and meshoptimizer tests. CSB ships bounded
C mesh tables and uses native OpenGL, so browser-specific runtime guidance
does not apply. Review screenshots for silhouette, depth, HUD obstruction and
material regressions when a matched scene is available.
