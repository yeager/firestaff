# Optional CPU roughness-aware HDR reflections

The Modern CPU scene previously sampled one sharp equirectangular HDR texel
for every reflection and multiplied it by `1 - roughness`. The opt-in GPU
renderer instead builds seven 128×64-to-2×1 GGX-prefiltered environment mip
levels and a 64×64 split-sum BRDF lookup. Its shader selects a continuous mip
LOD from material roughness. The old CPU path therefore gave rough metals a
sharp environment image with incorrect reflection energy.

`Dm1ModernSpecularEnvironment` is a caller-owned, zero-initialized cache.
`dm1_modern_specular_environment_build()` constructs the same 64-sample GGX
levels and 128-sample split-sum lookup from an already admitted in-memory HDR
image. The caller binds it through `Dm1ModernScene.specularEnvironment` and
must rebuild when that image changes. It owns about 160 KiB of derived float
data and has no disk I/O. Construction is atomic: an invalid source or failed
allocation leaves any previous cache intact. A null or mismatched binding
uses the original sharp CPU path byte-for-byte, so current host, classic
presentation, gameplay, and default Modern frames are unchanged. The live
host does not bind this cache yet.

The implementation follows `dm1_modern_gl.c` `prefilter_texel()` and
`integrate_brdf()` sampling contracts. At render time it bilinearly samples
the two neighboring mip levels and the BRDF lookup, then interpolates the
mip result by `roughness × 6`. Base color, metallic, normal-map direction,
direct lighting, and the authenticated source bitmap remain otherwise owned
by their existing paths.

## Focused evidence

The 448×272 CPU test uses a high-contrast synthetic HDR map. With metal at
roughness 0.90, red reflection variance across floor pixels fell from
0.000945 to 0.000199. Dielectric and metal samples at roughness 0.08 and
0.90, both with and without a normal map, showed a nonzero response. An
intentionally mismatched cache binding reproduced the null-cache HDR frame
byte-for-byte. The cache build measured 30.85 ms once; eight warm CPU scene
renders averaged 12.32 ms without the cache and 15.89 ms with it on this
machine. This optional cost exceeds the current 16.7 ms full-frame target
after postprocessing, so the host keeps the cache unbound.

The hidden 448×272 GL comparison uses the authored synthetic HDRI and
interior floor pixels with matching material and depth. Mean absolute HDR
error for rough metal fell from 0.04576 to 0.00033 without a normal map and
from 0.04603 to 0.00056 with one. Smooth metal fell from 0.11924 to 0.00045
without a normal map; dielectric cases also improved, with remaining diffuse
irradiance differences. The GPU fixture can produce nonfinite HDR values at
the outermost clipped floor edge while material/depth still identify floor;
the reflection oracle excludes eight border columns and does not establish
full-frame GPU correctness. Both focused CTests pass in Release mode. These
are synthetic scene checks, not original-media screenshots.
