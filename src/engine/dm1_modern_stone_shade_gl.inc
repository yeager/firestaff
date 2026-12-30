 /* Four kinds of stone share one array: wall, floor, ceiling and plain
  * rock for close-ups. Even layers hold pigment and height, odd layers hold
  * slopes, roughness and occlusion. */
 "const float stoneDepth=0.0625,stoneTile=1.5;\n"
 /* ReDMCSB DUNVIEW.C G0163 frames for D1C, D2C and D3C are 160, 104 and 76
  * pixels wide. They fit a pinhole 1.3125 cells behind the party with a
  * focal length of 290 source pixels. Their top and bottom edges converge
  * at rows 40.4 and 37.1. Placing the stone with that camera keeps four
  * courses on every wall, as in the original graphics. */
 "const float stoneBack=1.3125,stoneFocal=290.0,stoneTopRow=40.4,stoneFootRow=37.1;\n"
 "const float stoneRoof=0.1965,stoneGround=-0.518;\n"
 "uniform vec4 stoneView; uniform vec4 stoneCells[32]; uniform vec4 stonePits[32]; uniform vec2 cameraForward;\n"
 "float stoneCeilingAt(float z){return stoneTopRow-stoneRoof*stoneFocal/z;}\n"
 "float stoneFloorAt(float z){return stoneFootRow-stoneGround*stoneFocal/z;}\n"
 "bool stoneSolid(ivec2 c){\n"
 " if(any(lessThan(c,ivec2(0)))||any(greaterThanEqual(c,ivec2(32))))return true;\n"
 " return (int(stoneCells[c.y][c.x/8]+0.5)&(1<<(c.x%8)))!=0;}\n"
 /* Follow one screen column through the grid. The corridor behind the
  * party is open. Returns the distance and the normal of the first wall. */
 "float stoneWall(float x,out vec2 normal){\n"
 " vec2 right=vec2(-cameraForward.y,cameraForward.x),dir=cameraForward+right*x/stoneFocal;\n"
 " vec2 eye=cameraXZ-cameraForward*stoneBack;\n"
 " float start=min((stoneBack-0.5)*1.001,0.4995*stoneFocal/max(abs(x),0.001));\n"
 " vec2 p=eye+dir*start;ivec2 cell=ivec2(floor(p)),way=ivec2(dir.x<0.0?-1:1,dir.y<0.0?-1:1);\n"
 " vec2 inv=1.0/max(abs(dir),vec2(0.000001));\n"
 " vec2 next=start+vec2(way.x>0?float(cell.x+1)-p.x:p.x-float(cell.x),\n"
 "                      way.y>0?float(cell.y+1)-p.y:p.y-float(cell.y))*inv;\n"
 " for(int i=0;i<24;i++){float z;\n"
 "  if(next.x<next.y){z=next.x;next.x+=inv.x;cell.x+=way.x;normal=vec2(-way.x,0);}\n"
 "  else{z=next.y;next.y+=inv.y;cell.y+=way.y;normal=vec2(0,-way.y);}\n"
 "  if(stoneSolid(cell))return z;}\n"
 " normal=-cameraForward;return 40.0;}\n"
 "struct StonePlace{int kind;vec3 at,n,t,b,ray;vec2 uv,gx,gy;float far;};\n"
 /* Kind is 0 wall, 1 floor or 2 ceiling, or -1 to find it from the grid. */
 "StonePlace stonePlace(vec2 screen,int kind){StonePlace s;\n"
 " vec2 at=(screen-stoneView.xy)/stoneView.z;float x=at.x,row=at.y;\n"
 " vec2 wall=vec2(0);float z=0.0;\n"
 " if(kind<=0){z=stoneWall(x,wall);\n"
 "  float miss=max(stoneCeilingAt(z)-row,row-stoneFloorAt(z));\n"
 "  if(kind<0)kind=miss<=0.0?0:row<0.5*(stoneTopRow+stoneFootRow)?2:1;\n"
 /* The painted outline can differ from the projection by a few pixels.
  * Continue the neighbouring wall that covers this row. */
 "  else if(miss>3.0){float best=miss,chosen=0.0;for(int i=1;i<=6;i++)for(int side=-1;side<=1;side+=2){vec2 n;\n"
 "   float other=stoneWall(x+float(side*i)*1.7,n),gap=max(stoneCeilingAt(other)-row,row-stoneFloorAt(other));\n"
 /* Prefer the farthest wall that covers the row. */
 "   if(gap<=1.0?(best>1.0||other>chosen):gap<best){best=gap;chosen=other;wall=n;z=other;\n"
 "    if(abs(dot(n,cameraForward))<0.5){\n"
 "     float lateral=(x+float(side*i)*1.7)*other/stoneFocal;\n"
 "     z=x*lateral>0.0?clamp(lateral*stoneFocal/x,0.3,40.0):other;}}}}\n"
 " }\n"
 " vec2 right=vec2(-cameraForward.y,cameraForward.x);float h=0.5*(stoneTopRow+stoneFootRow);\n"
 " if(kind==1){h=stoneFootRow;z=-stoneGround*stoneFocal/max(row-h,1.0);}\n"
 " if(kind==2){h=stoneTopRow;z=stoneRoof*stoneFocal/max(h-row,0.4);}\n"
 " s.far=z;s.kind=kind;\n"
 " vec2 ground=cameraXZ+cameraForward*(z-stoneBack)+right*(x*z/stoneFocal);\n"
 " float height=kind==1?stoneGround:kind==2?stoneRoof:mix(stoneGround,stoneRoof,\n"
 "  clamp((stoneFloorAt(z)-row)/(stoneFloorAt(z)-stoneCeilingAt(z)),0.0,1.0));\n"
 " s.at=vec3(ground.x,height,ground.y);\n"
 " s.n=kind==1?vec3(0,1,0):kind==2?vec3(0,-1,0):vec3(wall.x,0,wall.y);\n"
 " s.t=abs(s.n.x)>0.5?vec3(0,0,1):vec3(1,0,0);s.b=kind>0?vec3(0,0,1):vec3(0,1,0);\n"
 " float rise=kind==0?0.75/(stoneRoof-stoneGround):1.0;\n"
 " vec3 from=vec3(0,kind==0?stoneGround:0.0,0);\n"
 " s.uv=vec2(dot(s.at,s.t),dot(s.at-from,s.b)*rise)/stoneTile;\n"
 " s.ray=vec3(cameraForward.x,0,cameraForward.y)+vec3(right.x,0,right.y)*x/stoneFocal+vec3(0,(h-row)/stoneFocal,0);\n"
 /* Exact footprint of one output pixel, also at the corners. */
 " float facing=dot(s.n,s.ray);facing=facing<0.0?min(facing,-0.004):max(facing,0.004);\n"
 " vec3 dx=vec3(right.x,0,right.y)/(stoneFocal*stoneView.z),dy=vec3(0,1.0/(stoneFocal*stoneView.z),0);\n"
 " dx=(dx-s.ray*(dot(s.n,dx)/facing))*z;dy=(dy-s.ray*(dot(s.n,dy)/facing))*z;\n"
 " s.gx=vec2(dot(dx,s.t),dot(dx,s.b)*rise)/stoneTile;s.gy=vec2(dot(dy,s.t),dot(dy,s.b)*rise)/stoneTile;\n"
 " return s;}\n"
 /* An open pit in a side band. Follow the ray from the floor plane to the
  * wall of the shaft. The walls fade with the drop. */
 "void stonePit(inout StonePlace s){\n"
 " ivec2 c=ivec2(floor(s.at.xz));\n"
 " if(any(lessThan(c,ivec2(0)))||any(greaterThanEqual(c,ivec2(32)))||\n"
 "    (int(stonePits[c.y][c.x/8]+0.5)&(1<<(c.x%8)))==0)return;\n"
 " vec2 d=s.ray.xz,to=vec2(d.x>0.0?float(c.x+1)-s.at.x:s.at.x-float(c.x),\n"
 "  d.y>0.0?float(c.y+1)-s.at.z:s.at.z-float(c.y))/max(abs(d),vec2(0.00001));\n"
 " float along=min(to.x,to.y),drop=-s.ray.y*along;\n"
 " s.kind=0;s.n=to.x<to.y?vec3(-sign(d.x),0,0):vec3(0,0,-sign(d.y));\n"
 " s.t=abs(s.n.x)>0.5?vec3(0,0,1):vec3(1,0,0);s.b=vec3(0,1,0);\n"
 " s.at+=vec3(d.x*along,-drop,d.y*along);s.far+=along;\n"
 " s.uv=vec2(dot(s.at,s.t),(s.at.y-stoneGround)*0.75/(stoneRoof-stoneGround))/stoneTile;\n"
 " float pixel=s.far/(stoneFocal*stoneView.z*stoneTile);s.gx=vec2(pixel,0);s.gy=vec2(0,pixel);\n"
 " s.far+=drop*5.0;}\n"
  /* The relief needs many height samples. One level between the two axes of
  * the footprint avoids an anisotropic lookup for each of them. */
 "float stoneLevel(vec2 gx,vec2 gy){float size=float(textureSize(stoneMaps,0).x);\n"
 " return max(0.25*log2(max(dot(gx,gx),1e-12)*max(dot(gy,gy),1e-12))+log2(size),0.0);}\n"
 "float stoneHeight(vec2 uv,float layer,float level){return textureLod(stoneMaps,vec3(uv,layer),level).a;}\n"
 /* Walk the view ray down into the relief. `into` is the UV travelled
  * from the highest to the lowest point. */
 "vec2 stoneTrace(vec2 uv,vec2 into,float layer,float level,out float reached){\n"
 " float previousGap=0.0,previous=0.0;reached=1.0;\n"
 " for(int i=0;i<=10;i++){float d=float(i)/10.0;\n"
 "  float gap=d-(1.0-stoneHeight(uv+into*d,layer,level));\n"
 "  if(gap>=0.0){float low=previous,high=d,under=previousGap,over=gap;\n"
 /* Long steps find the interval. Two secant steps find the depth. */
 "   for(int k=0;k<2&&i>0;k++){d=mix(low,high,clamp(-under/(over-under+0.00001),0.0,1.0));\n"
 "    gap=d-(1.0-stoneHeight(uv+into*d,layer,level));if(gap<0.0){low=d;under=gap;}else{high=d;over=gap;}}\n"
 "   if(i>0)d=mix(low,high,clamp(-under/(over-under+0.00001),0.0,1.0));\n"
 "   reached=1.0-d;return uv+into*d;}\n"
 "  previousGap=gap;previous=d;}\n"
 " reached=0.0;return uv+into;}\n"
 /* Soft shadow inside the relief along the direction of the lamp. */
 "float stoneShadow(vec2 uv,float height,vec3 light,float layer,float level){\n"
 " float rise=max(light.z,0.08),lit=1.0;vec2 across=light.xy*(stoneDepth/stoneTile/rise);\n"
 " float reach=1.0-height;\n"
 " if(length(across)*reach>0.09)across*=0.09/(length(across)*reach);\n"
 " for(int i=1;i<=6;i++){float d=reach*float(i)/6.0;\n"
 "  float block=stoneHeight(uv+across*d,layer,level)-(height+d);\n"
 "  lit=min(lit,1.0-smoothstep(0.02,0.16,block*(1.4-0.167*float(i))));}\n"
 " return lit;}\n"
