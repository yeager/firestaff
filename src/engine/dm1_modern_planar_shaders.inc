/* Reflect world geometry across the caller-owned horizontal water plane.
 * Clipping is evaluated in original world coordinates. */
static const char planar_vertex_shader[] =
 "#version 330 core\n"
 "layout(location=0) in vec3 position; layout(location=1) in vec3 normal;\n"
 "layout(location=2) in vec3 baseColor; layout(location=3) in vec3 properties;\n"
 "layout(location=4) in vec2 uv; layout(location=5) in vec2 appearance;\n"
 "uniform vec2 cameraXZ,cameraForward,jitterClip; uniform float tanHalf,aspect,waterHeight;\n"
 "out vec3 worldPos,worldNormal,albedo; out vec2 texcoord;\n"
 "flat out float spriteLayer; out float material;\n"
 "void main(){vec3 reflected=position;reflected.y=2.0*waterHeight-position.y;\n"
 " vec2 d=reflected.xz-cameraXZ;float f=dot(d,cameraForward);\n"
 " float r=dot(d,vec2(-cameraForward.y,cameraForward.x));\n"
 " gl_Position=vec4(r/tanHalf+jitterClip.x*f,reflected.y*aspect/tanHalf+jitterClip.y*f,\n"
 "                  f*1.001564-0.100078,f);\n"
 " gl_ClipDistance[0]=position.y-waterHeight-0.002;\n"
 " worldPos=position;worldNormal=normal;albedo=baseColor;texcoord=uv;\n"
 " spriteLayer=appearance.y;material=properties.z;}\n";

static const char planar_fragment_shader[] =
 "#version 330 core\n"
 "in vec3 worldPos,worldNormal,albedo;in vec2 texcoord;\n"
 "flat in float spriteLayer;in float material;out vec4 color;\n"
 "uniform sampler2DArray albedoMaps,spriteMaps;\n"
 "uniform vec3 lightDirection,lightColor,environmentColor,pointPosition,pointColor;\n"
 "uniform float lightIntensity,pointIntensity,pointRadius;\n"
 "void main(){vec3 base=albedo;\n"
 " if(spriteLayer>=0.0){vec4 s=texture(spriteMaps,vec3(texcoord,spriteLayer));\n"
 "  if(s.a<0.5)discard;base*=s.rgb;}\n"
 " else if(material>=0.0&&material<32.0)\n"
 "  base*=texture(albedoMaps,vec3(texcoord,material)).rgb;\n"
 " vec3 n=normalize(worldNormal);float nl=max(dot(n,normalize(lightDirection)),0.0);\n"
 " vec3 lit=environmentColor*0.55+lightColor*lightIntensity*nl;\n"
 " vec3 d=pointPosition-worldPos;float dist=length(d);\n"
 " if(pointIntensity>0.0&&dist>0.001&&dist<pointRadius){\n"
 "  float a=1.0-dist/pointRadius;lit+=pointColor*pointIntensity*a*a*max(dot(n,d/dist),0.0);}\n"
 " color=vec4(base*lit,1.0);}\n";
