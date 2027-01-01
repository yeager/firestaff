#include "csb_v22_gl_api.h"
#include "csb_v22_gl_volume.h"

#include "dm1_modern_creature_volume_shader.h"

#include <stdio.h>
#include <string.h>

/* The scene looks along -z. Depth is taken a little nearer the viewer, since
 * the fire stands around its foot and not on one plane. */
static const char vertex_source[] =
    "#version 330 core\n"
    "uniform mat4 view_projection;uniform vec2 jitter_ndc;uniform vec3 foot;"
    "uniform float height;out vec2 local;\n"
    "void main(){vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1);"
    "local=vec2(q.x-0.5,q.y*1.24-0.14);"
    "vec3 at=foot+vec3(local*height,0.0);"
    "gl_Position=view_projection*vec4(at,1.0);"
    "vec4 near=view_projection*vec4(at+vec3(0.0,0.0,0.28),1.0);"
    "gl_Position.z=near.z/near.w*gl_Position.w;"
    "gl_Position.xy+=jitter_ndc*gl_Position.w;}\n";

/* Zytaz is a cloak of drifting dust that thickens in the blow.
 * At rest Rive is a flicker of light over the floor. It strikes as a black
 * tear with a white-hot edge, in a broken red outline with yellow sparks. */
static const char rift_source[] =
    "#version 330 core\n"
    "in vec2 local;out vec4 color;uniform float seconds,attack,level;uniform int kind;uniform vec3 jaws;\n"
    DM1_MODERN_VOLUME_NOISE
    "float spark(vec2 p,vec2 size){return exp(-dot(p/size,p/size));}\n"
    "float layers(vec3 p){return 0.52*noise(p)+0.30*noise(p*2.03+7.1)+0.18*noise(p*4.1+3.7);}\n"
    "void shroud(){float t=seconds,solid=smoothstep(0.0,0.6,attack);"
    "vec2 p=local;p.x+=0.022*sin(t*0.9+p.y*5.0)*(1.0-p.y);p.y-=0.015*sin(t*1.4);"
    /* A dome above, ragged strips below that sway like cloth in water. */
    "float strip=0.55*noise(vec3(p.x*11.0+0.4*sin(t*0.7),1.0,t*0.25))+0.45*noise(vec3(p.x*27.0,4.0,t*0.35)),hem=0.62*strip*strip-0.02+0.12*abs(p.x);"
    "float wide=p.y>0.62?0.31*sqrt(max(1.0-pow((p.y-0.62)/0.36,2.0),0.0)):0.31+0.13*(0.62-p.y)/0.62;"
    "wide+=0.05*(noise(vec3(p.y*7.0,t*0.6,step(0.0,p.x)*5.0))-0.5)*smoothstep(0.98,0.80,p.y);"
    "float side=1.0-abs(p.x)/max(wide,0.001),inside=smoothstep(0.0,0.30,side)*smoothstep(hem,hem+0.20,p.y)*step(p.y,0.98);"
    "float folds=layers(vec3(p.x*11.0+0.8*sin(p.y*4.0),p.y*2.2-t*0.22,t*0.12));"
    "float dust=noise(vec3(local*vec2(130.0,115.0)+vec2(0.0,t*7.0),t*1.1)),fine=noise(vec3(local*230.0+vec2(3.0*sin(t),t*11.0),t));"
    "float smoke=layers(vec3(p.x*5.0,p.y*4.0-t*0.35,t*0.2));"
    "float thick=inside*mix(0.30+0.75*smoke,1.25,solid);"
    "float grain=smoothstep(1.02-0.80*thick,1.30-0.80*thick,0.55*dust+0.45*fine+0.32);"
    "float cover=clamp(max(thick*mix(0.62,0.98,solid)*smoothstep(0.25,0.6,smoke+0.30*solid+0.12),grain*step(0.02,inside)),0.0,0.98);"
    "vec3 light=cover*vec3(0.080,0.068,0.062)*(0.08+3.0*pow(folds,3.0))+cover*vec3(0.05,0.035,0.03)*pow(1.0-clamp(side,0.0,1.0),3.0);"
    /* The eye: a red rim, molten iris and a black pupil. */
    "vec2 e=(p-vec2(0.0,0.70))/vec2(0.150,0.098);float r=length(e),around=atan(e.y,e.x);"
    "float lava=layers(vec3(e*2.6,t*0.55)),ray=noise(vec3(cos(around)*6.0,sin(around)*6.0,r*2.0-t*0.8));"
    "float iris=smoothstep(1.02,0.90,r),pupil=smoothstep(0.30,0.20,length(e*vec2(1.0,0.72)));"
    "vec3 fire=mix(vec3(1.0,0.36,0.04),vec3(1.0,0.72,0.14),smoothstep(0.2,1.0,e.y+0.5*ray))*(0.35+1.1*lava*ray*2.0);"
    "fire=mix(fire,vec3(0.95,0.06,0.015)*(0.9+0.7*ray),smoothstep(0.70,0.93,r));"
    "float power=0.85+0.65*solid+0.08*sin(t*5.0);"
    "light=mix(light,fire*power,iris*(1.0-pupil)*(0.72+0.28*solid));light=mix(light,vec3(0.004),pupil);"
    "cover=max(cover,iris*(0.80+0.20*solid));"
    "light+=vec3(0.75,0.12,0.02)*0.22*power*exp(-max(r-0.95,0.0)*3.2)*(0.5+smoke);\n"
    /* Embers fall out of the cloak and die near the floor. */
    " for(int i=0;i<18;i++){float k=float(i),run=t*(0.22+0.13*hash(ivec3(i,1,1)))+hash(ivec3(i,2,1)),life=fract(run);int turn=int(floor(run));"
    "vec2 at=vec2((hash(ivec3(i,turn,3))-0.5)*0.74+0.02*sin(t*2.0+k),mix(0.55,0.02,life)*(0.6+0.8*hash(ivec3(i,turn,4))));"
    "light+=vec3(1.0,0.34,0.06)*1.3*sin(3.1416*life)*exp(-dot(local-at,local-at)/0.000022);}\n"
    " float fade=smoothstep(0.50,0.45,abs(local.x))*smoothstep(1.10,1.04,local.y);"
    " color=vec4(light*fade,cover*fade)*level;}\n"
    /* A jet that widens from the jaws, white at its root and sooty at its end. */
    "void breath(){float t=seconds,far=length(jaws.yz),push=smoothstep(0.35,1.0,attack);vec2 p=local-vec2(0.0,jaws.x),way=jaws.yz/far;"
    "float along=dot(p,way)/(far*max(push,0.05)),across=dot(p,vec2(-way.y,way.x));"
    "float curl=layers(vec3(across*13.0,along*4.5-t*4.6,t*0.9)),lick=layers(vec3(across*26.0+3.0,along*9.0-t*7.5,t*1.4));"
    "across+=(curl-0.5)*0.13*along;"
    "float wide=0.022+0.20*pow(clamp(along,0.0,1.0),0.75)*min(1.0,far*2.6);"
    "float d=1.0-abs(across)/wide+(lick-0.5)*1.5*clamp(along*1.6,0.0,1.0)-smoothstep(0.55,1.12,along+0.5*(0.5-curl))*1.7;"
    "d*=smoothstep(-0.05,0.03,along);float heat=smoothstep(0.0,0.75,d)*(1.35-0.95*clamp(along,0.0,1.0))*(0.55+0.9*lick);"
    "vec3 light=vec3(1.0,0.16,0.02)*1.1*heat+vec3(1.0,0.58,0.12)*1.9*heat*heat+vec3(0.9,0.85,0.6)*1.6*pow(heat,5.0);"
    "float cover=smoothstep(0.0,0.35,d)*(0.55+0.35*along);"
    "light+=vec3(1.0,0.22,0.03)*0.16*exp(-pow(across/(wide*1.9),2.0))*smoothstep(-0.10,0.05,along)*smoothstep(1.35,0.7,along);"
    "for(int i=0;i<14;i++){float run=t*(1.1+hash(ivec3(i,1,6)))+hash(ivec3(i,2,6)),life=fract(run);int turn=int(floor(run));"
    "vec2 at=vec2(life*1.25,(hash(ivec3(i,turn,7))-0.5)*0.5*life);vec2 q=vec2(along,across)-at;q.x*=far;"
    "light+=vec3(1.0,0.45,0.08)*2.0*(1.0-life)*exp(-dot(q,q)/0.00003);}"
    "float fade=push*smoothstep(0.50,0.45,abs(local.x))*smoothstep(1.10,1.04,local.y);color=vec4(light*level,cover)*fade;}\n"
    "void main(){if(kind==1){shroud();return;}if(kind==3){breath();return;}float t=seconds,open=smoothstep(0.05,0.9,attack),cover=0.0;vec3 light=vec3(0);\n"
    " for(int i=0;i<26;i++){float k=float(i),life=fract(t*0.9+hash(ivec3(i,3,1)));"
    "int turn=int(floor(t*0.9+hash(ivec3(i,3,1))));"
    "vec2 at=vec2(hash(ivec3(i,turn,5))-0.5,0.0)*vec2(0.86,1.0);"
    "at.y=0.015+0.13*hash(ivec3(i,turn,9))+life*0.03;"
    "light+=vec3(0.80,0.86,1.0)*1.5*sin(3.1416*life)*spark(local-at,vec2(0.017,0.0030)+0.004*hash(ivec3(i,2,2)));}\n"
    " light+=vec3(0.20,0.26,0.42)*0.30*noise(vec3(local.x*9.0,local.y*22.0,t*1.4))"
    "*exp(-pow((local.y-0.07)/0.055,2.0))*smoothstep(0.46,0.28,abs(local.x));\n"
    " if(open>0.0){vec2 p=(local-vec2(0.0,0.44))/vec2(0.18,0.30);float r=length(p);vec2 way=p/max(r,0.001);"
    "float jag=noise(vec3(way*4.2,floor(t*7.0)*0.37)),fine=1.0-abs(2.0*noise(vec3(way*8.0,floor(t*11.0)*0.53))-1.0);"
    "float rim=open*(0.42+0.85*jag*jag+0.45*pow(fine,3.0)),d=(r-rim)*0.22;"
    "float hole=smoothstep(0.004,-0.004,d);cover=hole*0.98;light*=1.0-hole;"
    "light+=vec3(0.92,0.96,1.0)*2.4*exp(-pow(d/0.008,2.0))+vec3(0.30,0.40,0.85)*0.55*exp(-max(d,0.0)/0.035)*(1.0-hole);"
    "light+=hole*vec3(0.05,0.03,0.12)*noise(vec3(p*3.0,t))*(0.4+r);\n"
    /* The red outline follows a tall arch and breaks up as it flickers. */
    "vec2 a=(local-vec2(0.0,0.45))/vec2(0.34,0.50);float s=pow(dot(a*a,a*a),0.25);vec2 b=normalize(a+0.0001);"
    "float edge=abs(s-0.90-0.13*(noise(vec3(b*5.0,t*2.0))-0.5)-0.10*(noise(vec3(b*17.0,floor(t*9.0)))-0.5))*0.38;"
    "float broken=smoothstep(0.30,0.60,noise(vec3(b*19.0,t*5.0)));"
    "light+=open*broken*vec3(1.0,0.07,0.03)*(1.5*exp(-pow(edge/0.0055,2.0))+0.22*exp(-edge/0.022));\n"
    "for(int i=0;i<6;i++){float k=float(i),w=1.5708+(k-2.5)*0.42+0.10*sin(t*2.0+k),out_=0.98+0.16*sin(t*3.0+k*2.1);"
    "vec2 dir=vec2(cos(w),sin(w)),q=(local-vec2(0.0,0.44))/vec2(0.24,0.36)-dir*out_;"
    "float along=dot(q,dir),across=dot(q,vec2(-dir.y,dir.x));"
    "float wide=0.045+0.05*clamp(0.5-along*2.2,0.0,1.0);"
    "light+=open*vec3(1.0,0.72,0.10)*2.2*exp(-along*along/0.030-across*across/(wide*wide));}}\n"
    " float fade=smoothstep(0.50,0.44,abs(local.x))*smoothstep(1.10,1.04,local.y);"
    " color=vec4(light*level*fade,cover*fade);}\n";

