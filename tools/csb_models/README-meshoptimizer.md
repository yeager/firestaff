# Optional CSB asset ordering

The Tripo Golem importer can use [meshoptimizer](https://github.com/zeux/meshoptimizer)
to order the reduced indexed mesh for vertex cache and fetch locality. It
runs after simplification and preserves triangle winding and geometry. The
normal importer remains unchanged when `CSB_MESHOPT_ORDER` is unset.

Install the pinned CSB authoring dependencies in `tools/csb_models` with
`pnpm install --frozen-lockfile`. Set `CSB_MESHOPT_ORDER=1` when running
the Blender importer. Node resolves meshoptimizer 1.3.0 from the local
installation. For a separate local installation, `CSB_MESHOPT_MODULE` may
point to the installed package directory. The
upstream package is MIT licensed. No dependency is downloaded by Firestaff.

The Modern Golem path now submits a seam-aware indexed mesh. Other actors
still use expanded triangles. The FIFO statistics model the source index
order and do not establish a GPU speedup. The shipped Golem table has not
been reordered by this tool. Reordering can change floating-point normal
accumulation order. Review the generated model before replacing the asset.

Run `node tests/test_csb_meshoptimizer_order.mjs` after installing the
authoring dependencies. On the checked-in 7,999-triangle Golem, the test
preserves the oriented triangle multiset and reduces simulated 16-entry
FIFO ACMR from 1.521 to 0.651. The existing Golem geometry test also passes
when compiled against the reordered table. The shipped table is unchanged.
