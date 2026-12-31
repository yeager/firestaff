 /* Four kinds of stone share one array: wall, floor, ceiling and plain
  * rock for close-ups. Even layers hold pigment and height, odd layers hold
  * slopes, roughness and occlusion. */
 /* Depth of the carved relief and side of one tile, in map cells. The
  * includer declares the stoneMaps array. DM1 and CSB Modern share this. */
 "const float stoneDepth=0.0625,stoneTile=1.5;\n"
 /* The relief needs many height samples. One level between the two axes of
  * the footprint avoids an anisotropic lookup for each of them. A whole
  * level reads one level per sample instead of two. */
 "float stoneLevel(vec2 gx,vec2 gy){float size=float(textureSize(stoneMaps,0).x);\n"
 " return max(floor(0.5+0.25*log2(max(dot(gx,gx),1e-12)*max(dot(gy,gy),1e-12))+log2(size)),0.0);}\n"
 "float stoneHeight(vec2 uv,float layer,float level){return textureLod(stoneMaps,vec3(uv,layer),level).a;}\n"
 /* Walk the view ray down into the relief. `into` is the UV travelled
  * from the highest to the lowest point. */
 "vec2 stoneTrace(vec2 uv,vec2 into,float layer,float level,out float reached){\n"
 /* Samples follow the length of the path in texels of the chosen level.
  * Distant stone and walls seen straight on need few of them. */
 " float span=length(into)*float(textureSize(stoneMaps,0).x)*exp2(-level);\n"
 " if(span<0.5){reached=stoneHeight(uv,layer,level);return uv+into*(1.0-reached);}\n"
 " int steps=int(clamp(ceil(span*0.6),3.0,10.0));\n"
 " float previousGap=0.0,previous=0.0;reached=1.0;\n"
 " for(int i=0;i<=steps;i++){float d=float(i)/float(steps);\n"
 "  float gap=d-(1.0-stoneHeight(uv+into*d,layer,level));\n"
 "  if(gap>=0.0){float low=previous,high=d,under=previousGap,over=gap;\n"
 /* Long steps find the interval. Two secant steps find the depth. */
 "   for(int k=0;k<2&&i>0;k++){d=mix(low,high,clamp(-under/(over-under+0.00001),0.0,1.0));\n"
 "    gap=d-(1.0-stoneHeight(uv+into*d,layer,level));if(gap<0.0){low=d;under=gap;}else{high=d;over=gap;}}\n"
 "   if(i>0)d=mix(low,high,clamp(-under/(over-under+0.00001),0.0,1.0));\n"
 "   reached=1.0-d;return uv+into*d;}\n"
 "  previousGap=gap;previous=d;}\n"
 " reached=0.0;return uv+into;}\n"
 /* Soft shadow inside the relief along the direction of the lamp. */
 "float stoneShadow(vec2 uv,float height,vec3 light,float layer,float level){\n"
 " float rise=max(light.z,0.08),lit=1.0;vec2 across=light.xy*(stoneDepth/stoneTile/rise);\n"
 /* Nothing stands more than the smallest shadow above this point. */
 " float reach=1.0-height;if(reach<=0.02)return 1.0;\n"
 " if(length(across)*reach>0.09)across*=0.09/(length(across)*reach);\n"
 " float span=length(across)*reach*float(textureSize(stoneMaps,0).x)*exp2(-level);\n"
 " int steps=int(clamp(ceil(span*0.6),2.0,6.0));\n"
 " for(int i=1;i<=steps&&lit>0.0;i++){float along=float(i)/float(steps),d=reach*along;\n"
 "  float block=stoneHeight(uv+across*d,layer,level)-(height+d);\n"
 "  lit=min(lit,1.0-smoothstep(0.02,0.16,block*(1.4-along)));}\n"
 " return lit;}\n"
