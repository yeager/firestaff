/* G248 uses transparent palette index 10. Modern interpolates only its
 * alpha contour, clamped to texel centers inside the source rectangle.
 * The native texel centers retain their exact binary coverage. */
"float grate_coverage(sampler2D atlas,vec2 uv,vec4 rect){"
"return texture(atlas,clamp(uv,rect.xy,rect.zw)).a;}\n"
