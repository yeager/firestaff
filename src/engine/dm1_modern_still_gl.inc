/* Keep the finished dungeon while the party stands still.
 *
 * Walls, floors, ceilings and doors take most of the time of a frame, yet
 * they only change when the party moves, the light changes or a door opens.
 * Draw them once into their own targets, one per step of the temporal
 * jitter. Later frames copy those pixels back with their depth, and the
 * scene pass then draws only the creatures and items. Covering the stone
 * with the depth test is not enough: the scene shader can discard, so a
 * graphics card may shade every pixel before it rejects it.
 *
 * The shadow of a creature moves over still stone. A second color holds the
 * dungeon with the party light's direct part taken away, as if everything
 * were in a mesh shadow. The copy blends the two by the current shadow.
 * Carved stone is linear in that part, so the result is the same. Other
 * surfaces have a luminance correction and can differ slightly inside the
 * soft edge of a shadow. */
enum { STILL_VIEWS=8,STILL_WAIT=4 };
static const size_t STILL_BYTES=(size_t)256<<20;

static const char still_fragment_shader[]=
 "#version 330 core\n"
 "layout(location=0) out vec4 hdrColor; layout(location=1) out uint materialId;\n"
 "layout(location=2) out vec4 worldNormal; layout(location=3) out vec2 motionVelocity;\n"
 "uniform sampler2D stillColor,stillShadowed,stillNormal,stillDepth; uniform usampler2D stillMaterial;\n"
 "uniform samplerCubeShadow meshDepth; uniform int meshShadows; uniform vec3 pointPosition;\n"
 "uniform float pointShadowSoftness,tanHalf,aspect;\n"
 "uniform vec2 cameraXZ,cameraForward,jitterClip;\n"
 "uniform vec2 previousCameraXZ,previousCameraForward,viewportSize,previousJitter;\n"
 DM1_MODERN_MESH_VISIBILITY
 "void main(){ivec2 p=ivec2(gl_FragCoord.xy);float depth=texelFetch(stillDepth,p,0).r;\n"
 " if(depth>=1.0)discard;\n"
 " gl_FragDepth=depth;hdrColor=texelFetch(stillColor,p,0);\n"
 " worldNormal=texelFetch(stillNormal,p,0);materialId=texelFetch(stillMaterial,p,0).r;\n"
 /* Undo the projection of the scene's vertex shader. */
 " float f=0.100078/(2.001564-2.0*depth);\n"
 " vec2 at=(2.0*gl_FragCoord.xy/viewportSize-1.0-jitterClip)*f*tanHalf;\n"
 " vec2 ground=cameraXZ+cameraForward*f+vec2(-cameraForward.y,cameraForward.x)*at.x;\n"
 " vec3 vPreviousPosition=vec3(ground.x,at.y/aspect,ground.y);\n"
 " if(meshShadows!=0){vec4 dark=texelFetch(stillShadowed,p,0);vec3 seat=vec3(cameraXZ.x,0.0,cameraXZ.y);\n"
 "  vec3 d=seat+(vPreviousPosition-seat)*dark.a-pointPosition;float far=length(d);\n"
 "  if(far>0.0001&&far<64.0)hdrColor.rgb=mix(dark.rgb,hdrColor.rgb,\n"
 "   meshVisibility(d/far,far));}\n"
 DM1_MODERN_MOTION_VELOCITY
 "}\n";

static uint64_t still_hash(uint64_t hash,const void *data,size_t bytes){
 const uint8_t *p=(const uint8_t *)data;
 for(;bytes>=8u;bytes-=8u,p+=8){
  uint64_t word;
  memcpy(&word,p,8);
  hash=(hash^word)*UINT64_C(0x9e3779b97f4a7c15);
  hash^=hash>>29;
 }
 for(;bytes;bytes--)hash=(hash^*p++)*UINT64_C(1099511628211);
 return hash;
}

static void still_forget(GlState *s){
 for(int i=0;i<STILL_VIEWS;i++)s->still[i].key=0;
 s->stillBase=0;
}

