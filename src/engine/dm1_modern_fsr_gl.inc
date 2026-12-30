/* FSR 1 for the finished DM1 Modern viewport: edge-adaptive upsampling
 * (EASU) followed by contrast-adaptive sharpening (RCAS). Included by
 * dm1_modern_gl.c. The filters follow AMD FidelityFX Super Resolution 1.0.
 *
 * Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 * Images have their top row at texel row zero, so no pass flips them. The
 * mask marks the pixels that the scene owns. A sample outside it takes the
 * nearest pixel's color, which keeps hidden pixels out of every edge. */
static const char *const fsr_easu_shader=
 "#version 330 core\n"
 "uniform sampler2D sourceMap;uniform usampler2D ownerMap;\n"
 "uniform vec2 sourceSize;uniform vec2 outputSize;out vec4 color;\n"
 "ivec2 base;vec3 center;\n"
 "bool owned(ivec2 at){\n"
 " ivec2 mask=textureSize(ownerMap,0);\n"
 " return texelFetch(ownerMap,at*mask/ivec2(sourceSize),0).r==1u;\n"
 "}\n"
 "vec3 tap(int x,int y){\n"
 " ivec2 at=clamp(base+ivec2(x,y),ivec2(0),ivec2(sourceSize)-1);\n"
 " return owned(at)?texelFetch(sourceMap,at,0).rgb:center;\n"
 "}\n"
 "float luma(vec3 c){return c.g+0.5*(c.r+c.b);}\n"
 /* Direction and edge strength around one of the four nearest pixels. */
 "void edge(inout vec2 dir,inout float len,float w,float up,float left,float mid,float right,float down){\n"
 " vec2 slope=vec2(right-left,down-up);\n"
 " vec2 peak=vec2(max(abs(right-mid),abs(mid-left)),max(abs(down-mid),abs(mid-up)));\n"
 " vec2 even=clamp(abs(slope)/max(peak,vec2(1.0/32768.0)),0.0,1.0);\n"
 " dir+=slope*w;len+=dot(even*even,vec2(w));\n"
 "}\n"
 "void add(inout vec3 sum,inout float total,vec2 offset,vec2 dir,vec2 len,float lobe,float clip,vec3 c){\n"
 " vec2 v=vec2(dot(offset,dir),dot(offset,vec2(-dir.y,dir.x)))*len;\n"
 " float d=min(dot(v,v),clip),b=0.4*d-1.0,a=lobe*d-1.0;\n"
 " float w=(25.0/16.0*b*b-9.0/16.0)*a*a;\n"
 " sum+=c*w;total+=w;\n"
 "}\n"
 "void main(){\n"
 " vec2 at=gl_FragCoord.xy*sourceSize/outputSize;\n"
 " ivec2 nearest=ivec2(at);center=texelFetch(sourceMap,nearest,0).rgb;\n"
 " if(!owned(nearest)){color=vec4(center,0.0);return;}\n"
 " vec2 p=at-0.5;base=ivec2(floor(p));p-=floor(p);\n"
 " vec3 b=tap(0,-1),c=tap(1,-1),e=tap(-1,0),f=tap(0,0),g=tap(1,0),h=tap(2,0);\n"
 " vec3 i=tap(-1,1),j=tap(0,1),k=tap(1,1),l=tap(2,1),n=tap(0,2),o=tap(1,2);\n"
 " float bL=luma(b),cL=luma(c),eL=luma(e),fL=luma(f),gL=luma(g),hL=luma(h);\n"
 " float iL=luma(i),jL=luma(j),kL=luma(k),lL=luma(l),nL=luma(n),oL=luma(o);\n"
 " vec2 dir=vec2(0.0);float len=0.0;\n"
 " edge(dir,len,(1.0-p.x)*(1.0-p.y),bL,eL,fL,gL,jL);\n"
 " edge(dir,len,p.x*(1.0-p.y),cL,fL,gL,hL,kL);\n"
 " edge(dir,len,(1.0-p.x)*p.y,fL,iL,jL,kL,nL);\n"
 " edge(dir,len,p.x*p.y,gL,jL,kL,lL,oL);\n"
 " float size=dot(dir,dir);\n"
 " dir=size<1.0/32768.0?vec2(1.0,0.0):dir*inversesqrt(size);\n"
 " len*=0.5;len*=len;\n"
 " float stretch=1.0/max(abs(dir.x),abs(dir.y));\n"
 " vec2 axes=vec2(1.0+(stretch-1.0)*len,1.0-0.5*len);\n"
 " float lobe=0.5+(0.21-0.5)*len,clip=1.0/lobe,total=0.0;vec3 sum=vec3(0.0);\n"
 " add(sum,total,vec2(0,-1)-p,dir,axes,lobe,clip,b);\n"
 " add(sum,total,vec2(1,-1)-p,dir,axes,lobe,clip,c);\n"
 " add(sum,total,vec2(-1,1)-p,dir,axes,lobe,clip,i);\n"
 " add(sum,total,vec2(0,1)-p,dir,axes,lobe,clip,j);\n"
 " add(sum,total,vec2(0,0)-p,dir,axes,lobe,clip,f);\n"
 " add(sum,total,vec2(-1,0)-p,dir,axes,lobe,clip,e);\n"
 " add(sum,total,vec2(1,1)-p,dir,axes,lobe,clip,k);\n"
 " add(sum,total,vec2(2,1)-p,dir,axes,lobe,clip,l);\n"
 " add(sum,total,vec2(2,0)-p,dir,axes,lobe,clip,h);\n"
 " add(sum,total,vec2(1,0)-p,dir,axes,lobe,clip,g);\n"
 " add(sum,total,vec2(1,2)-p,dir,axes,lobe,clip,o);\n"
 " add(sum,total,vec2(0,2)-p,dir,axes,lobe,clip,n);\n"
 /* Remove ringing: stay within the four nearest pixels. */
 " vec3 low=min(min(f,g),min(j,k)),high=max(max(f,g),max(j,k));\n"
 " color=vec4(clamp(sum/total,low,high),1.0);\n"
 "}\n";

