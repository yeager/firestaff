/* A single depth test cannot validate four filtered colors across a
 * silhouette, e.g. the index-10 openings of a door (ReDMCSB DUNVIEW.C
 * F0111:4301-4336). Return the compatible radiance and its weight, so
 * a small fraction of a tap cannot dominate the rest of the blur. */
"vec4 post_blur_tap(sampler2D scene,sampler2D depths,vec2 p,ivec2 ds,ivec2 dc,"
"float center,vec2 slope,bool aperture){"
"vec2 sample_pos=p*vec2(ds)-0.5;"
"ivec2 base=ivec2(floor(sample_pos));vec2 f=fract(sample_pos);"
"ivec2 lo=max(base,ivec2(0)),hi=min(base+1,ds-1);"
"vec4 d=vec4(texelFetch(depths,lo,0).r,texelFetch(depths,ivec2(hi.x,lo.y),0).r,"
"texelFetch(depths,ivec2(lo.x,hi.y),0).r,texelFetch(depths,hi,0).r);"
"vec2 step_z=vec2(hi-lo)*slope;"
"vec4 predicted=center+dot(slope,vec2(lo-dc))+"
"vec4(0.0,step_z.x,step_z.y,step_z.x+step_z.y);"
"vec4 delta=abs(d-predicted);"
"vec4 tolerance;"
"for(int i=0;i<4;++i)tolerance[i]=post_history_depth_tolerance(max(d[i],predicted[i]));"
/* Let hardware filter taps wholly inside the common depth tolerance. */
"if(all(lessThan(delta,tolerance*post_depth_full)))"
"return vec4(textureLod(scene,p,0.0).rgb,1);"
"vec4 accepted=aperture?"
"1.0-smoothstep(tolerance*post_depth_full,tolerance*post_depth_cutoff,delta):"
"vec4(lessThan(delta,tolerance));"
"vec4 w=accepted*vec4(1.0-f.x,f.x,1.0-f.x,f.x)*vec4(1.0-f.y,1.0-f.y,f.y,f.y);"
"vec3 c=texelFetch(scene,lo,0).rgb*w.x+texelFetch(scene,ivec2(hi.x,lo.y),0).rgb*w.y+"
"texelFetch(scene,ivec2(lo.x,hi.y),0).rgb*w.z+texelFetch(scene,hi,0).rgb*w.w;"
"return vec4(c,dot(w,vec4(1.0)));}\n"
