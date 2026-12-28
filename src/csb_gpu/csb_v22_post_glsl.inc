/* Scale display-space limits with vertical resolution. Horizontal resolution
 * may grow independently on ultrawide displays. Keep small render targets
 * within the existing minimum budgets. */
"float post_pixel_scale(float height){return max(1.0,height/1080.0);}\n"
"float post_dof_limit(float height){return 24.0*post_pixel_scale(height);}\n"
"vec2 post_blur_velocity(vec2 velocity,vec2 extent){"
"vec2 pixels=velocity*extent;float magnitude=length(pixels);"
"float limit=8.0*post_pixel_scale(extent.y);"
"return velocity*min(1.0,limit/max(magnitude,1e-6));}\n"
/* Keep four to eight taps. Each extra tap starts at zero weight.
 * For span s and n=ceil(s), samples 0..n-1 lie at k/s. A final tap
 * at 1 with weight n*(s+1-n)/s centers the shutter at 1/2. */
"vec3 post_motion_kernel(float pixels){"
"float span=clamp(0.5*pixels,4.0,8.0),n=ceil(span);"
"return vec3(n,1.0/span,n*(span+1.0-n)/span);}\n"
/* Clamp the offset and weight together. Only the last tap reaches
 * the endpoint and only its weight can be less than one. */
"vec2 post_motion_tap(vec3 kernel,int k){"
"return min(vec2(1.0),vec2(float(k)*kernel.y,kernel.x-float(k)+kernel.z));}\n"
"float post_motion_gain(float pixels){return smoothstep(0.75,1.5,pixels);}\n"
/* Recover a little contrast after scene scaling. Work in linear luminance,
 * preserve the RGB ratios and bound the result by the local neighborhood.
 * Native frames without jitter bypass the extra texture samples. */
"vec3 post_spatial_resolve(sampler2D scene,vec2 uv,vec2 extent,vec2 jitter){"
"vec3 center=texture(scene,uv).rgb;vec2 size=vec2(textureSize(scene,0));"
"float reduction=1.0-min(size.x/extent.x,size.y/extent.y);"
"if(reduction<=0.0&&all(equal(jitter,vec2(0))))return center;"
"vec2 texel=1.0/size;vec3 luma=vec3(0.2126,0.7152,0.0722);"
"float c=dot(center,luma);"
"vec3 left=texture(scene,uv-vec2(texel.x,0)).rgb;"
"vec3 right=texture(scene,uv+vec2(texel.x,0)).rgb;"
"vec3 down=texture(scene,uv-vec2(0,texel.y)).rgb;"
"vec3 up=texture(scene,uv+vec2(0,texel.y)).rgb;"
"float a=dot(right,luma),b=dot(left,luma),d=dot(up,luma),e=dot(down,luma);"
"float lo=min(c,min(min(a,b),min(d,e)));"
"float hi=max(c,max(max(a,b),max(d,e)));"
"float strength=0.65*smoothstep(0.0,0.30,reduction);"
/* For a subpixel offset t, linear filtering has variance t*(1-t).
 * Restore the leading contrast loss along each shifted axis without
 * stacking it on top of the existing upscale correction. */
"vec2 t=abs(jitter*size);"
"vec2 extra=max(vec2(0.0),0.5*t*(1.0-t)-0.25*strength);"
"float corrected=c+strength*(c-0.25*(a+b+d+e));"
"float sharpened=clamp(corrected+dot(extra,vec2(2.0*c-a-b,2.0*c-d-e)),lo,hi);"
/* A bright neighbor of a different hue can allow a single channel
 * to overshoot even when luma is bounded. Restrict the common gain
 * to what every nonzero channel can support without changing hue. */
"if(c<=0.00001)return center;"
"float gain=sharpened/c;"
"vec3 bound=gain>1.0?max(max(left,right),max(down,up)):"
"min(min(left,right),min(down,up));"
"vec3 limit=mix(vec3(gain),bound/max(center,vec3(1e-20)),greaterThan(center,vec3(0)));"
"gain=gain>1.0?clamp(min(limit.r,min(limit.g,limit.b)),1.0,gain):"
"clamp(max(limit.r,max(limit.g,limit.b)),gain,1.0);"
"return center*gain;}\n"
/* Perspective depth approaches one with distance. A fixed depth tolerance
 * admits large world-space changes in the distance. Bound the tolerance
 * using reciprocal depth and allow a small precision floor. */
