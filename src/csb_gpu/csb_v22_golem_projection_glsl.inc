/* Reconstruct a magnified tile with paired cubic B-spline taps.
 * The 1.5-texel inset keeps every tap inside the selected face. */
"vec4 golem_cubic(sampler2D atlas,vec2 tc){"
"vec2 size=vec2(576,384),p=tc*size-0.5;"
"vec2 base=floor(p),f=fract(p),f2=f*f,f3=f2*f;"
"vec2 a=1.0-f,w0=a*a*a/6.0,w3=f3/6.0;"
"vec2 wl=w0+(3.0*f3-6.0*f2+4.0)/6.0,wr=1.0-wl;"
"vec2 l=(base+0.5-w0/wl)/size,r=(base+1.5+w3/wr)/size;"
"vec4 low=mix(textureLod(atlas,l,0.0),textureLod(atlas,vec2(r.x,l.y),0.0),wr.x);"
"vec4 high=mix(textureLod(atlas,vec2(l.x,r.y),0.0),textureLod(atlas,r,0.0),wr.x);"
"return mix(low,high,wr.y);}"
/* A smooth height field in the unposed body. Hash the four corners
 * of each z slice together. The analytic gradient keeps the surface
 * continuous across atlas edges without screen-space derivatives of
 * quantized normals. */
"vec4 golem_heights(uint base){"
"uvec4 h=base+uvec4(0u,1u,4099u,4100u);"
"h^=h>>16u;h*=0x7feb352du;h^=h>>15u;h*=0x846ca68bu;h^=h>>16u;"
"return vec4(h>>8u)*(1.0/16777216.0);}"
"vec4 golem_grain(vec3 q){"
"uvec3 i=uvec3(ivec3(floor(q)));"
"uint base=i.x+4099u*i.y+16785407u*i.z;"
"vec4 a=golem_heights(base),b=golem_heights(base+16785407u);"
"vec3 f=fract(q),w=f*f*(3.0-2.0*f);"
"vec4 h=mix(a,b,w.z);"
"vec2 dz=mix(b.xz-a.xz,b.yw-a.yw,w.x);"
"vec3 slope=6.0*f*(1.0-f)*vec3(mix(h.y-h.x,h.w-h.z,w.y),"
"mix(h.z-h.x,h.w-h.y,w.x),mix(dz.x,dz.y,w.y));"
"vec2 row=mix(h.xz,h.yw,w.x);"
"return vec4(slope,mix(row.x,row.y,w.y)-0.5);}"
/* ReDMCSB DUNVIEW.C G0219:1636 and F0115:5319-5334 select the C09
 * pose. Each of the six Tripo projections uses a 192-square tile. The atlas
 * layout, UV inset and tangent frames match csb_v22_tripo_golem_build
 * and tools/csb_models/bake_tripo_golem_normal_frames.py. Select the
 * sign per axis but use derivatives of the continuous coordinates. */
"void golem_sample(vec2 p,vec2 origin,float weight,vec3 n,vec3 tangent,float handed,"
"out vec3 color,out vec3 normal,out float rough){"
"vec2 tc=(origin*192.0+1.5+189.0*clamp(p,0.0,1.0))/vec2(576,384);"
"vec2 px=dFdx(p)*189.0,py=dFdy(p)*189.0;"
"vec2 dx=px/vec2(576,384),dy=py/vec2(576,384);"
"color=textureGrad(albedo_atlas,tc,dx,dy).rgb;"
"vec4 d=textureGrad(detail_atlas,tc,dx,dy);"
/* Only reconstruct magnified albedo with appreciable projection weight.
 * Retain some bilinear contrast around the brow and fingers. */
"float amount=0.70*smoothstep(0.005,0.05,weight)*"
"(1.0-smoothstep(0.35,0.85,max(length(px),length(py))));"
"if(amount>0.0)color=mix(color,golem_cubic(albedo_atlas,tc).rgb,amount);"
"vec3 t=tangent/max(length(tangent),1e-6);"
"normal=mat3(t,cross(n,t)*handed,n)*(d.rgb*2.0-1.0);rough=d.a;}"
"void golem_project(vec3 pos,vec3 normal,vec3 yza,out vec3 color,out vec3 mapped,"
"out float rough,out float normal_length){"
"vec3 p=rock_local(pos-vec3(rock_origin.x,0.0,rock_origin.y));"
"vec3 n=normalize(rock_local(normal));"
"float c=cos(yza.z),s=sin(yza.z);mat2 lean=mat2(c,s,-s,c);"
/* G610 and G612 supply rest YZ. Only the attack leans the torso. */
"if(rock_surface==3||rock_basis.x==0.0)p.yz=yza.xy;"
"if(rock_surface==3)n.yz=transpose(lean)*n.yz;"
"vec3 w=n*n;w*=w;w/=dot(w,vec3(1.0));"
"vec3 q=(p+vec3(0.31,0.01,0.17))/vec3(0.58,0.92,0.34);"
"vec3 cx,cy,cz,nx,ny,nz;float rx,ry,rz;"
"golem_sample(q.zy,n.x<0.0?vec2(1,0):vec2(0,0),w.x,n,"
"vec3(-n.z,0,n.x)*sign(n.x),-sign(n.x),cx,nx,rx);"
"golem_sample(q.xz,n.y<0.0?vec2(0,1):vec2(2,0),w.y,n,"
"vec3(n.y,-n.x,0)*sign(n.y),-sign(n.y),cy,ny,ry);"
"golem_sample(q.xy,n.z<0.0?vec2(2,1):vec2(1,1),w.z,n,"
"vec3(n.z,0,-n.x)*sign(n.z),sign(n.z),cz,nz,rz);"
"color=cx*w.x+cy*w.y+cz*w.z;rough=rx*w.x+ry*w.y+rz*w.z;"
"vec3 blended=nx*w.x+ny*w.y+nz*w.z;"
"normal_length=filtered_normal_length(blended*0.5+0.5);"
"float extent=max(length(dFdx(p)),length(dFdy(p)));"
/* Rotate successive scales away from the three atlas axes. */
"const mat3 basis=mat3(2,-2,1,1,2,2,-2,-1,2)/3.0;"
/* Combine two scales of stone with finer mineral inclusions. The
 * gradient supplies a shallow change of slope across each vein. */
"float close=1.0-smoothstep(0.0012,0.0030,extent);"
"if(close>0.0){"
"vec4 a=golem_grain(p*14.0+vec3(3.2,0.6,6.8));"
"vec4 b=golem_grain(basis*p*73.0);"
"float amount=1.0-smoothstep(0.30,0.65,extent*407.0);"
"vec4 fine=vec4(0.0);"
"if(amount>0.0)fine=amount*golem_grain(transpose(basis)*p*407.0);"
"float v=a.w+0.32*b.w+0.070*fine.w;"
"float band=1.0-smoothstep(0.0,0.05,abs(v));"
"float vein=band*smoothstep(-0.2,0.25,b.w);"
"vec3 mid=transpose(basis)*b.xyz;"
"vec3 g=0.60*a.xyz+mid;"
"vec3 slope=basis*fine.xyz*0.15+mid*0.12+"
"vein*0.2*clamp(v*50.0,-1.0,1.0)*g;"
"blended-=close*(slope-n*dot(n,slope));"
/* A single bounded gain keeps the source palette's chromaticity. */
"float gain=1.0+close*(0.21*b.w+0.13*a.w+0.15*fine.w-0.26*vein);"
"color*=min(gain,1.0/max(1e-6,max(max(color.r,color.g),color.b)));}"
"blended.yz=lean*blended.yz;"
"mapped=rock_world(normalize(blended));}"
