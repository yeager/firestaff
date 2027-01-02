 /* What is set into the floor of a square (floor ornaments of ReDMCSB
  * DUNVIEW.C F0108): 1 a square pressure plate (ornament 1), 2 a round one (4),
  * 3 a tiny one (7), 4 a fire pit (5), 5 a square grate (0) and 6 a round
  * grate (3). DM1 and CSB Modern share this file. Lengths are in squares. */
#include "dm1_modern_fire_pit_gl.inc"
 /* Distance to the rim, negative inside, and the way to it. */
 "float setEdge(int kind,vec2 p,out vec2 way){\n"
 " if(kind==1||kind==5){vec2 q=abs(p)-(0.205);way=q.x>q.y?vec2(sign(p.x),0):vec2(0,sign(p.y));\n"
 "  return max(q.x,q.y)+length(max(q+0.012,0.0))-max(max(q.x,q.y)+0.012,0.0);}\n"
 " float far=length(p);way=p/max(far,0.0001);return far-(kind==2?0.122:kind==3?0.036:0.215);}\n"
 /* Iron at this spot of a grate: a frame and four bars each way. */
 "float setBars(int kind,vec2 p,float soft,out vec2 lean){vec2 way;float edge=setEdge(kind,p,way)+0.034;\n"
 " const float pitch=0.082;vec2 q=abs(fract(p/pitch)-0.5)*pitch,side=sign(fract(p/pitch)-0.5);\n"
 " float a=0.014-q.x,b=0.011-q.y,most=max(edge,max(a,b));\n"
 " lean=most==edge?-way:most==a?vec2(side.x,0):vec2(0,side.y);lean*=1.0-smoothstep(0.0,0.008,most);\n"
 " return smoothstep(-soft,soft,most);}\n"
 "float setTufts(vec2 p){ivec2 c=ivec2(floor(p));vec2 f=p-vec2(c);f=f*f*(3.0-2.0*f);\n"
 " return mix(mix(pitRandom(c).x,pitRandom(c+ivec2(1,0)).x,f.x),mix(pitRandom(c+ivec2(0,1)).x,pitRandom(c+1).x,f.x),f.y);}\n"
 "FirePit floorSet(int kind,vec2 p,vec3 d,float pixel){if(kind==4)return firePit(p,d,pixel);\n"
 " FirePit r;r.part=0;r.t=0.0;r.open=1.0;r.n=vec3(0,1,0);r.base=vec3(1);r.glow=vec3(0);r.uv=p+0.31;r.iron=0.0;\n"
 " vec2 way;float edge=setEdge(kind,p,way),gap=kind==3?0.006:0.011,soft=max(0.003,0.7*pixel);\n"
 /* Moss in the joint of the square grate, as in its graphic. */
 " if(edge>=gap){if(kind!=5||edge>0.055)return r;\n"
 "  float tuft=0.6*setTufts(p*26.0)+0.4*setTufts(p*71.0),wide=setTufts(p*9.0+3.7),top=tuft+0.9*wide-0.72-9.0*(edge-gap);\n"
 "  if(top<0.0)return r;r.part=1;top=min(top*3.0,1.0);\n"
 "  r.n=normalize(vec3(setTufts(p*60.0)-0.5,0.9,setTufts(p*60.0+9.0)-0.5));r.base=mix(vec3(0.30,0.42,0.05),vec3(0.66,0.88,0.15),top);r.open=0.5+0.5*top;return r;}\n"
 " r.part=1;\n"
 /* The joint around it. */
 " float joint=smoothstep(-soft,soft,edge);\n"
 " if(kind<4){float round_=smoothstep(kind==3?-0.010:-0.022,0.0,edge);\n"
 "  r.n=normalize(vec3(way.x*0.9*round_,1.0,way.y*0.9*round_));r.base=vec3(mix(1.35,0.10,joint));r.open=mix(1.0,0.35,joint);return r;}\n"
 " vec2 lean;float bars=setBars(kind,p,max(0.002,0.5*pixel),lean);\n"
 " if(bars<0.5&&pixel<0.03){\n"
 /* Look down between the bars, at their sides. */
 "  for(int i=1;i<=6;i++){float fall=0.006*float(i);vec2 q=p+d.xz*fall/max(-d.y,0.02),l;\n"
 "   if(setBars(kind,q,0.001,l)>0.5){bars=mix(0.16,0.02,float(i)/6.0);lean=-normalize(d.xz+0.0001)*0.5;break;}}}\n"
 " bars*=1.0-joint;r.iron=bars;r.n=normalize(vec3(lean.x,1.0,lean.y));\n"
 " r.base=mix(vec3(0.004,0.0035,0.003),vec3(0.66,0.38,0.235),bars);r.open=mix(0.3,1.0,bars);return r;}\n"
