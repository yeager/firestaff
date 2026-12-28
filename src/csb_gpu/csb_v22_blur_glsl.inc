/* A single depth test cannot validate four filtered colors across a
 * silhouette, e.g. the index-10 openings of a door (ReDMCSB DUNVIEW.C
 * F0111:4301-4336). Return the compatible radiance and its weight, so
 * a small fraction of a tap cannot dominate the rest of the blur. */
"vec4 post_blur_tap(sampler2D scene,sampler2D depths,vec2 p,ivec2 ds,ivec2 dc,"
"float center,vec2 slope,bool aperture,float owner){"
/* A motion ray belongs to one moving surface. Near-coincident actors
 * may pass every depth check but move independently. Only static scene
 * pixels carry the maximum owner tag (1), so a filtered tag of one is
 * unambiguous. For negative actor ranks check each sample. Aperture
 * gathers remain depth-only. Start the static color read alongside
 * depth, and wait for both tests before accepting it. */
"vec4 filtered=!aperture&&owner==1.0?textureLod(scene,p,0.0):vec4(0.0);"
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
"if((aperture||filtered.a==1.0)&&all(lessThan(delta,tolerance*post_depth_full)))"
"return vec4(aperture?textureLod(scene,p,0.0).rgb:filtered.rgb,1);"
"vec4 accepted=aperture?"
"1.0-smoothstep(tolerance*post_depth_full,tolerance*post_depth_cutoff,delta):"
"vec4(lessThan(delta,tolerance));"
"vec4 w=accepted*vec4(1.0-f.x,f.x,1.0-f.x,f.x)*vec4(1.0-f.y,1.0-f.y,f.y,f.y);"
"vec4 a=texelFetch(scene,lo,0),b=texelFetch(scene,ivec2(hi.x,lo.y),0);"
"vec4 c=texelFetch(scene,ivec2(lo.x,hi.y),0),e=texelFetch(scene,hi,0);"
"if(!aperture)w*=vec4(equal(vec4(a.a,b.a,c.a,e.a),vec4(owner)));"
"vec3 color=a.rgb*w.x+b.rgb*w.y+c.rgb*w.z+e.rgb*w.w;"
"return vec4(color,dot(w,vec4(1.0)));}\n"