/* Spells and explosions (DUNVIEW.C F0115), with the looks of DM1 Modern. The
 * source bitmap gives the color. power is 1 for an explosion and 2 for one
 * around the eye. */
static const char spell_source[] =
    "#version 330 core\n"
    "in vec2 local;out vec4 color;uniform float seconds,power,level;uniform int kind;uniform vec3 tint;\n"
    DM1_MODERN_VOLUME_NOISE
    "float layers(vec3 p){return 0.52*noise(p)+0.30*noise(p*2.03+7.1)+0.18*noise(p*4.1+3.7);}\n"
    /* A jagged line from the middle, turned by a. x is the distance to it
     * and y the way along it. */
    "vec2 streak(vec2 p,float a,float seed){float c=cos(a),s=sin(a);vec2 q=vec2(c*p.x+s*p.y,c*p.y-s*p.x);"
    "float bend=(noise(vec3(q.x*9.0,seed,seed*3.1))-0.5)*0.30+(noise(vec3(q.x*27.0,seed+5.0,seed))-0.5)*0.12;"
    "return vec2(abs(q.y-bend*smoothstep(0.0,0.16,q.x)),q.x);}\n"
    /* The height of a strand between the contacts of the Vi altar, which lie at
     * 0.8 of the rim. The same as arc_height of dm1_modern_effects.c. */
    "float arc(float x,float seed){float u=x/0.8;return sqrt(max(1.0-u*u,0.0))*((noise(vec3(x*3.2+9.0,seed,1.0))-0.5)*0.42"
    "+(noise(vec3(x*9.0+9.0,seed,4.0))-0.5)*0.28+(noise(vec3(x*27.0+9.0,seed,7.0))-0.5)*0.12);}\n"
    "void main(){float t=seconds,attack=min(power,1.0),around=max(power-1.0,0.0);vec2 p=(local-vec2(0.0,0.5))*2.0;float r=length(p);vec2 way=p/max(r,0.001);"
    "vec3 light=vec3(0.0);float cover=0.0;\n"
    " if(kind==4){"
    /* Fire: a white-hot middle in rolling flames, with soot in a blast. */
    "float roll=layers(vec3(p*mix(3.4,2.3,attack)-vec2(0.0,t*2.6),t*1.5)),lick=layers(vec3(way*2.6,r*2.4-t*3.4));"
    "float edge=mix(0.62,0.80,attack)+(lick-0.5)*0.75+0.16*p.y*(1.0-attack),d=1.0-r/max(edge,0.05)-around*0.72*exp(-r*r*7.0);"
    "float heat=smoothstep(0.0,0.62,d+(roll-0.5)*0.85);"
    "light=vec3(1.0,0.13,0.012)*1.5*heat+vec3(1.0,0.50,0.08)*2.6*heat*heat*heat+vec3(0.9,0.8,0.5)*2.2*pow(heat,9.0);"
    "float soot=attack*smoothstep(0.44,0.62,roll)*smoothstep(0.0,0.25,d);light*=1.0-0.72*soot;"
    "cover=max(smoothstep(0.0,0.30,d)*0.86,0.0);"
    "light+=vec3(1.0,0.20,0.03)*(0.30-0.22*around)*exp(-r*r*3.4);"
    "for(int i=0;i<16;i++){float run=t*(0.9+hash(ivec3(i,1,6)))+hash(ivec3(i,2,6)),life=fract(run);int turn=int(floor(run));"
    "float a=6.2832*hash(ivec3(i,turn,7));vec2 q=p-vec2(cos(a),sin(a))*(0.25+0.65*life)-vec2(0.0,0.14*life);"
    "light+=vec3(1.0,0.42,0.07)*2.4*(1.0-life)*exp(-dot(q,q)/(0.00035*(1.0-0.93*around)));}\n"
    " }else if(kind==5&&power>0.5){"
    /* The lightning of a rebirth: strands from contact to contact. */
    "int beat=int(floor(t*13.0));float flash=0.65+0.35*hash(ivec3(beat,3,9)),on=1.0-smoothstep(0.78,0.81,abs(p.x));"
    "for(int i=0;i<3;i++){float off=abs(p.y-arc(p.x,hash(ivec3(i,beat,11))*50.0)),share=on*(i>0?0.38:1.0),wide=i>0?0.013:0.021;"
    "light+=share*(vec3(0.95,0.95,0.80)*3.4*exp(-off*off/(wide*wide))+tint*1.1*exp(-off/0.06));}"
    "for(int i=0;i<7;i++){float seed=hash(ivec3(i,beat,11))*50.0,a=(0.5+0.8*hash(ivec3(i,beat,4)))*(hash(ivec3(i,beat,6))<0.5?-1.0:1.0);"
    "vec2 b=vec2(cos(a)*(hash(ivec3(i,beat,7))<0.5?-1.0:1.0),sin(a));float x=0.8*(-0.85+1.7*(float(i)+hash(ivec3(i,beat,12)))/7.0);"
    "vec2 q=p-vec2(x,arc(x,hash(ivec3(0,beat,11))*50.0));float along=dot(b,q),far=0.10+0.20*hash(ivec3(i,beat,5)),left=along<0.0?0.0:max(1.0-along/far,0.0);"
    "float off=abs(b.x*q.y-b.y*q.x-(noise(vec3(along*27.0,seed+5.0,seed))-0.5)*0.14*smoothstep(0.0,0.05,along));"
    "light+=left*(vec3(0.95,0.90,0.60)*2.4*exp(-off*off/0.00012)+tint*0.45*exp(-off/0.045));}"
    "vec2 end=vec2(abs(p.x)-0.8,p.y);float e=dot(end,end);"
    "light=light*flash+vec3(1.0,0.9,0.6)*1.5*exp(-e/0.0035)+tint*(0.60*exp(-e/0.045)+0.30*on*exp(-p.y*p.y/0.05));\n"
    " }else if(kind==5){"
    /* Lightning: branches that jump several times a second. */
    "float beat=floor(t*13.0),flash=0.65+0.35*hash(ivec3(int(beat),3,9));"
    "for(int i=0;i<7;i++){float seed=hash(ivec3(i,int(beat),11))*50.0,a=6.2832*(float(i)+0.8*hash(ivec3(i,int(beat),4)))/7.0;"
    "vec2 s=streak(p,a,seed);float far=0.55+0.42*hash(ivec3(i,int(beat),5)),on=smoothstep(-0.02,0.03,s.y)*smoothstep(far,far*0.6,s.y);"
    "float wide=0.013*(1.15-s.y);light+=on*(vec3(0.85,0.92,1.0)*3.4*exp(-pow(s.x/wide,2.0))+tint*0.85*exp(-s.x/0.055));}"
    "light=light*flash+vec3(0.8,0.9,1.0)*2.2*exp(-r*r/0.012)+tint*0.55*exp(-r*r*5.0);cover=0.0;\n"
    " }else if(kind==6||kind==7){"
    /* Magic: a bright heart with wisps, or the sparks of a finished spell. */
    "float curl=layers(vec3(p*3.2+vec2(sin(t*0.9),cos(t*0.8)),t*1.3));"
    "float body=mix(0.60,0.86,attack)*(0.72+0.6*curl),veil=smoothstep(body,body*0.25,r);"
    "light=tint*(veil*curl*mix(2.0,0.75,attack)+0.40*exp(-r*r*4.0))*(1.0-0.55*around);"
    "light+=(1.0-0.85*attack)*mix(tint,vec3(1.0),0.7)*3.0*exp(-r*r/0.020);"
    "int count=kind==7?40:14;for(int i=0;i<count;i++){float run=t*(0.8+0.8*hash(ivec3(i,1,8)))+hash(ivec3(i,2,8)),life=fract(run);int turn=int(floor(run));"
    "float a=6.2832*hash(ivec3(i,turn,3));vec2 q=p-vec2(cos(a),sin(a))*(0.12+0.80*life*sqrt(hash(ivec3(i,turn,4))));"
    "float size=(0.00022+0.0006*hash(ivec3(i,turn,5)))*(1.0-0.93*around);"
    "light+=mix(tint,vec3(1.0),0.55)*2.8*sin(3.1416*life)*exp(-dot(q,q)/size);}\n"
    " }else if(kind==8){"
    /* Slime: a wet lump that wobbles. */
    "float skin=0.56+0.13*noise(vec3(way*1.9,t*1.8))+0.06*noise(vec3(way*5.0,t*2.6)),z2=1.0-r*r/(skin*skin);"
    "cover=smoothstep(0.0,0.06,z2)*0.96;float z=sqrt(max(z2,0.0));"
    "vec3 n=normalize(vec3(p/skin,z)+0.5*(vec3(layers(vec3(p*5.0,t*0.7)),layers(vec3(p*5.0+9.0,t*0.7)),0.5)-0.5));"
    "vec3 lamp=normalize(vec3(0.35,0.55,0.75));float lit=max(dot(n,lamp),0.0),shine=pow(max(dot(n,normalize(lamp+vec3(0,0,1))),0.0),60.0);"
    "light=cover*(tint*vec3(1.0,0.86,0.62)*(0.05+0.42*lit+0.10*pow(1.0-z,2.0))+vec3(1.0,0.8,0.55)*0.85*shine);\n"
    " }else{"
    /* Poison and smoke: thick slow clouds in the torch light. */
    "float puff=layers(vec3(p*2.4+vec2(0.15*sin(t*0.5),-t*0.28),t*0.33)),fine=layers(vec3(p*6.0-vec2(0.0,t*0.5),t*0.5+4.0));"
    "float body=1.0-r/0.92+(puff-0.5)*1.7+(fine-0.5)*0.5;cover=smoothstep(0.05,0.85,body)*(kind==9?0.80:0.88);"
    "float up=layers(vec3((p+vec2(0.10,0.13))*2.4+vec2(0.15*sin(t*0.5),-t*0.28),t*0.33)),shade=clamp(0.42+2.6*(puff-up),0.06,1.0);"
    "light=cover*tint*vec3(1.0,0.84,0.62)*(0.22+1.15*shade)*(0.65+0.7*fine);"
    "if(kind==9)light+=tint*0.10*cover*pow(fine,2.0);}\n"
    " float fade=smoothstep(1.0,kind==5&&power>0.5?0.88:0.80,r);color=vec4(light*level*fade,cover*fade);}\n";

