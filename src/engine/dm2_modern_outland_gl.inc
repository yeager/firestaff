/* DM2 Modern: the green gate at the end of the void (10/60, map 38), drawn by
 * functions. Behind its rim of lightning lie crags under a night sky. They
 * stand at their own distances, so they shift as the party walks past.
 *
 * p is the place in the opening, with half the width of the opening as the unit
 * and y downwards. o is where the opening stands from the middle of the view. */
#define DM2_OUTLAND_GLSL \
    /* One star in some of the cells: a point with four rays. */ \
    "float starlit(vec2 d,float size,float share){vec2 i=floor(d/size),f=d/size-i;float n=pick(i);if(n>share)return 0.0;\n" \
    " f-=0.3+0.4*vec2(pick(i+7.3),pick(i+19.1));float big=n/share,t=0.75+0.25*sin(seconds*(1.0+2.0*big)+40.0*big);\n" \
    " vec2 a=abs(f);float s=exp(-900.0*dot(f,f)/(0.3+big));\n" \
    " if(big>0.6)s+=0.8*(big-0.6)*2.5*(exp(-60.0*a.x-9.0*a.y)+exp(-60.0*a.y-9.0*a.x))*smoothstep(0.28,0.10,max(a.x,a.y));\n" \
    " return s*t*(0.35+0.65*big);}\n" \
    /* A place in a layer that lies deep squares behind the gate. */ \
    "vec2 behind(vec2 p,vec2 o,float w,float deep){return ((p+o)*(1.0+deep/w)-o)/(1.0+deep/1.7);}\n" \
    /* Rock whose crest runs at top. It goes behind what front covers already. */ \
    "vec4 crag(vec4 front,vec2 q,float top,float lean,float seed,float far_,float px){\n" \
    " if(front.a>0.996||q.y<top-0.12)return front;\n" \
    " float rough=billow(q*vec2(5.0,3.0)+seed)-0.5,fine=billow(q*17.0+seed)-0.5;top+=0.16*rough+0.05*fine;\n" \
    " float a=smoothstep(-px,px,q.y-top);if(a<=0.0)return front;\n" \
    " vec2 s=vec2(q.x+lean*q.y,q.y-lean*q.x);s=s*vec2(3.4,1.7)+0.5*vec2(rough,fine)+seed;float here=heaps(s),there=heaps(s+vec2(-0.045,-0.035)),wide=billow(s*0.9+5.0)-billow(s*0.9+vec2(4.75,4.8));\n" \
    " float l=0.36+2.6*(here-there)+1.5*wide+0.45*(here-0.55)+0.7*fine+0.30*smoothstep(0.16,0.0,q.y-top);\n" \
    " l=clamp(l,0.03,1.0)*(0.45+0.55*smoothstep(0.85,0.1,q.y));\n" \
    " float moss=smoothstep(0.50,0.68,billow(q*9.0+seed+33.0))*smoothstep(0.1,0.5,l);\n" \
    " vec3 c=mix(vec3(0.030,0.022,0.018),mix(vec3(0.46,0.37,0.24),vec3(0.17,0.36,0.13),0.50*moss),l);\n" \
    " return front+(1.0-front.a)*a*vec4(mix(c,vec3(0.01,0.03,0.16),far_),1.0);}\n" \
    "vec3 crags(vec2 p,vec2 o,float w,float px){vec2 d=(p+o)*place.z*0.272/lens.x;vec4 c=vec4(0);\n" \
    " vec2 q=behind(p,o,w,0.35);c=crag(c,q,-0.30+1.05*(q.x+0.95)+0.12*sin(7.0*q.x),-0.55,53.0,0.0,px);\n" \
    " q=behind(p,o,w,0.5);float u=q.x-0.47+0.09*abs(sin(4.6*q.y+1.2))+0.28*smoothstep(0.05,0.75,q.y);\n" \
    " c=crag(c,q,q.y-min(q.y+0.56-0.9*(q.x-0.74)*(q.x-0.74),1.3*u),0.45,37.0,0.0,px);\n" \
    " q=behind(p,o,w,1.4);c=crag(c,q,-0.20+2.3*abs(q.x-0.30)-0.25*abs(q.x-0.36),0.35,23.0,0.22,px);\n" \
    " q=behind(p,o,w,3.0);c=crag(c,q,0.34+2.6*(q.x+0.06)*(q.x+0.06),0.0,11.0,0.55,px);if(c.a>0.996)return c.rgb;\n" \
    " float up=clamp(0.55-(p.y+o.y)*place.z*0.272/lens.x*2.2,0.0,1.0);\n" \
    " vec3 sky=mix(vec3(0.010,0.016,0.19),vec3(0.002,0.003,0.03),smoothstep(0.35,1.0,up));\n" \
    " sky+=vec3(0.01,0.05,0.55)*smoothstep(0.50,0.72,billow(vec2(d.x*3.0+0.01*seconds,d.y*26.0)+4.0))*smoothstep(0.95,0.45,up);\n" \
    " sky+=vec3(0.70,0.88,1.0)*min(1.0,starlit(d,0.055,0.5)+starlit(d+3.0,0.019,0.45)*0.6);return c.rgb+(1.0-c.a)*sky;}\n" \
    "vec4 outland(){vec2 mid=place.xy+place.zw*vec2(0.52,0.485),at=place.xy+uv*place.zw;float half_=0.272*place.z;\n" \
    " vec2 p=(at-mid)/half_,o=(mid-lens.yz)/half_,e=vec2(p.x,p.y/0.74);float r=length(e);vec2 way=e/max(r,0.001);\n" \
    /* The rim wavers, and sends out arms that bend as they go. */ \
    " float slow=0.22*seconds,edge=0.98+0.34*(smoke(way*1.7+vec2(slow,-slow)*0.5+5.0)-0.5)+0.10*(smoke(way*6.0-slow)-0.5);\n" \
    " vec2 s=vec2(way.x*cos(0.5*(r-1.0))-way.y*sin(0.5*(r-1.0)),way.x*sin(0.5*(r-1.0))+way.y*cos(0.5*(r-1.0)));\n" \
    " float core=0.0,glow=0.0,d=r-edge,px=1.2*fwidth(p.y);if(d>0.85)return vec4(0);\n" \
    " if(d>-0.07)for(int i=0;i<3;i++){float k=float(i);vec2 v=s*(2.3+1.1*k)*(1.0+0.9*d)+vec2(4.2*d-slow,-3.4*d+slow)+13.0*k;v+=0.55*vec2(smoke(v*1.3+slow),smoke(v*1.3+31.0-slow));\n" \
    "  float n=abs(smoke(v)-0.49),reach=smoothstep(-0.07,0.02,d)*smoothstep(0.58-0.10*k,0.04,d+0.5*(smoke(way*2.6+17.0*k+slow)-0.45));\n" \
    "  core=max(core,reach*smoothstep(0.036+(1.0+0.4*k)*px,0.004,n));glow+=reach*exp(-n*22.0);}\n" \
    " float band=exp(-pow((d-0.02)/0.040,2.0));core=max(core,0.8*smoothstep(0.45,1.0,band*(0.55+0.9*smoke(way*6.0+vec2(seconds*0.5,2.0)))));\n" \
    " glow=glow*0.45+0.75*band+0.30*exp(-9.0*max(d,0.0))*smoothstep(-0.1,0.0,d);glow*=smoothstep(0.62,0.35,d);\n" \
    " float pulse=0.85+0.15*sin(seconds*2.3+5.0*way.x);\n" \
    " vec3 c=mix(vec3(0.02,0.16,0.50),vec3(0.05,0.72,0.30),smoothstep(0.25,0.95,glow));c=mix(c,vec3(0.74,1.0,0.55),core*pulse);\n" \
    " float a=clamp(max(core,glow*0.9),0.0,1.0);\n" \
    " float motes=starlit(p+vec2(0.0,0.03*seconds),0.17,0.42)*smoothstep(0.05,0.15,d)*smoothstep(0.72,0.40,d);\n" \
    " c=mix(c,vec3(0.45,0.85,1.0),clamp(motes*(1.0-a),0.0,1.0));a=max(a,min(motes,1.0));\n" \
    " float open=smoothstep(0.02,-0.02,d);if(open>0.0){vec3 land=crags(p,o,max(vStands.z+eye,0.35),px);\n" \
    "  land+=vec3(0.02,0.20,0.12)*exp(9.0*min(d,0.0));c=mix(c*a,mix(land,c,a),open);a=mix(a,1.0,open);if(a>0.0&&open<1.0)c/=mix(a,1.0,open);}\n" \
    /* All of it is blue in the editions with sixteen colors. */ \
    " if(old>0.0){float l=dot(c,vec3(0.35,0.45,0.20));c=mix(vec3(0.02,0.05,1.0)*min(1.0,2.1*pow(l,0.65)),vec3(1),smoothstep(0.55,1.0,min(c.r,c.b)));}\n" \
    " return vec4(c,a);}\n"
