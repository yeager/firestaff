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

Eight fresh-process hidden GL cases use the authored synthetic HDRI and
the full visible floor, checking smooth/rough dielectric and metal with flat
and procedural normal maps. The backend link and first material upload occur
once in each process. The test checks finite HDR, depth, normal, and velocity
outputs before comparing. Mean absolute HDR error for rough metal with a
normal map fell from 0.02685 to 0.00068; smooth metal with a flat map fell
from 0.03691 to 0.00014. Dielectric errors also improved: smooth/flat
0.04393 to 0.00772 and rough/normal 0.00988 to 0.00683. The eight case
tests passed in three repeated CTest runs. These are synthetic scene checks,
not original-media screenshots.

A prior monolithic test that changed and re-uploaded scene materials eight
times intermittently yielded an entirely nonfinite GPU HDR scene: 93,632
wall and 28,224 floor pixels, despite finite HDRI/material/camera inputs
and valid material/depth targets. Repeat render, re-upload, and backend
recreation did not recover within those bad processes. The fresh-process
cases had zero nonfinite HDR/depth/normal/velocity values. The observed GL
vendor was AMD, renderer `radeonsi` on Ryzen 9 9950X3D, Mesa 26.2.4. The
re-upload fault is separate from the CPU cache and remains unresolved; the
test no longer masks it with a border crop.

## Warm sampler optimization

The seven mip widths are powers of two. Replacing signed remainder with an
unsigned wrap mask and hoisting the four bilinear texel addresses preserves
the exact focused 448×272 HDR hash `059e7ab4b6fae523`. Eight alternating
baseline/optimized runs measured median cached CPU scene times of 15.85 and
15.47 ms, a 0.38 ms reduction. A nearest-neighbor BRDF lookup saved only
about 0.3 ms and worsened smooth-metal GPU parity, so it was rejected.
The null-cache branch and default Modern presentation are unchanged.