"float post_history_depth_tolerance(float depth){"
"return clamp((1.0-depth)*0.01,0.00003,0.0025);}\n"
/* Perspective depth is affine across a projected triangle. The smaller
 * one-sided difference avoids following a depth jump at a silhouette. */
"float post_depth_slope(float before,float center,float after){"
"float a=center-before,b=after-center;"
"return a*b>0.0?sign(a)*min(abs(a),abs(b)):0.0;}\n"
/* At the frame edge, compare both inward steps. Trusting just the first
 * step would turn a silhouette one texel in from the edge into a slope.
 * Fewer than three texels cannot establish a consistent gradient. */
"float post_edge_slope(sampler2D depths,ivec2 dc,ivec2 inward,float center){"
"return post_depth_slope(center,texelFetch(depths,dc+inward,0).r,"
"texelFetch(depths,dc+2*inward,0).r);}\n"
"vec2 post_depth_plane(sampler2D depths,ivec2 dc,ivec2 ds,float center){"
"vec2 slope=vec2(0.0);"
"if(dc.x>0&&dc.x<ds.x-1)slope.x=post_depth_slope("
"texelFetch(depths,dc-ivec2(1,0),0).r,center,"
"texelFetch(depths,dc+ivec2(1,0),0).r);"
"else if(ds.x>=3)slope.x=dc.x==0?"
"post_edge_slope(depths,dc,ivec2(1,0),center):"
"-post_edge_slope(depths,dc,ivec2(-1,0),center);"
"if(dc.y>0&&dc.y<ds.y-1)slope.y=post_depth_slope("
"texelFetch(depths,dc-ivec2(0,1),0).r,center,"
"texelFetch(depths,dc+ivec2(0,1),0).r);"
"else if(ds.y>=3)slope.y=dc.y==0?"
"post_edge_slope(depths,dc,ivec2(0,1),center):"
"-post_edge_slope(depths,dc,ivec2(0,-1),center);return slope;}\n"
"bool post_depth_matches(float sample_depth,float center,vec2 slope,vec2 offset){"
"float predicted=center+dot(slope,offset);"
"return abs(sample_depth-predicted)<post_history_depth_tolerance("
"max(sample_depth,predicted));}\n"
/* Aperture samples on a sloping surface follow its projected depth plane. */
"const float post_depth_full=0.6,post_depth_cutoff=2.4;\n"
"float post_depth_weight(float sample_depth,float center,vec2 slope,vec2 offset){"
"float predicted=center+dot(slope,offset);"
"float tolerance=post_history_depth_tolerance(max(sample_depth,predicted));"
"return 1.0-smoothstep(tolerance*post_depth_full,tolerance*post_depth_cutoff,abs(sample_depth-predicted));}\n"
/* Opposite and orthogonal pairs balance the aperture in both axes.
 * Precomputed offsets avoid per-fragment trigonometry. */
"vec2 post_bokeh_offset(int i){const vec2 disk[16]=vec2[16]("
"vec2(0.35355339,0.00000000),vec2(-0.35355339,-0.00000000),"
"vec2(-0.00000000,0.35355339),vec2(0.00000000,-0.35355339),"
"vec2(0.56914244,0.74234553),vec2(-0.56914244,-0.74234553),"
"vec2(-0.74234553,0.56914244),vec2(0.74234553,-0.56914244),"
"vec2(-0.45154438,0.41365164),vec2(0.45154438,-0.41365164),"
"vec2(-0.41365164,-0.45154438),vec2(0.41365164,0.45154438),"
"vec2(0.06911610,-0.78754236),vec2(-0.06911610,0.78754236),"
"vec2(0.78754236,0.06911610),vec2(-0.78754236,-0.06911610));"
"return disk[i];}\n"
/* Filtered gathers can follow a continuous lens radius. Nearest-color
 * gathers retain the subpixel grid to make texel ties deterministic. */
"float post_dof_sample_radius(float radius,bool linear_filter){"
"return linear_filter?radius:floor(radius*16.0+0.5)/16.0;}\n"
/* The small disk uses the inner and outer quartets. Fade in the two
 * intervening quartets together so a 1/16-pixel radius change at four
 * pixels cannot replace nearly half the weight on an unoccluded plane. */
"float post_bokeh_fade(float radius){return smoothstep(4.0,5.0,radius); }\n"
"float post_bokeh_weight(int index,float fade){"
"return index<8?1.0:fade;}\n"
