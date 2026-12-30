/* Creatures without a solid surface: the Black Flame and the Materializer.
 *
 * Each one is a small volume of fire or drifting embers. The shader walks
 * through it from front to back and returns premultiplied light plus how much
 * of the background it covers. The volume uses its own space: x across the
 * picture, y up from the feet, z toward the camera, all in body heights. */
#include "dm1_modern_creature_volume_shader.h"

static const char volume_vertex_shader[]=
 "#version 330 core\n"
 "uniform vec3 foot;uniform vec2 size,cameraXZ,cameraForward,jitterClip;uniform vec4 stoneWarp;\n"
 "uniform float tanHalf,aspect;out vec2 local;\n"
 "void main(){vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1);\n"
 " local=vec2((2.0*q.x-1.0)*size.x,q.y*1.24-0.14);\n"
 " vec2 side=vec2(-cameraForward.y,cameraForward.x);\n"
 " vec2 d=foot.xz-cameraXZ;float f=dot(d,cameraForward),right=dot(d,side)+local.x*size.y,y=foot.y+local.y*size.y;\n"
 " if(stoneWarp.x>0.0){float z=f+stoneWarp.y;f=z*stoneWarp.x;\n"
 "  y=mix(z*stoneWarp.z-0.518,z*stoneWarp.w+0.1965,y+0.5);}\n"
 " gl_Position=vec4(right/tanHalf+jitterClip.x*f,y*aspect/tanHalf+jitterClip.y*f,f*1.001564-0.100078,f);}\n";

static int creature_volume(const Dm1ModernPrimitive *p){
 return p->kind!=DM1_MODERN_CREATURE||!p->sourceCreatureMesh||p->sourceItemMesh?-1:
        p->sourceCreatureType==11?0:p->sourceCreatureType==19?1:-1;
}

/* Runs after the opaque scene, from far to near. The volumes only add to the
 * linear colour, so the wall behind keeps its depth, normal and motion. */
static int draw_volumes(GlState *s,const Dm1ModernScene *scene,const Dm1ModernCamera *camera){
 GlApi *g=&s->gl;
 struct { Dm1ModernPrimitive p; float depth; int layer; } found[DM1_MODERN_PRIMITIVE_CAPACITY],swap;
 const float forwardX=cosf(camera->yawRadians),forwardZ=sinf(camera->yawRadians);
 int count=0;
 if(!stone_maps_active(s,scene))return 1;
 for(int i=0;i<scene->primitiveCount;i++){
  if(creature_volume(&scene->primitives[i])<0)continue;
  found[count].p=scene->primitives[i];
  take_body(64.0f,&found[count].p);
  if(!stone_side_view(s,scene))stand_on_stone(camera,64.0f,&found[count].p);
  found[count].depth=(found[count].p.x-camera->x)*forwardX+(found[count].p.z-camera->z)*forwardZ;
  found[count].layer=scene->primitives[i].sourceVisibility.rgba8?i:-1;
  for(int k=count++;k>0&&found[k].depth>found[k-1].depth;k--){
   swap=found[k];found[k]=found[k-1];found[k-1]=swap;
  }
 }
 if(!count)return 1;
 if(!s->volumeProgram)s->volumeProgram=link_program(g,volume_vertex_shader,"",volume_fragment_shader);
 if(!s->volumeProgram)return 0;
 const GLenum targets[4]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1,
                          GL_COLOR_ATTACHMENT2,GL_COLOR_ATTACHMENT3};
 g->DrawBuffers(1,targets);
 g->UseProgram(s->volumeProgram);
 g->Enable(GL_BLEND);g->BlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);g->DepthMask(GL_FALSE);
 stone_warp_uniform(s,scene,s->volumeProgram);
 uniform2(g,s->volumeProgram,"cameraXZ",camera->x,camera->z);
 uniform2(g,s->volumeProgram,"cameraForward",forwardX,forwardZ);
 uniform2(g,s->volumeProgram,"jitterClip",2.0f*camera->jitterX/s->width,
          -2.0f*camera->jitterY/s->height);
 uniform2(g,s->volumeProgram,"viewportSize",(float)s->width,(float)s->height);
 uniform1(g,s->volumeProgram,"tanHalf",tanf(camera->fieldOfViewRadians*0.5f));
 uniform1(g,s->volumeProgram,"aspect",(float)s->width/s->height);
 uniform_integer(g,s->volumeProgram,"spriteMaps",6);
 for(int i=0;i<count;i++){
  const Dm1ModernPrimitive *p=&found[i].p;
  const int kind=creature_volume(p);
  const float foot[3]={p->x,p->y-0.5f*p->height,p->z};
  /* The blow only makes the flame's graphic taller. Keep the resting size. */
  const float height=p->width*(kind?84.0f:88.0f)/64.0f;
  uniform3(g,s->volumeProgram,"foot",foot);
  uniform2(g,s->volumeProgram,"size",0.5f,height);
  uniform_integer(g,s->volumeProgram,"kind",kind);
  uniform_integer(g,s->volumeProgram,"layer",found[i].layer);
  /* The phase advances 1.3 a second without a jump at each turn. */
  uniform1(g,s->volumeProgram,"seconds",p->creaturePhase/1.3f);
  uniform1(g,s->volumeProgram,"attack",fminf(1.0f,fmaxf(0.0f,p->creatureAttack)));
  uniform1(g,s->volumeProgram,"level",1.0f);
  g->DrawArrays(GL_TRIANGLE_STRIP,0,4);
 }
 g->DepthMask(GL_TRUE);g->Disable(GL_BLEND);
 g->DrawBuffers(4,targets);
 g->UseProgram(s->program);
 return 1;
}