/* The temporal pass must not carry an old flame along with the wall. */
static const char motion_line[] =
    "layout(location=1) out vec4 motion;\n";

int csb_v22_gl_volume_kind(int creature_type)
{
    /* DUNGEON.C G0243 for CSB. */
    switch (creature_type) {
    case 8: return CSB_V22_VOLUME_RIFT;
    case 11: return CSB_V22_VOLUME_FLAME;
    case 19: return CSB_V22_VOLUME_SHROUD;
    default: return -1;
    }
}

static GLuint compile(GLenum type, const char *source, int second)
{
    /* Insert the second output after the version line and end main with it. */
    const char *parts[5] = {source, "", "", "", ""};
    GLint lengths[5] = {-1, 0, 0, 0, 0}, ok = 0;
    GLuint shader = glCreateShader(type);
    if (second) {
        const char *body = strchr(source, '\n') + 1;
        lengths[0] = (GLint)(body - source);
        parts[1] = motion_line; lengths[1] = -1;
        parts[2] = "#define main volume_main\n"; lengths[2] = -1;
        parts[3] = body; lengths[3] = -1;
        parts[4] = "\n#undef main\nvoid main(){volume_main();motion=vec4(0.0);"
                   "if(max(max(color.r,color.g),max(color.b,color.a))<0.002)discard;}\n";
        lengths[4] = -1;
    }
    glShaderSource(shader, 5, parts, lengths);
    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024] = "";
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "CSB volume shader: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

