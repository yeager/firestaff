/* G248 uses transparent palette index 10. Modern interpolates only its
 * alpha contour, clamped to texel centers inside the source rectangle.
 * The native texel centers retain their exact binary coverage. */
"float grate_coverage(sampler2D atlas,vec2 uv,vec4 rect){"
"return texture(atlas,clamp(uv,rect.xy,rect.zw)).a;}\n"
/* The source detail atlas writes zero RGBA in holes. Both atlases
 * use the same linear filter. Its albedo alpha gives the sum of the
 * visible weights, including on the nearest-tested G439 cutout. */
"vec4 grate_source_detail(vec4 detail,float weight){"
"return min(detail/max(weight,0.0001),vec4(1.0));}\n"
"float door_shadow_coverage(sampler2D atlas,vec2 uv,vec4 mask,vec4 grate){"
/* Rising leaves and split halves occupy only part of G248. Match the
 * visible surface's clamp to the full grate, including at the cut edge. */
"if(all(greaterThanEqual(min(mask.xy,mask.zw),grate.xy))&&"
"all(lessThanEqual(max(mask.xy,mask.zw),grate.zw)))"
"return grate_coverage(atlas,uv,grate);"
"ivec2 sz=textureSize(atlas,0);"
"return texelFetch(atlas,clamp(ivec2(floor(uv*vec2(sz))),ivec2(0),sz-1),0).a;}\n"
