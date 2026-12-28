/* A separate depth target makes off-screen geometry available to reflections.
 * Failure leaves the ordinary HDR/IBL path intact. */
static int render_planar_water(GlState *s,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,const VertexList *list)
{
 GlApi *g=&s->gl;
 GLuint vs=0,fs=0;
 GLint linked=0;
 const GLfloat clear[4]={0,0,0,0},depth=1.0f;
 GLenum attachment=GL_COLOR_ATTACHMENT0;
 s->planarReady=0;
 if(!scene->planarWaterEnabled||!isfinite(scene->planarWaterHeight)||
    scene->planarWaterMaterialId>=DM1_MODERN_MATERIAL_CAPACITY)return 0;
 if(!s->planarProgram){
  vs=compile_shader(g,GL_VERTEX_SHADER,planar_vertex_shader);
  fs=compile_shader(g,GL_FRAGMENT_SHADER,planar_fragment_shader);
  if(vs&&fs){
   s->planarProgram=g->CreateProgram();
   if(s->planarProgram){
    g->AttachShader(s->planarProgram,vs);g->AttachShader(s->planarProgram,fs);
    g->LinkProgram(s->planarProgram);
    g->GetProgramiv(s->planarProgram,GL_LINK_STATUS,&linked);
   }
  }
  if(vs)g->DeleteShader(vs);
  if(fs)g->DeleteShader(fs);
  if(!linked){
   if(s->planarProgram)g->DeleteProgram(s->planarProgram);
   s->planarProgram=0;return 0;
  }
 }
 if(!s->planarFbo){
  s->planarColor=make_texture(g,s->width,s->height,GL_RGBA16F,GL_RGBA,GL_FLOAT);
  s->planarDepth=make_texture(g,s->width,s->height,GL_DEPTH_COMPONENT32F,
                             GL_DEPTH_COMPONENT,GL_FLOAT);
  if(!s->planarColor||!s->planarDepth)goto fail;
  g->BindTexture(GL_TEXTURE_2D,s->planarColor);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  g->GenFramebuffers(1,&s->planarFbo);
  if(!s->planarFbo)goto fail;
  g->BindFramebuffer(GL_FRAMEBUFFER,s->planarFbo);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,s->planarColor,0);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,s->planarDepth,0);
  g->DrawBuffers(1,&attachment);
  if(g->CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)goto fail;
 }
 g->BindFramebuffer(GL_FRAMEBUFFER,s->planarFbo);
 g->Viewport(0,0,s->width,s->height);
 g->ClearBufferfv(GL_COLOR,0,clear);g->ClearBufferfv(GL_DEPTH,0,&depth);
 g->UseProgram(s->planarProgram);
 uniform2(g,s->planarProgram,"cameraXZ",camera->x,camera->z);
 uniform2(g,s->planarProgram,"cameraForward",cosf(camera->yawRadians),sinf(camera->yawRadians));
 uniform2(g,s->planarProgram,"jitterClip",2.0f*camera->jitterX/s->width,
          -2.0f*camera->jitterY/s->height);
 uniform1(g,s->planarProgram,"tanHalf",tanf(camera->fieldOfViewRadians*0.5f));
 uniform1(g,s->planarProgram,"aspect",(float)s->width/s->height);
 uniform1(g,s->planarProgram,"waterHeight",scene->planarWaterHeight);
 uniform3(g,s->planarProgram,"lightDirection",scene->lightDirection);
 uniform3(g,s->planarProgram,"lightColor",scene->lightColor);
 uniform3(g,s->planarProgram,"environmentColor",scene->environmentColor);
 uniform3(g,s->planarProgram,"pointPosition",scene->pointLightPosition);
 uniform3(g,s->planarProgram,"pointColor",scene->pointLightColor);
 uniform1(g,s->planarProgram,"lightIntensity",scene->lightIntensity);
 uniform1(g,s->planarProgram,"pointIntensity",scene->pointLightIntensity);
 uniform1(g,s->planarProgram,"pointRadius",scene->pointLightRadius);
 uniform_integer(g,s->planarProgram,"albedoMaps",0);
 uniform_integer(g,s->planarProgram,"spriteMaps",1);
 g->ActiveTexture(GL_TEXTURE0);g->BindTexture(GL_TEXTURE_2D_ARRAY,s->albedoArray);
 g->ActiveTexture(GL_TEXTURE1);g->BindTexture(GL_TEXTURE_2D_ARRAY,s->spriteArray);
 g->Enable(GL_DEPTH_TEST);g->Enable(GL_CLIP_DISTANCE0);
 g->BindVertexArray(s->vao);g->DrawArrays(GL_TRIANGLES,0,list->count);
 g->Disable(GL_CLIP_DISTANCE0);
 s->planarReady=1;s->planarMaterial=scene->planarWaterMaterialId;
 s->planarHeight=scene->planarWaterHeight;
 s->planarTanHalf=tanf(camera->fieldOfViewRadians*0.5f);
 s->planarJitterY=camera->jitterY;
 s->planarJitterX=camera->jitterX;
 s->planarCameraX=camera->x;s->planarCameraZ=camera->z;
 s->planarForwardX=cosf(camera->yawRadians);
 s->planarForwardZ=sinf(camera->yawRadians);
 s->planarRipple=isfinite(scene->planarWaterRippleStrength)?
     fmaxf(0.0f,fminf(1.0f,scene->planarWaterRippleStrength)):0.0f;
 g->BindFramebuffer(GL_FRAMEBUFFER,s->fbo);
 return 1;
fail:
 if(s->planarFbo)g->DeleteFramebuffers(1,&s->planarFbo);
 if(s->planarColor)g->DeleteTextures(1,&s->planarColor);
 if(s->planarDepth)g->DeleteTextures(1,&s->planarDepth);
 s->planarFbo=s->planarColor=s->planarDepth=0;
 g->BindFramebuffer(GL_FRAMEBUFFER,s->fbo);
 return 0;
}
