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
/* Finite shadows integrate the source alpha between texel centers.
 * The point test remains exact. Clamp to the mask to avoid sampling the
 * neighboring atlas entry at the edge of a cropped leaf. */
"float door_shadow_soft_coverage(sampler2D atlas,vec2 uv,vec4 mask,vec4 grate){"
"if(all(greaterThanEqual(min(mask.xy,mask.zw),grate.xy))&&"
"all(lessThanEqual(max(mask.xy,mask.zw),grate.zw)))"
"return grate_coverage(atlas,uv,grate);"
"return textureLod(atlas,clamp(uv,min(mask.xy,mask.zw),"
"max(mask.xy,mask.zw)),0.0).a;}\n"
/* ReDMCSB DUNVIEW.C F0111:4301-4336 combines the destroyed mask
 * and moving door zones with index 10 transparency. Modern projects
 * nine points of the flame onto that same cutout. Rotate the grid so
 * horizontal and vertical bars both see nine distinct sample offsets.
 * Use half-open bounds so a sample on a split belongs to one leaf.
 * A sample outside the leaf passes through without reading the atlas. */
"float door_shadow_fraction_projected(sampler2D atlas,vec2 p,vec2 radius,vec4 mask,vec4 grate,float correlation){"
"if(all(lessThanEqual(radius,vec2(0))))return step(0.5,door_shadow_coverage(atlas,"
"mix(mask.xy,mask.zw,clamp(p,0.0,1.0)),mask,grate));"
/* Let a finite footprint integrate the visible G248 contour instead
 * of snapping an entire ninth of the shadow at each crossing. Fade to
 * the hard point test below half a source texel. A grazing projection
 * may cover many texels on one axis only. Use its widest axis to retain
 * continuous coverage there. Use the actual mask span so splitting a
 * leaf does not change the projected footprint. */
"vec2 span=radius*abs(mask.zw-mask.xy)*vec2(textureSize(atlas,0));"
"float blend=smoothstep(0.0,0.5,max(span.x,span.y));"
"float total=0.0;"
"for(int j=0;j<9;++j){vec2 q=vec2(j%3-1,j/3-1);"
"vec2 offset=mat2(0.60,0.25,-0.25,0.60)*q;"
"offset.y=correlation*offset.x+sqrt(max(1.0-correlation*correlation,0.0))*offset.y;"
"vec2 f=p+radius*offset;"
"if(any(lessThan(f,vec2(0)))||any(greaterThanEqual(f,vec2(1))))continue;"
"vec2 uv=mix(mask.xy,mask.zw,f);"
"float a=door_shadow_coverage(atlas,uv,mask,grate);"
"if(blend>0.0)a=mix(step(0.5,a),"
"door_shadow_soft_coverage(atlas,uv,mask,grate),blend);"
"else a=step(0.5,a);total+=a;}"
"return total/9.0;}\n"
"float door_shadow_fraction(sampler2D atlas,vec2 p,vec2 radius,vec4 mask,vec4 grate){"
"return door_shadow_fraction_projected(atlas,p,radius,mask,grate,0.0);}\n"
