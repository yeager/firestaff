#ifndef FIRESTAFF_DM1_MODERN_CREATURE_VOLUME_SHADER_H
#define FIRESTAFF_DM1_MODERN_CREATURE_VOLUME_SHADER_H

/* Fire and drifting embers for creatures without a solid surface. DM1 Modern
 * and CSB Modern draw them through this one fragment shader. local is x
 * across the picture and y up from the feet, in body heights. */
#define DM1_MODERN_VOLUME_NOISE \
 "float hash(ivec3 p){uint h=uint(p.x)*374761393u+uint(p.y)*668265263u+uint(p.z)*2147483647u;\n" \
 " h=(h^(h>>13))*1274126177u;h^=h>>16;return float(h&65535u)/65535.0;}\n" \
 "float noise(vec3 p){ivec3 i=ivec3(floor(p));vec3 f=fract(p);f=f*f*(3.0-2.0*f);\n" \
 " return mix(mix(mix(hash(i),hash(i+ivec3(1,0,0)),f.x),mix(hash(i+ivec3(0,1,0)),hash(i+ivec3(1,1,0)),f.x),f.y),\n" \
 "  mix(mix(hash(i+ivec3(0,0,1)),hash(i+ivec3(1,0,1)),f.x),mix(hash(i+ivec3(0,1,1)),hash(i+ivec3(1,1,1)),f.x),f.y),f.z);}\n"

