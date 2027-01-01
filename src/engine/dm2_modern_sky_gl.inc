/* DM2 Modern: what lies beyond the walls out of doors. Clouds, the line of
 * trees or the wall at the horizon, towers and lightning are drawn by functions
 * of the direction the party looks in. Only their places, their colors and the
 * weather come from DM2's own ENVIRONMENT pictures (GDAT category 0x17,
 * SKULLWIN/c_gui_vp.cpp DM2_ENVIRONMENT_DISPLAY_ELEMENTS).
 *
 * puffTone: mean color and kind of place, 0 forest, 1 castle, 2 graveyard.
 * dark, bright: the darkest and the brightest tenths. cover: 0 to 3 for the
 * weather of fields 0x67 to 0x69. yaw: where the view looks, in radians. */
#define DM2_SKY_GLSL \
    "uniform vec3 dark,bright;uniform float cover,yaw;\n" \
    "float billow(vec2 p){float s=0.0,a=0.5;for(int i=0;i<5;i++){s+=a*cloud(p);a*=0.5;\n" \
    " p=mat2(1.62,1.18,-1.18,1.62)*p+vec2(3.7,9.2);}return s;}\n" \
    "float heaps(vec2 p){float s=0.0,a=0.55;for(int i=0;i<5;i++){float n=1.0-abs(2.0*cloud(p)-1.0);\n" \
    " s+=a*(1.0-n*n);a*=0.5;p=mat2(1.62,1.18,-1.18,1.62)*p+vec2(5.1,2.7);}return s;}\n" \
    "vec3 three(float t){return t<0.5?mix(dark,puffTone.rgb,2.0*max(t,0.0)):mix(puffTone.rgb,bright,2.0*min(t,1.0)-1.0);}\n" \
    /* Direction on the ground and how high above the horizon. */ \
    "vec3 gaze(){vec2 at=place.xy+uv*place.zw;float x=(at.x-lens.y)/lens.x,w=yaw+atan(x);\n" \
    " return vec3(sin(w),cos(w),(lens.z-at.y)/(lens.x*sqrt(1.0+x*x)));}\n" \
    "vec4 heavens(){vec3 g=gaze();float e=max(g.z,0.0),t;vec2 drift=seconds*vec2(0.021,0.013);\n" \
    " vec2 p=g.xy/(e+0.17);\n" \
    /* Low clouds: lit from above, so what is above a puff decides its light. */ \
    " if(puffTone.a<0.5||cover>0.0){float h0=min(e,0.42);\n" \
    /* Heaps three times as wide as high, flatter towards the horizon. */ \
    "  vec2 q=g.xy*(7.0-17.0*h0+20.0*h0*h0+2.0*exp(-45.0*h0))*(2.1-0.15*cover)+2.5*drift;\n" \
    "  q+=0.4*vec2(cloud(q*0.6+5.0),cloud(q*0.6+27.0))+0.18*vec2(cloud(q*2.1+3.0),cloud(q*2.1+43.0));\n" \
    /* Round heaps: the crests of a folded noise, in many sizes. */ \
    "  float k=billow(q*0.36+drift+41.0),h=heaps(q),l=heaps(q-g.xy*0.30),f=billow(q*2.7+11.0);\n" \
    "  float there=smoothstep(0.42-0.06*cover,0.60,k),deep=1.0+0.28*cover;\n" \
    "  t=0.9*(k-0.49)+there*deep*(0.95*(h-l)+0.50*(h-0.52))+0.55*deep*(f-0.49)-0.05*cover;\n" \
    "  t=0.46+0.5*t/sqrt(0.16+t*t);}\n" \
    /* Over the castle darker bands hang under an even gray. */ \
    " float u=0.0;if(puffTone.a==1.0){vec2 q=p*vec2(0.9)+drift;float n=billow(q+0.8*billow(q*0.6));\n" \
    "  u=0.80-0.75*smoothstep(0.62,1.0,n+0.35)*smoothstep(0.005,0.06,e);}\n" \
    /* Over the graves a few pale streaks. */ \
    " if(puffTone.a==2.0){vec2 q=p*1.5+drift;float n=billow(q+0.6*billow(q*0.5+7.0)),k=billow(q*2.3+3.0);\n" \
    "  u=0.42+0.58*smoothstep(0.55,0.74,n+0.45*(k-0.5))+0.30*(k-0.5);}\n" \
    " if(puffTone.a>0.5)t=mix(u,t,min(cover,1.0));\n" \
    " vec3 c=three(t),haze=mist>0.0?mix(puffTone.rgb,fog,smoothstep(0.075,0.035,e)):puffTone.rgb;\n" \
    " c=mix(haze,c,(puffTone.a==2.0?smoothstep(0.012,0.06,e):0.35+0.65*smoothstep(0.0,0.05,e)));\n" \
    /* Fine grain hides the steps of eight bits in the dark. */ \
    " return vec4(c+(pick(gl_FragCoord.xy+17.0)-0.5)/200.0,1.0);}\n" \
    /* The far edge of the forest or the wall around the castle. */ \
    "vec4 horizon(){vec3 g=gaze();vec2 at=place.xy+uv*place.zw,r=g.xy*lens.x;\n" \
    " float y=at.y-place.y,px=fwidth(at.y),top;\n" \
    " if(puffTone.a==1.0){top=0.6;float course=smoothstep(0.30,0.05,abs(fract(y/2.6)-0.5)*2.0);\n" \
    "  return vec4(mix(dark,puffTone.rgb,0.55+0.9*(cloud(r*0.5+floor(y/2.6)*9.0)-0.5)-0.25*course),smoothstep(top-px,top+px,y));}\n" \
    " float crowns=cloud(r*0.060),boughs=cloud(r*0.21+9.0),twigs=cloud(r*0.75+31.0),leaves=cloud(r*2.3+77.0);\n" \
    " top=8.5-5.0*crowns-3.2*boughs-1.8*twigs-1.3*leaves;\n" \
    " float a=smoothstep(top-px-0.15,top+px+0.15,y);\n" \
    /* The crowns catch light on top and sink into the dark below. */ \
    " float n=smoke(vec2(atan(g.x,g.y)*lens.x*0.55,y*0.75)),lit=clamp(1.15-0.16*(y-top),0.0,1.0);\n" \
    " vec3 c=three(0.10+0.55*lit*smoothstep(0.35,0.80,n)+0.25*(n-0.5));\n" \
    " if(mist>0.0){c=mix(c,fog,0.55+0.45*smoothstep(0.0,10.0,y));a*=0.9;}\n" \
    " return vec4(c,a);}\n" \
    /* One round tower: x from its middle, its half width, its top and foot.
     * Light comes from the left. Returns light and cover. */ \
    "vec2 tower(vec2 q,float mid,float half_,float top,float foot,float merlon,float px){\n" \
    " float x=(q.x-mid)/half_,m=abs(x)<1.0?asin(x):0.0;\n" \
    " float crest=top+(fract((m/3.14159+0.5)*merlon)<0.55?0.0:0.17*half_+1.0);\n" \
    " float a=smoothstep(-px,px,half_-abs(q.x-mid))*smoothstep(-px,px,q.y-crest)*smoothstep(-px,px,foot-q.y);\n" \
    " vec2 b=vec2(m*half_*0.55,q.y*0.9);b.x+=0.5*mod(floor(b.y),2.0);\n" \
    " float stone=pick(floor(b)+mid),joint=max(smoothstep(0.78,1.0,abs(fract(b.x)-0.5)*2.0),smoothstep(0.70,1.0,abs(fract(b.y)-0.5)*2.0));\n" \
    " float fine=clamp(1.4-2.2*px,0.0,1.0),ledge=smoothstep(0.9,0.2,abs(q.y-crest-0.35*half_-1.5));\n" \
    " float l=0.60-0.50*sin(m+0.45)+fine*(0.30*(stone-0.5)-0.16*joint)+0.10*ledge+0.25*(smoke(q*0.13+mid)-0.5);\n" \
    " l*=0.65+0.35*smoothstep(foot+4.0,foot-18.0,q.y);return vec2(l,a);}\n" \
    /* Over: one tower before those that stand behind it. */ \
    "vec2 over(vec2 back,vec2 front){return vec2(mix(back.x,front.x,front.y),max(back.y,front.y));}\n" \
    /* One of the castle's own towers, seen black against the sky. */ \
    "vec4 battlement(){vec2 q=vec2(uv.x*108.0,uv.y*108.0*place.w/place.z);float px=0.7*fwidth(q.x);\n" \
    " float m=clamp((q.x-54.0)/32.0,-1.0,1.0),head=32.0,neck=27.0;\n" \
    " float wide=mix(head,neck,smoothstep(28.0,35.0,q.y));\n" \
    " float tooth=fract((q.x-22.0)/18.3),crest=tooth<0.55?8.0:11.6;\n" \
    " if(abs(q.x-54.0)>head)crest=8.0;\n" \
    " float a=smoothstep(-px,px,wide-abs(q.x-54.0))*smoothstep(-px,px,q.y-crest);\n" \
    " vec2 b=vec2(asin(m)*17.0,q.y*0.42);b.x+=0.5*mod(floor(b.y),2.0);\n" \
    " float joint=max(smoothstep(0.84,1.0,abs(fract(b.x*0.5)-0.5)*2.0),smoothstep(0.78,1.0,abs(fract(b.y)-0.5)*2.0));\n" \
    " float l=0.42-0.36*sin(asin(m)+0.35)+0.20*(pick(floor(vec2(b.x*0.5,b.y)))-0.5)-0.14*joint+0.25*(smoke(q*0.16)-0.5);\n" \
    " l+=0.35*smoothstep(1.6,0.2,q.y-crest)+0.16*smoothstep(1.2,0.2,abs(q.y-15.0))-0.25*smoothstep(3.5,0.0,abs(q.y-34.0));\n" \
    /* Narrow windows. */ \
    " vec2 s=vec2(mod(q.x-45.0,18.0)-9.0,q.y-22.0);float slit=smoothstep(1.1+px,1.1-px,abs(s.x))*smoothstep(3.2+px,3.2-px,abs(s.y));\n" \
    " l*=1.0-0.85*slit*step(abs(q.x-54.0),22.0);\n" \
    " return vec4(mix(dark*0.25,puffTone.rgb*0.42,clamp(l,0.0,1.0)),a);}\n" \
    /* The castle on its cliff, from afar. */ \
    "vec4 castle(){vec2 q=uv*vec2(108.0,88.0);float px=0.7*fwidth(q.x);\n" \
    " vec2 c=tower(q,54.0,22.0,12.0,57.0,9.0,px);c.x=mix(c.x,0.34,0.55)*c.y;\n" \
    " c=over(c,tower(q,89.5,7.6,17.5,57.0,5.0,px));c=over(c,tower(q,22.5,6.2,18.5,57.0,5.0,px));\n" \
    " c=over(c,tower(q,33.0,6.8,3.0,57.0,5.0,px));c=over(c,tower(q,76.5,6.6,3.0,57.0,5.0,px));\n" \
    " c=over(c,tower(q,54.0,8.5,25.0,57.0,5.0,px));\n" \
    " c=over(c,tower(q,28.0,16.0,50.5,60.0,9.0,px));c=over(c,tower(q,80.0,16.0,51.5,60.0,9.0,px));\n" \
    " c=over(c,tower(q,10.0,5.2,46.0,59.0,4.0,px));c=over(c,tower(q,99.0,5.0,46.0,59.0,4.0,px));\n" \
    /* The rock under it: steep ribs that widen downwards. */ \
    " float rough=smoke(vec2(q.x*0.16,3.0)),edge=54.0+4.0*(rough-0.5)+0.016*(q.x-54.0)*(q.x-54.0)*step(44.0,abs(q.x-54.0))*0.3;\n" \
    " float ribs=billow(vec2(q.x*0.20+0.5*smoke(q*0.10),q.y*0.055)),chips=billow(q*vec2(0.42,0.25)+13.0);\n" \
    " float l=0.25+1.3*(ribs-0.42)+0.9*(chips-0.45);\n" \
    " float a=smoothstep(edge-px,edge+px,q.y)*smoothstep(0.0,2.5,min(q.x,108.0-q.x)+2.0*rough);\n" \
    " vec3 rock=mix(dark,mix(puffTone.rgb,bright,0.35),clamp(l,0.0,1.0));\n" \
    " float grey=dot(rock,vec3(0.33));rock=puffTone.a<0.5?grey*vec3(2.0,1.05,0.42):rock*vec3(1.16,0.96,0.80);\n" \
    " vec3 wall=mix(dark*0.8,mix(puffTone.rgb,bright,0.55),clamp(c.x,0.0,1.0));\n" \
    " if(puffTone.a<0.5)wall*=mix(vec3(1.0),vec3(1.05,1.15,2.0),smoothstep(0.35,0.9,c.x));\n" \
    " vec4 o=vec4(mix(wall,rock,a),max(c.y,a));\n" \
    /* It fades towards the trees. */ \
    " if(mist>0.0)o.rgb=mix(o.rgb,fog,0.25+0.75*smoothstep(25.0,56.0,q.y+8.0*(chips-0.5)));\n" \
    " o.a*=smoothstep(88.0,72.0,q.y+6.0*(chips-0.5));return o;}\n" \
    /* A bolt from the clouds with two branches. */ \
    "float crack(float at,float seed){float s=0.0,a=0.5,f=3.0;for(int i=0;i<5;i++){float k=floor(at*f),r=at*f-k;\n" \
    "  s+=a*(mix(pick(vec2(k,seed+float(i))),pick(vec2(k+1.0,seed+float(i))),r)-0.5);a*=0.55;f*=2.0;}return s;}\n" \
    "vec4 bolt(){float y=uv.y,x=uv.x-0.5,s=3.0+19.0*puffTone.a,one=place.z/place.w,core=0.0,glow=0.0;\n" \
    " for(int i=0;i<3;i++){float k=float(i),from=i==0?0.0:0.22+0.24*k,way=i==1?-0.75:0.65,l=i==0?1.0:0.48;\n" \
    "  float d=clamp(y-from,0.0,1.0),mid=0.62*crack(i==0?y:from,s)+(i==0?0.0:way*d+0.5*(crack(d+0.01,s+40.0*k)-crack(0.01,s+40.0*k)));\n" \
    "  float live=step(from,y)*step(y,from+l),far=abs(x-mid)*one,w=(i==0?0.020:0.011)*(1.15-d/l);\n" \
    "  core=max(core,live*smoothstep(w+fwidth(y),w*0.4,far));glow=max(glow,live*exp(-far*24.0)*(1.0-d/l));}\n" \
    " float rim=smoothstep(0.5,0.38,abs(x));\n" \
    " return vec4(mix(bright,vec3(1.0),0.55*core),max(core,0.42*glow*rim));}\n" \
    /* The night outside a curtained window (9/80): clouds, a hedge and bare trees. */ \
    "vec4 outlook(){float px=fwidth(uv.y),one=place.z/place.w;vec2 q=vec2(uv.x*one,uv.y);\n" \
    " vec2 s=vec2(0.90*q.x-0.42*q.y,0.42*q.x+0.90*q.y);s=vec2(s.x*1.5+0.03*seconds,s.y*6.5);\n" \
    " float n=billow(s+0.6*cloud(s*0.7+9.0)),e=dot(bright,vec3(0.333));vec3 c=mix(vec3(0.24,0.33,1.0)*e*(0.75+0.45*uv.y),vec3(0.72,0.72,0.78)*e*(0.35+1.2*billow(s*1.7+4.0)),smoothstep(0.44,0.60,n+0.10*uv.y));\n" \
    " for(int i=0;i<3;i++){float k=float(i),x0=(i==0?0.27:i==1?0.66:0.84)*one,top=i==0?0.40:0.42,h=clamp((0.60-uv.y)/(0.60-top),0.0,1.3);\n" \
    "  for(int j=-2;j<3;j++){float a=float(j),from=j==0?0.0:0.35,u=max(h-from,0.0),mid=x0+0.10*(crack(h,61.0+7.0*k)-crack(0.0,61.0+7.0*k))+a*0.085*pow(u,0.8);\n" \
    "   float w=0.012*(1.15-h)*(j==0?1.0:0.6);c=mix(c,dark*0.35,step(from,h)*step(h,1.1-0.12*abs(a))*smoothstep(w+px,w-px*0.3,abs(q.x-mid)));}}\n" \
    " float edge=0.55+0.05*(cloud(vec2(q.x*5.0,1.0))-0.5)+0.05*(cloud(vec2(q.x*17.0,4.0))-0.5)+0.04*uv.x+0.02*(cloud(vec2(q.x*50.0,8.0))-0.5);\n" \
    " float leaves=heaps(q*vec2(11.0,14.0)),l=0.45+2.4*(leaves-0.5)-0.5*smoothstep(0.02,0.25,uv.y-edge);\n" \
    " vec3 g=mix(dark*0.35,e*vec3(0.28,0.85,0.26),clamp(l,0.0,1.0));vec2 v=q*26.0,o=floor(v);\n" \
    " g=mix(g,bright*vec3(1.1,1.0,1.1),step(0.93,pick(o))*smoothstep(0.34,0.12,length(v-o-0.5))*0.75);\n" \
    " g=mix(g,puffTone.rgb*(0.5+0.7*billow(q*vec2(3.0,16.0))),smoothstep(0.80,0.86,uv.y+0.05*(cloud(q*6.0)-0.5)));\n" \
    " return vec4(mix(c,g,smoothstep(edge-px,edge+px,uv.y)),1.0);}\n" \
    /* Four arcs from the ball in the middle to the ring of the reactor. */ \
    "vec4 ring(){vec2 p=2.0*uv-1.0;float r=length(p),a=atan(p.y,p.x),beat=floor(seconds*9.0),core=0.0,glow=0.0;\n" \
    " if(r>1.0)return vec4(0);for(int i=0;i<4;i++){float k=float(i),s=beat*3.0+17.0*k,t=clamp((r-0.33)/0.67,0.0,1.0);\n" \
    "  float way=1.5708*k+0.35*seconds+0.7*(pick(vec2(floor(beat/3.0),k))-0.5)+(1.3*crack(t,s)-1.3*crack(0.0,s))*(0.6+0.4*t);\n" \
    "  float d=abs(mod(a-way+3.14159,6.28318)-3.14159)*r,live=0.45+0.55*pick(vec2(s,5.0));\n" \
    "  core=max(core,live*smoothstep(0.045+fwidth(p.y),0.012,d)*step(0.30,r));glow=max(glow,live*exp(-d*9.0));}\n" \
    " glow*=smoothstep(0.28,0.45,r);return vec4(mix(vec3(0.05,0.40,1.0),vec3(0.80,0.95,1.0),core),max(core,0.55*glow));}\n"
