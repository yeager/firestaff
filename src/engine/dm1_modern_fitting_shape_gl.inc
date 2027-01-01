/* The outlines of the modelled wall fittings (dm1_modern_fittings.h) as two
 * or three rounded boxes, for their shadow. DM1 and CSB Modern share them.
 * Lengths are in heights of the graphic. */
 "float fittingBox(vec2 p,vec2 size,float corner){vec2 q=abs(p)-size+corner;\n"
 " return length(max(q,vec2(0)))+min(max(q.x,q.y),0.0)-corner;}\n"
 "float fittingShape(int kind,vec2 p){\n"
 " if(kind==1)return min(fittingBox(p-vec2(0,0.25),vec2(0.34,0.28),0.27),abs(fittingBox(p+vec2(0,0.18),vec2(0.34),0.34))-0.05);\n"
 " if(kind==2)return fittingBox(p,vec2(0.46-0.10*clamp(-p.y,0.0,0.7),0.72),0.40);\n"
 " if(kind==3)return fittingBox(p,vec2(0.50,0.53),0.34);\n"
 " if(kind==4)return min(fittingBox(p-vec2(0,0.58),vec2(1.30,0.22),0.03),min(fittingBox(vec2(abs(p.x)-0.86,p.y+0.05),vec2(0.07,0.55),0.07),fittingBox(vec2(abs(p.x)-0.95,p.y+0.58),vec2(0.33,0.20),0.10)));\n"
 " if(kind==5)return fittingBox(p,vec2(0.58,0.57),0.25);\n"
 " if(kind>=7&&kind<=8)return fittingBox(p,vec2(0.20,0.53),0.03);\n"
 " return min(fittingBox(p-vec2(0,0.02),vec2(0.13-0.06*abs(p.y),0.60),0.05),fittingBox(p+vec2(0,0.05),vec2(0.12,0.20),0.04));}\n"
