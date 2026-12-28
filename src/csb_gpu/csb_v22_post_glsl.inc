/* Scale display-space limits with vertical resolution. Horizontal resolution
 * may grow independently on ultrawide displays. Keep small render targets
 * within the existing minimum budgets. */
"float post_pixel_scale(float height){return max(1.0,height/1080.0);}\n"
"float post_dof_limit(float height){return 24.0*post_pixel_scale(height);}\n"
"vec2 post_blur_velocity(vec2 velocity,vec2 extent){"
"vec2 pixels=velocity*extent;float magnitude=length(pixels);"
"float limit=8.0*post_pixel_scale(extent.y);"
"return velocity*min(1.0,limit/max(magnitude,1e-6));}\n"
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
"vec2 post_depth_plane(sampler2D depths,ivec2 dc,ivec2 ds,float center){"
"vec2 slope=vec2(0.0);"
"if(dc.x>0&&dc.x<ds.x-1)slope.x=post_depth_slope("
"texelFetch(depths,dc-ivec2(1,0),0).r,center,"
"texelFetch(depths,dc+ivec2(1,0),0).r);"
"else if(ds.x>1)slope.x=dc.x==0?"
"texelFetch(depths,dc+ivec2(1,0),0).r-center:"
"center-texelFetch(depths,dc-ivec2(1,0),0).r;"
"if(dc.y>0&&dc.y<ds.y-1)slope.y=post_depth_slope("
"texelFetch(depths,dc-ivec2(0,1),0).r,center,"
"texelFetch(depths,dc+ivec2(0,1),0).r);"
"else if(ds.y>1)slope.y=dc.y==0?"
"texelFetch(depths,dc+ivec2(0,1),0).r-center:"
"center-texelFetch(depths,dc-ivec2(0,1),0).r;return slope;}\n"
"bool post_depth_matches(float sample_depth,float center,vec2 slope,vec2 offset){"
"float predicted=center+dot(slope,offset);"
"return abs(sample_depth-predicted)<post_history_depth_tolerance("
"max(sample_depth,predicted));}\n"
/* Aperture samples on a sloping surface follow its projected depth plane. */
"float post_depth_weight(float sample_depth,float center,vec2 slope,vec2 offset){"
"float predicted=center+dot(slope,offset);"
"float tolerance=post_history_depth_tolerance(max(sample_depth,predicted));"
"return 1.0-smoothstep(tolerance*0.6,tolerance*2.4,abs(sample_depth-predicted));}\n"
/* Opposite and orthogonal pairs balance the aperture in both axes.
 * Precomputed offsets avoid per-fragment trigonometry. */
"vec2 post_bokeh_offset(int i){const vec2 disk[16]=vec2[16]("
"vec2(0.35355339,0.00000000),vec2(-0.35355339,-0.00000000),"
"vec2(-0.00000000,0.35355339),vec2(0.00000000,-0.35355339),"
"vec2(-0.45154438,0.41365164),vec2(0.45154438,-0.41365164),"
"vec2(-0.41365164,-0.45154438),vec2(0.41365164,0.45154438),"
"vec2(0.06911610,-0.78754236),vec2(-0.06911610,0.78754236),"
"vec2(0.78754236,0.06911610),vec2(-0.78754236,-0.06911610),"
"vec2(0.56914244,0.74234553),vec2(-0.56914244,-0.74234553),"
"vec2(-0.74234553,0.56914244),vec2(0.74234553,-0.56914244));"
"return disk[i];}\n"