static GLuint link(const char *fragment_source)
{
    GLuint vertex = compile(GL_VERTEX_SHADER, vertex_source, 0);
    GLuint fragment = vertex ? compile(GL_FRAGMENT_SHADER, fragment_source, 1) : 0;
    GLuint program = 0;
    if (fragment) {
        GLint ok = 0;
        program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glBindFragDataLocation(program, 0, "color");
        glLinkProgram(program);
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok) { glDeleteProgram(program); program = 0; }
    }
    if (vertex) glDeleteShader(vertex);
    if (fragment) glDeleteShader(fragment);
    return program;
}

int csb_v22_gl_volume_programs(unsigned int programs[3])
{
    programs[0] = csb_v22_gl_api_load() ? link(volume_fragment_shader) : 0;
    programs[1] = programs[0] ? link(rift_source) : 0;
    programs[2] = programs[1] ? link(spell_source) : 0;
    if (programs[2]) return 1;
    for (int i = 0; i < 2; ++i) {
        if (programs[i]) glDeleteProgram(programs[i]);
        programs[i] = 0;
    }
    return 0;
}

void csb_v22_gl_volume_draw(const unsigned int programs[3],
                            const CSB_V22_GLVolume *volumes, int count,
                            const float view_projection[16], const float jitter[2])
{
    int order[CSB_V22_GL_MAX_VOLUMES];
    if (count > CSB_V22_GL_MAX_VOLUMES) count = CSB_V22_GL_MAX_VOLUMES;
    /* Far to near. */
    for (int i = 0; i < count; ++i) {
        int at = i;
        for (; at > 0 && volumes[order[at - 1]].foot[2] > volumes[i].foot[2]; --at)
            order[at] = order[at - 1];
        order[at] = i;
    }
    for (int i = 0; i < count; ++i) {
        const CSB_V22_GLVolume *v = &volumes[order[i]];
        const GLuint program = programs[v->kind >= CSB_V22_VOLUME_FIRE ? 2 :
                                        v->kind != CSB_V22_VOLUME_FLAME];
#define AT(name) glGetUniformLocation(program, name)
        glUseProgram(program);
        glUniformMatrix4fv(AT("view_projection"), 1, GL_FALSE, view_projection);
        glUniform2fv(AT("jitter_ndc"), 1, jitter);
        glUniform3fv(AT("foot"), 1, v->foot);
        glUniform1f(AT("height"), v->height);
        glUniform1i(AT("kind"), v->kind);
        glUniform1i(AT("layer"), -1);
        /* A sampler of its own type may not share a unit with the 2D maps. */
        glUniform1i(AT("spriteMaps"), 15);
        glUniform1f(AT("seconds"), v->seconds);
        glUniform1f(AT("attack"), v->attack);
        glUniform1f(AT("power"), v->attack);
        glUniform1f(AT("level"), v->strength);
        glUniform3f(AT("jaws"), v->mouth, v->aim[0], v->aim[1]);
        glUniform3fv(AT("tint"), 1, v->color);
#undef AT
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
}