static const char *const fsr_rcas_shader=
 "#version 330 core\n"
 "uniform sampler2D sourceMap;uniform float sharpness;out vec4 color;\n"
 "vec4 e;\n"
 "vec3 tap(ivec2 at){\n"
 " vec4 c=texelFetch(sourceMap,clamp(at,ivec2(0),textureSize(sourceMap,0)-1),0);\n"
 " return c.a>0.5?c.rgb:e.rgb;\n"
 "}\n"
 "void main(){\n"
 " ivec2 at=ivec2(gl_FragCoord.xy);e=texelFetch(sourceMap,at,0);\n"
 " if(e.a<0.5){color=vec4(e.rgb,1.0);return;}\n"
 " vec3 b=tap(at-ivec2(0,1)),d=tap(at-ivec2(1,0)),f=tap(at+ivec2(1,0)),h=tap(at+ivec2(0,1));\n"
 " vec3 low=min(min(b,d),min(f,h)),high=max(max(b,d),max(f,h));\n"
 /* The strongest negative lobe that cannot clip any channel. */
 " vec3 hitLow=min(low,e.rgb)/max(4.0*high,vec3(1.0/1024.0));\n"
 " vec3 hitHigh=(1.0-max(high,e.rgb))/min(4.0*low-4.0,vec3(-1.0/1024.0));\n"
 " vec3 lobes=max(-hitLow,hitHigh);\n"
 " float lobe=max(-0.1875,min(max(lobes.r,max(lobes.g,lobes.b)),0.0))*sharpness;\n"
 " color=vec4((lobe*(b+d+f+h)+e.rgb)/(4.0*lobe+1.0),1.0);\n"
 "}\n";

static void fsr_release_targets(GlState *s){
 GlApi *g=&s->gl;
 for(int i=0;i<2;i++){
  if(s->fsrFbo[i])g->DeleteFramebuffers(1,&s->fsrFbo[i]);
  if(s->fsrTarget[i])g->DeleteTextures(1,&s->fsrTarget[i]);
  s->fsrFbo[i]=s->fsrTarget[i]=0;
 }
 s->fsrW=s->fsrH=0;
}

static void fsr_release(GlState *s){
 GlApi *g=&s->gl;
 fsr_release_targets(s);
 if(s->fsrSource)g->DeleteTextures(1,&s->fsrSource);
 if(s->fsrMask)g->DeleteTextures(1,&s->fsrMask);
 for(int i=0;i<2;i++)if(s->fsrProgram[i])g->DeleteProgram(s->fsrProgram[i]);
 s->fsrSource=s->fsrMask=s->fsrProgram[0]=s->fsrProgram[1]=0;
 s->fsrSourceW=s->fsrSourceH=0;
}

