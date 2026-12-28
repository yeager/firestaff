/* Threshold individual scene texels before averaging. A filtered read
 * across a dark neighbour can erase a narrow highlight such as a G630
 * spark (ReDMCSB DUNVIEW.C G0219:1641, F0115:5330-5345). */
"#version 330 core\n"
"out vec4 result;uniform sampler2D hdr_scene;"
"vec3 highlight(ivec2 p){"
"vec3 c=texelFetch(hdr_scene,p,0).rgb;"
"float l=dot(c,vec3(0.2126,0.7152,0.0722));"
/* A quadratic knee joins zero and the linear excess with matching
 * slopes. This keeps small moving highlights from crossing a hard
 * derivative at the bloom threshold. */
"float knee=clamp(l-0.8,0.0,0.4);"
"float excess=max(l-1.0,knee*knee/0.8);"
"return c*excess/max(l,0.0001);}"
"void main(){ivec2 size=textureSize(hdr_scene,0),grid=(size+3)/4;"
"ivec2 cell=ivec2(gl_FragCoord.xy);vec3 glow=vec3(0);"
"if(all(equal(grid*4,size))){"
"for(int y=0;y<4;y++)for(int x=0;x<4;x++)"
"glow+=highlight(cell*4+ivec2(x,y));"
"result=vec4(glow/16.0,1.0);return;}"
/* A rounded-up quarter-size footprint can span up to five texels on
 * each axis. Express the boundaries in integer fractions of a texel,
 * so neighbouring regions partition the scene exactly, including edges. */
"ivec2 lo=cell*size,first=lo/grid;"
"ivec2 start=lo-first*grid,end=start+size;"
"for(int y=0;y<5;y++){if(y==4&&grid.y*4==size.y)break;"
"int dy=max(0,min(end.y,(y+1)*grid.y)-max(start.y,y*grid.y));"
"for(int x=0;x<5;x++){if(x==4&&grid.x*4==size.x)break;"
"int dx=max(0,min(end.x,(x+1)*grid.x)-max(start.x,x*grid.x));"
"glow+=highlight(min(first+ivec2(x,y),size-1))*float(dx*dy);}}"
"result=vec4(glow/float(size.x*size.y),1.0);}"