static const char volume_fragment_shader[]=
 "#version 330 core\n"
 "in vec2 local;out vec4 color;\n"
 "uniform int kind,layer;uniform float seconds,attack,level;uniform vec2 viewportSize;\n"
 "uniform sampler2DArray spriteMaps;\n"
 DM1_MODERN_VOLUME_NOISE
 "float layers(vec3 p){return 0.52*noise(p)+0.30*noise(p*2.03+7.1)+0.18*noise(p*4.1+3.7);}\n"
 /* Heat to colour, from dull red through orange to pale yellow. */
 "vec3 ember(float t){return vec3(1.0,0.13,0.018)*t+vec3(0.9,0.42,0.09)*t*t*t;}\n"
 /* x: how thick the soot is. y: how hot. */
 "vec2 flame(vec3 p){float t=seconds,h=max(p.y,0.0);\n"
 " vec3 sway=vec3(noise(vec3(p.xz*2.0,h*1.6-t*0.9)),0.0,noise(vec3(p.zx*2.0+9.0,h*1.6-t*0.9)))-vec3(0.5,0.0,0.5);\n"
 " p.xz+=sway.xz*0.42*h;\n"
 " float n=layers(vec3(p.x*6.5,p.y*2.7-t*1.7,p.z*6.5));\n"
 " float tall=0.86+0.14*attack,r=length(p.xz)/(0.045+0.235*pow(clamp(1.0-h/(1.25*tall),0.0,1.0),0.65)+0.06*exp(-h*14.0));\n"
 " float d=1.0-r+(n-0.52)*(1.6+3.4*h)-0.85*h/tall-3.0*max(h-0.86*tall,0.0);\n"
 " float heat=exp(-h*mix(5.0,2.2,attack))*1.15+(n-0.34)*mix(0.55,1.2,attack);\n"
 " return vec2(smoothstep(0.0,0.45,d),max(heat,0.0)*smoothstep(-0.02,0.10,d)*(1.0-smoothstep(0.06,0.34,d)*(0.97-0.30*exp(-h*12.0))));}\n"
 "void main(){\n"
 " if(layer>=0){ivec2 at=ivec2(gl_FragCoord.x,viewportSize.y-gl_FragCoord.y);at/=max(1,int(viewportSize.x)/224);\n"
 "  if(any(greaterThanEqual(at,ivec2(224,136)))||texelFetch(spriteMaps,ivec3(at,layer),0).a<0.5)discard;}\n"
 " const int STEPS=36;float reach=0.42,ds=2.0*reach/float(STEPS),open=1.0;vec3 light=vec3(0);\n"
 " float start=fract(52.9829189*fract(dot(floor(gl_FragCoord.xy),vec2(0.06711056,0.00583715))));\n"
 /* The view looks down a little, so the near side of the base sits lower. */
 " const float TILT=0.26;\n"
 " if(kind==0){\n"
 "  for(int i=0;i<STEPS&&open>0.02;i++){float z=reach-(float(i)+start)*ds;vec3 p=vec3(local.x,local.y+TILT*z,z);\n"
 "   if(p.y<0.0||length(p.xz)>0.46)continue;\n"
 "   vec2 f=flame(p)*smoothstep(0.0,0.03,p.y);float cover=1.0-exp(-(f.x*46.0+f.y*11.0)*ds);\n"
 "   light+=open*(ember(f.y)*ds*3.0*(1.0+1.3*attack)+vec3(0.010,0.008,0.007)*cover);open*=1.0-cover;}\n"
 " }else{float t=seconds,solid=smoothstep(0.0,0.5,attack);\n"
 /* The core: a cold ball of plasma with a bright skin. */
 "  vec2 o=(local-vec2(0.012*sin(t*1.3),0.90+0.012*sin(t*1.9)))/0.080;float r=length(o);\n"
 "  vec4 core=vec4(0);\n"
 "  if(r<1.05){float ball=smoothstep(1.02,0.94,r),deep=sqrt(max(1.0-r*r,0.0));vec3 at=vec3(o,deep);\n"
 "   for(int i=0;i<3;i++){float n=layers(at*(1.9+0.7*float(i))+vec3(t*0.5,-t*0.4,float(i)*4.0+t*0.3));\n"
 "    core.rgb+=vec3(0.30,0.80,1.0)*pow(1.0-abs(2.0*n-1.0),14.0)*(1.5-0.4*float(i))*(1.0+attack);}\n"
 "   core.rgb+=vec3(0.02,0.16,0.40)*(0.35+1.7*pow(1.0-deep,2.2));core*=ball;core.a=0.94*ball;}\n"
 "  light+=vec3(0.03,0.20,0.42)*0.40*exp(-1.7*max(r-0.95,0.0));\n"
 /* Six strands of dust and sparks wind down from the core over the floor.
  * Each one passes behind the core or in front of it. */
 "  for(int pass=0;pass<2;pass++){\n"
 "   for(int k=0;k<6;k++){float fk=float(k),y=local.y;vec2 c=vec2(0);float slope=0.0;\n"
 "    for(int i=0;i<3;i++){float h=clamp(y/0.93,0.0,1.0),a=fk*1.0472+h*(4.6+0.8*float(k%3))+t*(k%2==0?0.45:0.33);\n"
 "     float wide=(0.035+0.125*sin(3.1416*pow(h,0.75))+0.30*pow(1.0-h,4.0))*(0.68+0.11*float(k%4));\n"
 "     c=vec2(cos(a),sin(a))*wide;slope=-sin(a)*wide*(4.6+0.8*float(k%3))-cos(a)*1.3*pow(1.0-h,3.0);\n"
 "     y=local.y+TILT*c.y;}\n"
 "    if((c.y>0.0)!=(pass==1)||y<0.0||y>0.96)continue;\n"
 "    float h=y/0.93,wave=(noise(vec3(y*9.0-t*0.7,fk*5.0,t*0.3))-0.5)*0.050+(noise(vec3(y*31.0-t*1.6,fk*3.0,1.0))-0.5)*0.014;\n"
 "    float d=abs(local.x-c.x-wave)/sqrt(1.0+slope*slope),near=0.75+0.9*(c.y+0.2);\n"
 "    float thick=mix(0.0042,0.0085,pow(1.0-h,2.0))*(1.0+1.3*solid)*near;\n"
 "    float line=smoothstep(thick*1.25,thick*0.55,d),veil=exp(-d*d/(thick*thick*22.0));\n"
 "    float grain=noise(vec3(local.x*150.0,y*150.0+t*4.0,fk*9.0)),smoke=noise(vec3(local.x*16.0,y*11.0-t*0.8,fk*4.0+t*0.2));\n"
 "    float pulse=pow(0.5+0.5*sin(y*19.0+t*3.4+fk*2.1),5.0);\n"
 "    vec3 tone=mix(vec3(1.0,0.36,0.09),vec3(0.24,0.66,1.0),smoothstep(0.62,1.0,h));\n"
 "    float bark=line*mix(smoothstep(0.42,0.62,grain),1.0,solid);\n"
 "    light=light*(1.0-0.75*bark)+vec3(0.030,0.018,0.012)*bark*near*(0.4+grain)\n"
 "     +tone*(line*(0.10+1.5*pulse)*near*(0.35+grain)+veil*smoke*smoke*0.16*(0.5+2.0*pulse));\n"
 "    open*=1.0-0.75*bark;\n"
 /* One spark in each step of the strand, drifting off and dying out. */
 "    float cell=y*26.0+t*0.9;int id=int(floor(cell));float life=hash(ivec3(id,k,7));\n"
 "    vec2 spark=vec2((hash(ivec3(id,k,1))-0.5)*0.07,(fract(cell)-0.5)/26.0);\n"
 "    float glow=length(vec2(local.x-c.x-wave-spark.x,spark.y));\n"
 "    light+=tone*0.7*exp(-glow*glow/0.000014)*(0.4+0.6*sin(t*(3.0+5.0*life)+life*40.0))*step(0.35,life);\n"
 "   }\n"
 "   if(pass==0){light=light*(1.0-core.a)+core.rgb;open*=1.0-core.a;}\n"
 "  }}\n"
 " float edge=smoothstep(0.50,0.40,abs(local.x))*smoothstep(1.10,1.03,local.y);\n"
 " color=vec4(light*level*edge,(1.0-open)*edge);}\n";

#endif