static int fsr_targets(GlState *s,int width,int height){
 GlApi *g=&s->gl;
 const GLenum attachment=GL_COLOR_ATTACHMENT0;
 if(s->fsrW==width&&s->fsrH==height)return 1;
 fsr_release_targets(s);
 for(int i=0;i<2;i++){
  s->fsrTarget[i]=make_texture(g,width,height,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE);
  g->GenFramebuffers(1,&s->fsrFbo[i]);
  if(!s->fsrTarget[i]||!s->fsrFbo[i])return 0;
  g->BindFramebuffer(GL_FRAMEBUFFER,s->fsrFbo[i]);
  g->FramebufferTexture2D(GL_FRAMEBUFFER,attachment,GL_TEXTURE_2D,s->fsrTarget[i],0);
  g->DrawBuffers(1,&attachment);
  if(g->CheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return 0;
 }
 s->fsrW=width;s->fsrH=height;
 return 1;
}

int dm1_modern_gl_fsr(Dm1ModernGl *backend,const uint8_t *rgba,int width,int height,
                      const uint8_t *mask,int maskWidth,int maskHeight,
                      uint8_t *output,int outputWidth,int outputHeight){
 GlState *s;GlApi *g;
 if(!backend||!backend->state||!rgba||!mask||!output||maskWidth<1||maskHeight<1||
    width<maskWidth||height<maskHeight||width%maskWidth||height%maskHeight||
    outputWidth<width||outputHeight<height)return 0;
 s=(GlState *)backend->state;g=&s->gl;
 if(SDL_GL_GetCurrentContext()!=s->ownerContext||s->fsrFailed)return 0;
 if(!s->fsrProgram[0])s->fsrProgram[0]=reflection_program(g,fsr_easu_shader);
 if(!s->fsrProgram[1])s->fsrProgram[1]=reflection_program(g,fsr_rcas_shader);
 if(!s->fsrSource)g->GenTextures(1,&s->fsrSource);
 if(!s->fsrMask)s->fsrMask=make_texture(g,maskWidth,maskHeight,GL_R8UI,GL_RED_INTEGER,GL_UNSIGNED_BYTE);
 if(!s->fsrProgram[0]||!s->fsrProgram[1]||!s->fsrSource||!s->fsrMask||
    !fsr_targets(s,outputWidth,outputHeight)){
  /* Nearest expansion stays available. Do not retry every frame. */
  g->BindFramebuffer(GL_FRAMEBUFFER,0);
  fsr_release(s);
  s->fsrFailed=1;
  return 0;
 }
 g->PixelStorei(GL_UNPACK_ALIGNMENT,1);
 g->PixelStorei(GL_PACK_ALIGNMENT,1);
 g->ActiveTexture(GL_TEXTURE1);g->BindTexture(GL_TEXTURE_2D,s->fsrMask);
 g->TexImage2D(GL_TEXTURE_2D,0,GL_R8UI,maskWidth,maskHeight,0,GL_RED_INTEGER,GL_UNSIGNED_BYTE,mask);
 g->ActiveTexture(GL_TEXTURE0);g->BindTexture(GL_TEXTURE_2D,s->fsrSource);
 if(s->fsrSourceW!=width||s->fsrSourceH!=height){
  g->TexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  g->TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  s->fsrSourceW=width;s->fsrSourceH=height;
 }else g->TexSubImage2D(GL_TEXTURE_2D,0,0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
 g->Viewport(0,0,outputWidth,outputHeight);
 g->Disable(GL_DEPTH_TEST);
 g->BindVertexArray(s->vao);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->fsrFbo[0]);
 g->UseProgram(s->fsrProgram[0]);
 uniform_integer(g,s->fsrProgram[0],"sourceMap",0);
 uniform_integer(g,s->fsrProgram[0],"ownerMap",1);
 uniform2(g,s->fsrProgram[0],"sourceSize",(float)width,(float)height);
 uniform2(g,s->fsrProgram[0],"outputSize",(float)outputWidth,(float)outputHeight);
 g->DrawArrays(GL_TRIANGLES,0,3);
 g->BindFramebuffer(GL_FRAMEBUFFER,s->fsrFbo[1]);
 g->UseProgram(s->fsrProgram[1]);
 uniform_integer(g,s->fsrProgram[1],"sourceMap",0);
 /* AMD's default sharpness: 0.2 stops below the maximum. */
 uniform1(g,s->fsrProgram[1],"sharpness",0.8705506f);
 g->BindTexture(GL_TEXTURE_2D,s->fsrTarget[0]);
 g->DrawArrays(GL_TRIANGLES,0,3);
 g->ReadBuffer(GL_COLOR_ATTACHMENT0);
 g->ReadPixels(0,0,outputWidth,outputHeight,GL_RGBA,GL_UNSIGNED_BYTE,output);
 g->BindFramebuffer(GL_FRAMEBUFFER,0);
 dm1_modern_stage("FSR 1");
 return g->GetError()==GL_NO_ERROR;
}
