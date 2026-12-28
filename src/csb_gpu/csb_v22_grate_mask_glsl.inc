/* G248 uses transparent palette index 10. Modern interpolates only its
 * alpha contour, clamped to texel centers inside the source rectangle.
 * The native texel centers retain their exact binary coverage. */
"float grate_coverage(sampler2D atlas,vec2 uv,vec4 rect){"
"return texture(atlas,clamp(uv,rect.xy,rect.zw)).a;}\n"
"float door_shadow_coverage(sampler2D atlas,vec2 uv,vec4 mask,vec4 grate){"
"if(all(equal(mask,grate)))return grate_coverage(atlas,uv,mask);"
"ivec2 sz=textureSize(atlas,0);"
"return texelFetch(atlas,clamp(ivec2(floor(uv*vec2(sz))),ivec2(0),sz-1),0).a;}\n"
