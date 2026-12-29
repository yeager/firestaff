/* Keep the quarter-strength core. The surrounding separable kernel
 * uses weights [6,8,14,19,14,8,6]/75. Its per-axis variance is
 * 8/3, giving the combined filter the old phase-averaged variance of
 * two bloom texels squared. Split the center weight of 19 in half
 * and pair adjacent taps with linear filtering, e.g. 6 + 8 at 17/7.
 * Every center uses the same offsets regardless of mip block or size.
 * Beyond the viewport, zero-extend the bloom image. Clamp-to-edge
 * sampling alone would replicate a bright border texel into the halo. */
"#version 330 core\n"
"out vec4 result;uniform sampler2D bloom_scene;"
"void main(){vec2 size=vec2(textureSize(bloom_scene,0)),px=1.0/size;"
"bool border=any(lessThan(gl_FragCoord.xy,vec2(3.0)))||"
"any(greaterThan(gl_FragCoord.xy,size-3.0));"
"const float pos[4]=float[4](-17.0/7.0,-28.0/47.0,28.0/47.0,17.0/7.0);"
"const float wt[4]=float[4](14.0,23.5,23.5,14.0);"
"vec3 glow=vec3(0);"
"for(int y=0;y<4;++y)for(int x=0;x<4;++x){"
"vec2 sample_pos=gl_FragCoord.xy+vec2(pos[x],pos[y]);"
"vec2 valid=border?clamp(sample_pos+0.5,0.0,1.0)*"
"clamp(size+0.5-sample_pos,0.0,1.0):vec2(1.0);"
"glow+=textureLod(bloom_scene,sample_pos*px,0.0).rgb*(wt[x]*wt[y]*valid.x*valid.y);}"
"vec3 core=texelFetch(bloom_scene,ivec2(gl_FragCoord.xy),0).rgb;"
"result=vec4(core*0.25+glow*(0.75/(75.0*75.0)),1.0);}"
