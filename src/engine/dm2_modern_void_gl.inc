/* DM2 Modern: the last level (map 38) has no ground but glowing blue clouds.
 * DM2 draws them as FLOOR_GFX 40, four pictures for each place, with fields
 * 0x0a to 0x30. Here they are one plane of heaps that boil, anchored in the
 * map, with dust that hangs from the edges of the squares. */
static const char s_voidVertex[] =
    "#version 330 core\n"
    "uniform vec4 lens,frame;uniform float eye,ground;\n"
    DM2_CAMERA_GLSL
    "out vec3 vAt;\n"
    "void main(){vec2 c=vec2(gl_VertexID&1,gl_VertexID>>1);\n"
    " vAt=vec3(mix(-11.0,11.0,c.x),ground,mix(-3.5,7.5,c.y));vec3 p=seen_from(vAt);float z=p.z+eye;\n"
    " gl_Position=vec4((lens.x*p.x+(lens.y-frame.x)*z)/frame.z,\n"
    "  (lens.x*p.y-(lens.z-frame.y)*z)/frame.w,z-2.0*lens.w,z);}\n";

static const char s_voidFragment[] =
    "#version 330 core\n"
    "in vec3 vAt;out vec4 color;\n"
    "uniform float eye,ground,seconds,frameTall;uniform vec4 axes;uniform vec2 party;uniform int land[8];\n"
    DM2_CAMERA_GLSL
    "float pick(vec2 p){p=fract(p*vec2(0.1031,0.1030));p+=dot(p,p.yx+33.33);return fract((p.x+p.y)*p.x);}\n"
    "float cloud(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.0-2.0*f);\n"
    " return mix(mix(pick(i),pick(i+vec2(1,0)),f.x),mix(pick(i+vec2(0,1)),pick(i+vec2(1,1)),f.x),f.y);}\n"
    "vec2 chart(vec2 p){return party+axes.xy*p.x+axes.zw*p.y;}\n"
    "bool lies(ivec2 c){c+=ivec2(10,2);return c.x>=0&&c.x<21&&c.y>=0&&c.y<8&&(land[c.y]>>c.x&1)!=0;}\n"
    /* 1 well within the clouds, 0 out in the void. Their edge is ragged. */
    "float cover(vec2 p){ivec2 near_=ivec2(floor(p+0.5));vec2 mid=abs(p-vec2(near_));\n"
    /* The noise moves it by less than 0.115, so most places are decided here. */
    " if(max(mid.x,mid.y)<0.285)return lies(near_)?1.0:0.0;\n"
    " if(!lies(ivec2(floor(p+0.38)))&&!lies(ivec2(floor(p+0.62)))&&!lies(ivec2(floor(p+vec2(0.38,0.62))))&&!lies(ivec2(floor(p+vec2(0.62,0.38)))))return 0.0;\n"
    " vec2 w=chart(p);vec2 q=p+0.16*(vec2(cloud(w*3.1+0.10*seconds),cloud(w*3.1+37.0-0.08*seconds))-0.5)\n"
    "  +0.07*(vec2(cloud(w*9.0+3.0),cloud(w*9.0+19.0))-0.5);\n"
    " ivec2 c=ivec2(floor(q+0.5));if(lies(c)){vec2 f=q-vec2(c),s=sign(f);ivec2 n=ivec2(s);float d=1.0;\n"
    "   if(!lies(c+ivec2(n.x,0)))d=min(d,0.5-abs(f.x));if(!lies(c+ivec2(0,n.y)))d=min(d,0.5-abs(f.y));\n"
    "   if(!lies(c+n))d=min(d,length(vec2(0.5)-abs(f)));return smoothstep(0.0,0.10,d);}return 0.0;}\n"
    /* Round heaps of several sizes that swell and sink. */
    "float heap(vec2 w,float t){vec2 i=floor(w),f=fract(w);float best=0.0;for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){\n"
    "  vec2 c=vec2(x,y),s=i+c;float a=pick(s+7.0),b=pick(s+71.0);\n"
    "  vec2 d=c+0.5+0.36*vec2(sin(t+6.28*a),cos(0.8*t+6.28*b))-f;float r=0.62+0.30*pick(s+133.0);\n"
    "  best=max(best,sqrt(max(r*r-dot(d,d),0.0))*(0.85+0.3*b));}return best;}\n"
    "float rough(vec2 w){return 0.72*heap(w*2.0,0.35*seconds)+0.28*heap(w*4.3+5.0,0.5*seconds);}\n"
    /* Whether the heaps reach up to a height. The small ones are seldom needed. */
    "bool under(vec2 w,float y){float big=0.72*heap(w*2.0,0.35*seconds);return y<=big||(y<=big+0.30&&y<=big+0.28*heap(w*4.3+5.0,0.5*seconds));}\n"
    "float high(vec2 w){return rough(w)+0.10*heap(w*9.0+9.0,0.7*seconds)+0.09*(cloud(w*17.0+0.3*seconds)-0.5)+0.05*(cloud(w*39.0)-0.5);}\n"
    "void main(){if(hidden(vAt,eye,0.0))discard;vec3 from=carried(vec3(0,0,-eye)),ray=normalize(vAt-vec3(from.x,0.0,from.z));\n"
    " float far=length(vAt-vec3(from.x,0.0,from.z));\n"
    /* Down through the heaps, which are TALL squares high. */
    " const float TALL=0.15;float run=min(TALL/max(-ray.y,0.03),far*0.6);int steps=int(clamp(ceil(run/0.045),6.0,24.0));vec3 q=vAt-ray*run;float c=0.0;bool met=false;\n"
    " for(int i=0;i<=steps;i++){q=vAt-ray*run*(1.0-float(i)/float(steps));c=cover(q.xz);\n"
    "  if(c>0.0&&under(chart(q.xz),(q.y-ground)/(TALL*sqrt(c)))){vec3 was=q-ray*run/float(steps);\n"
    "   for(int k=0;k<5;k++){vec3 m=0.5*(was+q);float u=cover(m.xz);if(u>0.0&&under(chart(m.xz),(m.y-ground)/(TALL*sqrt(u))))q=m;else was=m;}c=cover(q.xz);met=true;break;}}\n"
    " if(!met){q=vAt;c=cover(q.xz);}\n"
    " float dim=exp(-0.62*max(far-1.55,0.0)),a=0.0;vec3 sum=vec3(0);\n"
    " if(c>0.0){vec2 w=chart(q.xz);float h=high(w),e=0.02+0.006*far;vec2 s=vec2(high(w+vec2(e,0))-h,high(w+vec2(0,e))-h)/e;\n"
    "  vec3 n=normalize(vec3(-0.15*s.x,1.0,-0.15*s.y));vec2 back=normalize(-(axes.xy*ray.x+axes.zw*ray.z));\n"
    /* The light is high and behind the party. The gaps between heaps are dark,
     * and light comes through their thin rims. */
    "  float lit=clamp(0.45*n.y+0.85*dot(n.xz,back)+0.75*(h-0.50),0.0,1.0),crease=smoothstep(0.15,0.72,h);\n"
    "  sum=mix(vec3(0.0,0.0,0.07),vec3(0.01,0.03,0.88),smoothstep(0.15,0.95,lit)*(0.10+0.90*crease))+vec3(0.12,0.20,0.20)*pow(lit,5.0)*crease;\n"
    "  sum+=vec3(0.02,0.02,0.20)*pow(1.0-max(dot(n,-vec3(dot(ray.xz,axes.xz),ray.y,dot(ray.xz,axes.yw))),0.0),3.0);\n"
    "  sum*=1.25*dim;a=smoothstep(0.0,0.5,c);}\n"
    /* Past the edge: dust that hangs under the clouds farther on. */
    " if(a<0.99){q=vAt;float step_=0.05+0.02*far,dust=0.0,blue=0.0;\n"
    "  for(int i=0;i<24;i++){vec3 was=q;q+=ray*step_;if(ground-q.y>1.3)break;if(cover(q.xz)<0.5)continue;\n"
    "   for(int k=0;k<4;k++){vec3 m=0.5*(was+q);if(cover(m.xz)<0.5)was=m;else q=m;}\n"
    /* Two veils of strands, one behind the other. */
    "   float deep=ground-q.y;\n"
    "   for(int k=0;k<2;k++){vec3 m=q+ray*0.16*float(k);vec2 w=chart(m.xz);\n"
    "    float d=ground-m.y,along=w.x+0.83*w.y+9.0*float(k);\n"
    "    float bend=along+0.28*d*sin(2.3*along+0.4*seconds)+0.20*(cloud(vec2(along*2.0,2.2*d-0.3*seconds))-0.5);\n"
    "    float root=0.35+0.75*cloud(vec2(along*2.2+4.0,0.15*seconds)),n=0.6*cloud(vec2(bend*4.0,0.9*d+0.2*seconds))+0.4*cloud(vec2(bend*11.0,2.6*d+0.4*seconds));\n"
    "    float thick=smoothstep(0.22+0.50*d/root,0.60+0.50*d/root,n)*smoothstep(0.0,0.05,d+0.05)*exp(-1.3*d);\n"
    "    dust+=(1.0-dust)*thick*(k==0?0.75:0.40)*(0.45+0.9*cloud(vec2(bend*21.0,6.0*d+0.6*seconds)));}\n"
    "   blue=exp(-1.5*deep)*0.7;break;}\n"
    /* Motes, in the plane of the view so that they stay round. */
    "  vec2 m=gl_FragCoord.xy/(0.016*frameTall);m.y-=1.3*seconds;float lot=pick(floor(m)+11.0);vec2 o=fract(m)-0.5-0.30*(vec2(pick(floor(m)+29.0),pick(floor(m)+53.0))*2.0-1.0);\n"
    "  float mote=step(0.86,lot)*smoothstep(0.19,0.06,length(o))*(0.4+0.6*sin(2.0*seconds+80.0*lot)*sin(2.0*seconds+80.0*lot));\n"
    "  vec3 tint=lot>0.93?vec3(0.95,0.55,0.75):vec3(0.45,0.50,1.0);\n"
    "  vec3 under=vec3(0.01,0.02,0.80)*(0.25+0.75*dust)+tint*mote*min(1.0,2.2*blue);\n"
    "  sum=mix(under*mix(dim,1.0,0.25),sum,a);a=max(a,min(1.0,dust+mote*min(1.0,2.2*blue)));}\n"
    " if(a<0.004)discard;color=vec4(sum,a);}\n";
