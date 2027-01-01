 /* Real depth behind a wall face: the niches of G0192 and flights of stairs
  * (ReDMCSB DUNVIEW.C F0104, F0107). DM1 and CSB Modern share this file.
  *
  * Room space has x along the face from 0 to 1, y from the floor at 0 to the
  * ceiling at 1 and z into the wall, all in squares except y. Kind 1 is the
  * square alcove, 2 the Vi altar, 3 the arched alcove, 4 stairs up and
  * 5 stairs down. The sizes come from the D1C graphics. */
 "const float roomTall=0.7145,roomDeep=0.36,roomFrame=0.028;\n"
 "struct Room{float t;vec3 at,n;int part;float open,base,row;vec3 fire;};\n"
 /* Parts: 0 smooth wall, 1 tread or shelf, 2 riser, 3 timber, 4 sloping roof,
  * 5 dressed stone, 6 a hot contact, 7 bronze, -1 plain wall beside the room. */
 /* Distance outside the opening, negative inside. */
 "float roomEdge(int kind,vec2 p){p.x=abs(p.x-0.5);\n"
 " if(kind>=4)return p.x-0.44;\n"
 " float low=0.262-p.y;\n"
 " if(kind==1)return max(max(p.x-0.281,low),p.y-0.757);\n"
 " if(kind==2)return max(max(p.x-0.265,low),max(0.66*p.x+0.75*p.y-0.535,p.y-0.70));\n"
 " vec2 q=vec2(p.x,max(p.y-0.53,0.0)*1.15);return max(length(q)-0.262,low);}\n"
 "void roomWall(inout Room r,vec3 o,vec3 d,float wall){\n"
 " if(abs(d.x)<0.00001)return;float t=(wall-o.x)/d.x;\n"
 " if(t>0.0&&t<r.t){r.t=t;r.n=vec3(-sign(d.x),0,0);r.part=0;}}\n"
 /* A timber rail runs with the steps, so it is a box in sheared space. */
 "void roomRail(inout Room r,vec3 o,vec3 d,float slope,vec3 low,vec3 high){\n"
 " o.y-=slope*o.z;d.y-=slope*d.z;vec3 inv=1.0/mix(d,vec3(0.00001),lessThan(abs(d),vec3(0.00001)));\n"
 " vec3 a=(low-o)*inv,b=(high-o)*inv,near=min(a,b),away=max(a,b);\n"
 " float t=max(near.x,max(near.y,near.z));if(t>=min(away.x,min(away.y,away.z))||t<=0.0||t>=r.t)return;\n"
 " r.t=t;r.part=3;r.n=t==near.x?vec3(-sign(d.x),0,0):t==near.y?vec3(0,-sign(d.y),slope*sign(d.y)):vec3(0,0,-1);}\n"
 "void roomBall(inout Room r,vec3 o,vec3 d,vec3 middle,vec3 size,int part){vec3 p=(o-middle)/size,q=d/size;\n"
 " float a=dot(q,q),b=dot(p,q),c=dot(p,p)-1.0,root=b*b-a*c;if(root<0.0)return;float t=(-b-sqrt(root))/a;if(t<0.0||t>=r.t)return;\n"
 " r.t=t;r.part=part;vec3 at=p+q*t;r.n=normalize(at/(size*vec3(1,roomTall,1)));r.row=0.5+0.5*at.y;r.open=1.0;}\n"
 /* The joint around dressed stone. It hides the cut against the relief of the
  * wall. */
 "float roomJoint(float edge){return mix(mix(0.45,0.16,smoothstep(0.0,0.003,edge)),1.0,smoothstep(0.004,0.0105,edge));}\n"
 /* The Vi altar has a stone tablet with its rune. */
 "bool roomTablet(inout Room r,vec2 p){float y=(p.y-0.62)/0.137,x=abs(p.x-0.5),beside=min((1.0-y)*0.137,mix(0.094,0.122,y)-x),edge=min(y*0.137,beside);\n"
 " if(edge<0.0)return false;r.t=0.0;r.part=5;r.base=mix(1.0,1.12,smoothstep(0.004,0.012,edge))*roomJoint(beside);\n"
 " float wave=0.007*sin((p.x-0.5)*85.0),line=min(abs(p.y-0.704-wave),abs(p.y-0.674-wave));\n"
 " r.base*=mix(1.0,0.22,(1.0-smoothstep(0.004,0.008,line))*(1.0-smoothstep(0.036,0.042,x)));return true;}\n"
 /* Follow a ray that enters the face at o, with d.z above 0. */
 "Room roomTrace(int kind,vec3 o,vec3 d){Room r;r.t=1.0e6;r.at=o;r.n=vec3(0,0,-1);r.part=-1;r.open=1.0;r.base=1.0;r.row=0.0;r.fire=vec3(0);\n"
 " if(kind==2&&roomTablet(r,o.xy))return r;\n"
 " float edge=roomEdge(kind,o.xy);\n"
 " if(edge>0.0){if(kind<4&&edge<roomFrame){r.t=0.0;r.part=5;r.base=roomJoint(roomFrame-edge);}return r;}\n"
 " if(kind<4){r.t=(roomDeep-o.z)/d.z;r.part=0;\n"
 "  if(d.y<0.0){float t=(0.262-o.y)/d.y;if(t<r.t){r.t=t;r.n=vec3(0,1,0);r.part=1;}}\n"
 "  float half_=kind==1?0.281:kind==2?0.265:0.262;\n"
 "  roomWall(r,o,d,0.5-half_);roomWall(r,o,d,0.5+half_);\n"
 "  if(kind==1){if(d.y>0.0){float t=(0.757-o.y)/d.y;if(t<r.t){r.t=t;r.n=vec3(0,-1,0);r.part=4;}}}\n"
 "  else if(kind==2){if(d.y>0.0){float t=(0.70-o.y)/d.y;if(t<r.t){r.t=t;r.n=vec3(0,-1,0);r.part=4;}}\n"
 "   for(int side=-1;side<=1;side+=2){vec2 f=vec2(0.66*float(side),0.75);float move=dot(f,d.xy);\n"
 "    if(move>0.0){float t=(0.535-dot(f,o.xy-vec2(0.5,0)))/move;if(t<r.t){r.t=t;r.n=-normalize(vec3(f.x,f.y/roomTall,0));r.part=4;}}}}\n"
 "  else{vec3 p=o+d*r.t;\n"
 "   if(p.y>0.53&&length(vec2(p.x-0.5,(p.y-0.53)*1.15))>0.262){\n"
 "    vec2 q=vec2(o.x-0.5,(o.y-0.53)*1.15),v=vec2(d.x,d.y*1.15);float a=dot(v,v),b=dot(q,v),c=dot(q,q)-0.262*0.262;\n"
 "    r.t=(-b+sqrt(max(b*b-a*c,0.0)))/max(a,0.000001);p=o+d*r.t;r.part=4;\n"
 "    r.n=-normalize(vec3(p.x-0.5,(p.y-0.53)*1.3225/roomTall,0));}}\n"
 /* Two bronze arms reach in from the sides with a hot contact at each end.
  * The lightning of a rebirth jumps between them. */
 "  if(kind==2)for(int side=-1;side<=1;side+=2){vec3 c=vec3(0.5+0.193*float(side),0.415,0.15),arm=vec3(float(side),0,0);\n"
 "   roomBall(r,o,d,c+0.072*arm,vec3(0.010,0.040,0.028),7);roomBall(r,o,d,c+0.040*arm,vec3(0.040,0.0140,0.0100),7);\n"
 "   roomBall(r,o,d,c+0.016*arm,vec3(0.006,0.0245,0.0175),7);roomBall(r,o,d,c,vec3(0.0155,0.0217,0.0155),6);\n"
 "   vec3 away=(o+d*r.t-c)*vec3(1,roomTall,1);r.fire+=vec3(1.0,0.46,0.13)*0.0026/(dot(away,away)+0.004);}\n"
 "  r.at=o+d*r.t;if(r.part>5){return r;}\n"
 "  float near=-roomEdge(kind,r.at.xy),back=roomDeep-r.at.z;\n"
 "  float corner=abs(r.n.z)>0.5?near:min(back,r.part==1?0.281-abs(r.at.x-0.5):min(r.at.y-0.262,1.0));\n"
 "  r.open=(0.30+0.70*smoothstep(-0.01,0.13,corner))*mix(1.0,0.62,clamp(r.at.z/roomDeep,0.0,1.0));return r;}\n"
 /* Stairs. Eight steps climb one square. The flight down is less steep, so
  * its first treads show from the next square. */
 " bool up=kind==4;float w=up?0.125:0.20,h=up?0.125:0.036,slope=up?h/w:-h/w,first=up?0.03:0.0;\n"
 " roomWall(r,o,d,0.06);roomWall(r,o,d,0.94);\n"
 " float over=d.y-slope*d.z;if(over>0.0){float t=(1.0-o.y+slope*o.z)/over;\n"
 "  if(t<r.t){r.t=t;r.n=normalize(vec3(0,-1.0/roomTall,slope));r.part=4;}}\n"
 " for(int i=0;i<20;i++){float z=first+w*float(i),rise=up?h*float(i+1):-h*float(i+1);\n"
 "  float t=(z-o.z)/d.z;if(t>r.t)break;\n"
 "  float y=o.y+d.y*t;\n"
 "  if(up&&t>=0.0&&y<rise){r.t=t;r.n=vec3(0,0,-1);r.part=2;r.row=float(i)+clamp((y-rise+h)/h,0.0,0.999);break;}\n"
 "  if(d.y<0.0){float s=(rise-o.y)/d.y;if(s>=max(t,0.0)&&s<=(z+w-o.z)/d.z){if(s<r.t){r.t=s;r.n=vec3(0,1,0);r.part=1;r.row=float(i);}break;}}}\n"
 " float rail=up?0.36:0.46;\n"
 " for(int side=0;side<2;side++){float x=side==0?0.085:0.875;\n"
 "  roomRail(r,o,d,slope,vec3(x,rail,0.02),vec3(x+0.038,rail+0.07,3.0));\n"
 "  roomRail(r,o,d,0.0,vec3(x-0.005,up?0.0:-0.05,0.02),vec3(x+0.045,rail+0.10,0.075));}\n"
 " float end=up?2.5:3.8;if(r.t>end/d.z){r.t=end/d.z;r.n=vec3(0,0,-1);r.part=0;r.base=0.0;}\n"
 " r.at=o+d*r.t;float line=r.at.y-slope*r.at.z;\n"
 " float step_=fract((r.at.z-first)/w);\n"
 " if(r.part==2){float f=fract(r.row);r.open=0.45+0.55*smoothstep(0.0,0.35,f);\n"
 /* The tread sticks out over its riser as a dressed lip with a shadow. */
 "  if(f>0.80){r.part=5;r.base=1.45;r.n=normalize(vec3(0,0.9*smoothstep(0.86,1.0,f)-0.25*(1.0-smoothstep(0.80,0.86,f)),-1));}\n"
 "  else r.base=0.95*(0.28+0.72*smoothstep(0.0,0.42,0.80-f));}\n"
 " else if(r.part==1){float f=up?1.0-step_:step_;r.open=0.40+0.60*smoothstep(0.0,0.5,f);r.base=1.0+0.35*smoothstep(0.86,0.97,f);\n"
 "  if(!up){r.base=mix(0.55,1.0,f);if(f>0.80){r.base=1.7;r.part=5;}}}\n"
 " else if(r.part==0){r.open=0.35+0.65*smoothstep(-0.10,0.35,line);\n"
 "  float under=rail-line;r.open*=1.0-0.45*smoothstep(-0.02,0.02,under)*(1.0-smoothstep(0.02,0.16,under));}\n"
 " else if(r.part==3)r.row=line;\n"
 " if(r.part<3||r.part==4){float side=min(r.at.x-0.06,0.94-r.at.x);if(abs(r.n.x)<0.5)r.open*=0.55+0.45*smoothstep(0.0,0.10,side);}\n"
 " r.base*=exp((up?-0.95:-0.62)*max(r.at.z,0.0));return r;}\n"
 /* How much of the lamp reaches a point through the opening of the face. The
  * stone around the point returns a part of what it catches. */
 "float roomLit(int kind,vec3 p,vec3 lamp){if(p.z<=0.0)return 1.0;float bounce=kind>=4?0.30:0.20;if(lamp.z>=-0.02)return bounce;\n"
 " vec2 q=p.xy+(lamp.xy-p.xy)*(p.z/(p.z-lamp.z));float soft=0.012+0.16*p.z;\n"
 " float lit=1.0-smoothstep(-soft,soft,roomEdge(kind,q));\n"
 " if(kind>=4)lit*=1.0-smoothstep(1.0-soft,1.0+soft,q.y);return mix(bounce,1.0,lit);}\n"