static void still_free_targets(GlState *s){
 GlApi *g=&s->gl;
 for(int i=0;i<STILL_VIEWS;i++){
  StillView *v=&s->still[i];
  if(v->fbo)g->DeleteFramebuffers(1,&v->fbo);
  if(v->color)g->DeleteTextures(1,&v->color);
  if(v->normal)g->DeleteTextures(1,&v->normal);
  if(v->material)g->DeleteTextures(1,&v->material);
  if(v->depth)g->DeleteTextures(1,&v->depth);
  if(v->shadowed)g->DeleteTextures(1,&v->shadowed);
 }
 memset(s->still,0,sizeof(s->still));
 s->stillBase=0;s->stillFailed=0;
}

static int still_target(GlState *s,StillView *v){
 GlApi *g=&s->gl;
 const GLenum buffers[4]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1,GL_COLOR_ATTACHMENT2,GL_NONE};
 if(v->fbo)return 1;
 g->ActiveTexture(GL_TEXTURE0+12);
 v->color=make_texture(g,s->width,s->height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
 v->normal=make_texture(g,s->width,s->height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
 v->material=make_texture(g,s->width,s->height,GL_R16UI,GL_RED_INTEGER,GL_UNSIGNED_SHORT);
 v->depth=make_texture(g,s->width,s->height,GL_DEPTH_COMPONENT32F,GL_DEPTH_COMPONENT,GL_FLOAT);
 g->GenFramebuffers(1,&v->fbo);
 if(v->color&&v->normal&&v->material&&v->depth&&v->fbo){
  g->BindFramebuffer(GL_FRAMEBUFFER,v->fbo);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,v->color,0);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,v->material,0);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT2,GL_TEXTURE_2D,v->normal,0);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,v->depth,0);
  g->DrawBuffers(4,buffers);
  if(g->CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE)return 1;
 }
 still_free_targets(s);
 s->stillFailed=1;
 return 0;
}

/* The dungeon without the direct party light, for blending in mesh shadows. */
static int still_shadowed(GlState *s,StillView *v,const VertexList *list){
 GlApi *g=&s->gl;
 const GLenum only[4]={GL_COLOR_ATTACHMENT3,GL_NONE,GL_NONE,GL_NONE};
 const GLenum buffers[4]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1,GL_COLOR_ATTACHMENT2,GL_NONE};
 const float black[4]={0},farthest=1.0f;
 int complete;
 g->BindFramebuffer(GL_FRAMEBUFFER,v->fbo);
 if(!v->shadowed){
  g->ActiveTexture(GL_TEXTURE0+12);
  v->shadowed=make_texture(g,s->width,s->height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
  g->BindTexture(GL_TEXTURE_2D,0);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT3,GL_TEXTURE_2D,v->shadowed,0);
 }
 g->DrawBuffers(4,only);
 complete=v->shadowed&&g->CheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
 if(complete){
  /* The same strict depth test picks the same surface as the first draw. */
  g->ClearBufferfv(GL_COLOR,0,black);g->ClearBufferfv(GL_DEPTH,0,&farthest);
  uniform_integer(g,s->program,"samplePass",0);
  uniform_integer(g,s->program,"meshShadows",2);
  draw_triangles(g,0,list->primitiveStart);
  uniform_integer(g,s->program,"meshShadows",s->meshShadowsDrawn);
 }
 g->DrawBuffers(4,buffers);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->fbo);
 v->shadowedReady=complete;
 if(!complete){still_free_targets(s);s->stillFailed=1;}
 return complete;
}

/* Everything that the dungeon's own pixels depend on. The scene fields that
 * only describe creatures, items and the water clock stay outside. */
