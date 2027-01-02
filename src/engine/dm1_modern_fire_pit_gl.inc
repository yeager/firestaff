 /* The fire pit of the Black Flames (floor ornament 5 in ReDMCSB DUNVIEW.C
  * F0108): a ring of dressed stones around a shallow hole full of embers. DM1
  * and CSB Modern share this file. Lengths are in squares, also the height.
  * The embers glow steadily, so that a still picture can be kept. */
 "const float pitHole=0.235,pitRim=0.300,pitDeep=0.048;\n"
 /* Parts: 0 outside, 1 the ring, 2 the wall of the hole, 3 the embers. */
 "struct FirePit{int part;float t,open,iron;vec3 n,base,glow;vec2 uv;};\n"
 "vec2 pitRandom(ivec2 p){uvec2 q=uvec2(p+4096)*uvec2(1597334677u,3812015801u);uint h=(q.x^q.y)*1597334677u;h^=h>>15;\n"
 " return vec2(h&65535u,h>>16)/65536.0;}\n"
 /* Lumps of coal: height, light between them and the slope of the nearest. */
 "vec4 pitCoals(vec2 p){ivec2 cell=ivec2(floor(p));float a=9.0,b=9.0,hot=0.0;vec2 way=vec2(0);\n"
 " for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){ivec2 c=cell+ivec2(i,j);vec2 r=pitRandom(c),d=vec2(c)+0.15+0.7*r-p;float e=dot(d,d);\n"
 "  if(e<a){b=a;a=e;way=d;hot=pitRandom(c+71).x;}else b=min(b,e);}\n"
 " float gap=sqrt(b)-sqrt(a);return vec4(way,gap,hot);}\n"
 /* The ray enters the floor at p from the middle of the pit, along d. Pixel is
  * the height of one output pixel on the floor there. */
 "FirePit firePit(vec2 p,vec3 d,float pixel){FirePit r;r.part=0;r.iron=0.0;r.t=0.0;r.open=1.0;r.n=vec3(0,1,0);r.base=vec3(1);r.glow=vec3(0);r.uv=vec2(0);\n"
 " float far=length(p);if(far>=pitRim){\n"
 /* The stones around it catch a little of the glow. */
 "  r.glow=vec3(0.42,0.085,0.012)*pow(1.0-smoothstep(pitRim-0.02,0.5,far),2.0);return r;}\n"
 " vec2 out_=p/max(far,0.0001);float turn=atan(p.y,p.x)/6.2831853;\n"
 " if(far>pitHole){r.part=1;float stones=13.0,at=turn*stones,id=floor(at),joint=(0.5-abs(fract(at)-0.5))*6.2831853*far/stones;\n"
 "  float edge=min(joint,pitRim-far),soft=max(0.004,pixel),gap=smoothstep(0.002,0.002+soft*1.5,edge);\n"
 "  float inner=1.0-smoothstep(0.0,0.016,far-pitHole),outer=1.0-smoothstep(0.0,0.014,pitRim-far);\n"
 "  r.n=normalize(vec3(out_.x*(0.8*outer-0.9*inner),1.0,out_.y*(0.8*outer-0.9*inner)));\n"
 "  r.base=vec3(mix(0.16,1.0,gap)*(0.86+0.28*pitRandom(ivec2(int(id),7)).x));r.open=mix(0.3,1.0,gap);\n"
 "  r.uv=vec2(turn*6.2831853*0.27,far)+0.37*id;\n"
 "  r.glow=vec3(0.50,0.105,0.015)*mix(0.35,1.0,inner);return r;}\n"
 " float a=max(dot(d.xz,d.xz),0.000001),b=dot(p,d.xz),wall=(-b+sqrt(max(b*b+a*(pitHole*pitHole-far*far),0.0)))/a,bed=pitDeep/max(-d.y,0.0001);\n"
 " if(wall<bed){r.part=2;r.t=wall;vec2 q=p+d.xz*wall;float deep=clamp(-d.y*wall/pitDeep,0.0,1.0);r.n=-vec3(q.x,0,q.y)/pitHole;\n"
 "  r.uv=vec2(atan(q.y,q.x)*pitHole,-d.y*wall);r.base=vec3(mix(0.55,0.10,deep));r.open=1.0-0.6*deep;\n"
 "  r.glow=mix(vec3(0.9,0.20,0.03),vec3(3.2,0.60,0.07),deep*deep);return r;}\n"
 " r.part=3;r.t=bed;vec2 q=p+d.xz*bed;float wide=pixel*19.0,sharp=1.0-smoothstep(0.5,1.6,wide);\n"
 " vec2 w=q*19.0;w+=0.30*sin(w.yx*2.1+vec2(0.4,2.0))+0.10*sin(w.yx*6.7+vec2(1.0,4.0));vec4 big=pitCoals(w);vec4 fine=pitCoals(q*52.0+17.0);\n"
 /* Hotter in patches and cooler along the wall. */
 " float patch_=0.5+0.5*sin(q.x*31.0+2.1*sin(q.y*23.0))*sin(q.y*27.0+1.7*sin(q.x*19.0+1.0)),cool=smoothstep(0.55,1.0,length(q)/pitHole);\n"
 " float crack=1.0-smoothstep(0.02,mix(0.14,0.36,patch_),big.z),under=1.0-smoothstep(0.0,0.75,big.z),seam=1.0-smoothstep(0.02,0.30,fine.z);\n"
 " float heat=mix(0.20,crack*mix(0.06,0.95,patch_*patch_)+(1.0-crack)*(0.55*smoothstep(0.66,1.0,big.w)*(0.4+0.6*seam)+0.16*under*patch_),sharp)*(1.0-0.6*cool);\n"
 " r.n=normalize(vec3(-big.x*1.5*sharp,1.0,-big.y*1.5*sharp));\n"
 /* Black coal, some lumps with a skin of gray ash. */
 " r.base=mix(vec3(0.014,0.012,0.011),vec3(0.13,0.115,0.10),sharp*(1.0-crack)*(1.0-smoothstep(0.10,0.45,big.w))*mix(1.0,0.5,seam));\n"
 " r.open=0.55+0.45*(1.0-crack);r.uv=q;\n"
 " r.glow=vec3(0.40,0.016,0.002)*smoothstep(0.04,0.42,heat)+vec3(0.26,0.145,0.010)*smoothstep(0.34,0.95,heat)+vec3(0.05,0.12,0.03)*smoothstep(0.72,1.0,heat);\n"
 " return r;}\n"