static uint64_t still_base_key(const GlState *s,const Dm1ModernScene *scene,
                               const Dm1ModernCamera *camera,const VertexList *list){
 const uint8_t *bytes=(const uint8_t *)scene;
 const size_t water=offsetof(Dm1ModernScene,waterTimeSeconds);
 const size_t first=offsetof(Dm1ModernScene,primitives);
 const size_t last=offsetof(Dm1ModernScene,primitiveCount)+sizeof(scene->primitiveCount);
 const float view[4]={camera->x,camera->z,camera->yawRadians,camera->fieldOfViewRadians};
 const int targets[3]={s->width,s->height,s->panelPreviewReady};
 uint64_t hash=still_hash(UINT64_C(1469598103934665603),bytes,water);
 hash=still_hash(hash,bytes+water+sizeof(scene->waterTimeSeconds),first-water-sizeof(scene->waterTimeSeconds));
 hash=still_hash(hash,bytes+last,sizeof(*scene)-last);
 hash=still_hash(hash,view,sizeof(view));
 hash=still_hash(hash,targets,sizeof(targets));
 hash=still_hash(hash,&s->program,sizeof(s->program));
 hash=still_hash(hash,&s->panelPreviewHash,sizeof(s->panelPreviewHash));
 const FireLights fires=fire_lights(scene,camera,stone_side_view(s,scene));
 hash=still_hash(hash,&fires,sizeof(fires));
 /* The dungeon comes first and has one vertex for each index. */
 return still_hash(hash,list->data,(size_t)list->primitiveStart*sizeof(*list->data));
}

/* The source pages hold wall planes that follow the jitter. */
static uint64_t still_view_key(const GlState *s,uint64_t base,const Dm1ModernCamera *camera){
 const float jitter[2]={camera->jitterX,camera->jitterY};
 uint64_t hash=still_hash(base,jitter,sizeof(jitter));
 hash=still_hash(hash,s->sourceSurfaceCache.pixels,s->sourceSurfaceCache.bytes);
 hash=still_hash(hash,s->sourceOrnamentCache.pixels,s->sourceOrnamentCache.bytes);
 return hash?hash:1;
}

/* Return the kept picture of this view, drawing it first when the party has
 * stood still since the previous frame. NULL draws the frame as usual. */
static StillView *still_view(GlState *s,const Dm1ModernScene *scene,
                             const Dm1ModernCamera *camera,const VertexList *list){
 GlApi *g=&s->gl;
 const float black[4]={0},farthest=1.0f;
 const GLuint none[4]={0};
 const size_t pixels=(size_t)s->width*s->height;
 int views=(int)(STILL_BYTES/(pixels*(s->meshShadowsDrawn?30u:22u)));
 if(!s->keepStill||s->stillFailed||s->supersample||!scene->sourceSurfaceOwner||list->primitiveStart<1||
    !s->sourceSurfaceCache.bytes||(scene->sourceWallOrnamentsRgba&&!s->sourceOrnamentCache.bytes))return NULL;
 if(views>STILL_VIEWS)views=STILL_VIEWS;
 uint64_t base=still_base_key(s,scene,camera,list),key=still_view_key(s,base,camera);
 int moved=base!=s->stillBase;
 s->stillBase=base;
 s->stillAge=moved?0:s->stillAge+1;
 if(moved||views<1)return NULL;
 /* The copy takes the dungeon's motion from the camera alone. */
 for(int i=0;i<list->primitiveStart;i++)
  if(memcmp(&list->data[i].x,&list->data[i].previousX,3*sizeof(float)))return NULL;
 StillView *oldest=&s->still[0];
 for(int i=0;i<views;i++){
  StillView *v=&s->still[i];
  if(v->key==key){
   v->used=s->skinFrame;
   return !s->meshShadowsDrawn||v->shadowedReady||still_shadowed(s,v,list)?v:NULL;
  }
  if(v->used<oldest->used)oldest=v;
 }
 /* Two pictures cost more than the frame itself. A party that keeps
  * walking would never get that back, so wait until it has stopped. */
 if(s->meshShadowsDrawn&&s->stillAge<STILL_WAIT)return NULL;
 /* With room for only some of the jitter steps, keep those. */
 if(views<STILL_VIEWS&&oldest->key&&oldest->base==base)return NULL;
 if(!still_target(s,oldest)){
  g->BindFramebuffer(GL_FRAMEBUFFER,s->fbo);
  return NULL;
 }
 g->ActiveTexture(GL_TEXTURE0+12);g->BindTexture(GL_TEXTURE_2D,0);
 g->BindFramebuffer(GL_FRAMEBUFFER,oldest->fbo);
 g->ClearBufferfv(GL_COLOR,0,black);g->ClearBufferuiv(GL_COLOR,1,none);
 g->ClearBufferfv(GL_COLOR,2,black);g->ClearBufferfv(GL_DEPTH,0,&farthest);
 uniform_integer(g,s->program,"samplePass",0);
 uniform_integer(g,s->program,"meshShadows",0);
 draw_triangles(g,0,list->primitiveStart);
 uniform_integer(g,s->program,"meshShadows",s->meshShadowsDrawn);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->fbo);
 oldest->base=base;oldest->key=key;oldest->used=s->skinFrame;oldest->shadowedReady=0;
 return !s->meshShadowsDrawn||still_shadowed(s,oldest,list)?oldest:NULL;
}

/* Return whether the dungeon is in place, so that the scene pass can start
 * with the creatures and items. */
static int still_restore(GlState *s,const StillView *v,const Dm1ModernScene *scene,
                         const Dm1ModernCamera *camera){
 GlApi *g=&s->gl;
 if(!s->stillProgram)s->stillProgram=link_program(g,present_vertex_shader,"",still_fragment_shader);
 if(!s->stillProgram){s->stillFailed=1;return 0;}
 GLuint program=s->stillProgram;
 g->UseProgram(program);
 uniform2(g,program,"cameraXZ",camera->x,camera->z);
 uniform2(g,program,"cameraForward",cosf(camera->yawRadians),sinf(camera->yawRadians));
 uniform2(g,program,"previousCameraXZ",camera->previousX,camera->previousZ);
 uniform2(g,program,"previousCameraForward",cosf(camera->previousYawRadians),sinf(camera->previousYawRadians));
 uniform2(g,program,"viewportSize",(float)s->width,(float)s->height);
 uniform2(g,program,"jitterClip",2.0f*camera->jitterX/s->width,-2.0f*camera->jitterY/s->height);
 uniform2(g,program,"previousJitter",camera->previousJitterX,-camera->previousJitterY);
 uniform1(g,program,"tanHalf",tanf(camera->fieldOfViewRadians*0.5f));
 uniform1(g,program,"aspect",(float)s->width/s->height);
 uniform3(g,program,"pointPosition",scene->pointLightPosition);
 uniform1(g,program,"pointShadowSoftness",scene->pointShadowSoftnessRadians);
 uniform_integer(g,program,"meshShadows",s->meshShadowsDrawn&&scene->pointLightIntensity>0.0f);
 uniform_integer(g,program,"meshDepth",13);
 const GLuint textures[5]={v->color,v->normal,v->depth,v->material,v->shadowed};
 const char *names[5]={"stillColor","stillNormal","stillDepth","stillMaterial","stillShadowed"};
 const int units[5]={12,14,15,11,10};
 for(int i=0;i<5;i++){
  g->ActiveTexture(GL_TEXTURE0+units[i]);g->BindTexture(GL_TEXTURE_2D,textures[i]);
  uniform_integer(g,program,names[i],units[i]);
 }
 g->DrawArrays(GL_TRIANGLES,0,3);
 s->stillFrames++;
 for(int i=0;i<5;i++){
  g->ActiveTexture(GL_TEXTURE0+units[i]);
  g->BindTexture(GL_TEXTURE_2D,units[i]==11?s->sourceOrnaments:units[i]==10?s->sourceSurface:0);
 }
 g->ActiveTexture(GL_TEXTURE0+12);
 g->UseProgram(s->program);
 return 1;
}
