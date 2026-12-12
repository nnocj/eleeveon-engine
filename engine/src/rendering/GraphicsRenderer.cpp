#include "SceneRenderInternal.hpp"
#include "rlgl.h"
#include "raymath.h"
#include <array>
#include "eleeveon/engine/GraphicsQuality.hpp"
#include "eleeveon/engine/AdaptiveQuality.hpp"
#include "eleeveon/engine/MobilePerformance.hpp"
#include "eleeveon/engine/WorldShaders.hpp"
#include <algorithm>
namespace labadi {
namespace world_shaders=eleeveon::engine::world_shaders;
namespace {
#ifdef __ANDROID__
constexpr auto shaderDialect=world_shaders::Dialect::ES100;
#else
constexpr auto shaderDialect=world_shaders::Dialect::Desktop330;
#endif
constexpr int lightCap=world_shaders::lightLimit(shaderDialect);
Shader loadWorldShader(const char* vs,const char* fs){
 auto vertex=world_shaders::source(vs,shaderDialect,world_shaders::Stage::Vertex);
 auto fragment=world_shaders::source(fs,shaderDialect,world_shaders::Stage::Fragment);
 return LoadShaderFromMemory(vertex.c_str(),fragment.c_str());
}
bool customShader(Shader shader){return shader.id&&shader.id!=rlGetShaderIdDefault();}
void disposeShader(Shader& shader){if(customShader(shader))UnloadShader(shader);shader={};}
}
namespace {eleeveon::engine::AdaptiveQuality quality=[] { eleeveon::engine::AdaptiveQuality q; 
#ifdef __ANDROID__
 q.level=-1;q.ceiling=1; // Start in economy; recover after sustained responsive frames.
#else
 q.level=-1;q.ceiling=1; // Economy first; recover only after sustained responsive frames.
#endif
 return q; }(); Shader water{}; Model ocean{}; bool attempted=false,ready=false; int eyeLoc=-1,timeLoc=-1,windLoc=-1,tintLoc=-1;}
const eleeveon::engine::GraphicsQuality& renderQuality(){int level=quality.level;
#ifdef __ANDROID__
 level=std::min(level,eleeveon::engine::mobileBudget().qualityCeiling);
#endif
 return eleeveon::engine::graphicsQuality(level);}
void graphicsInput(){if(IsKeyPressed(KEY_F10)&&!IsKeyDown(KEY_LEFT_ALT)&&!IsKeyDown(KEY_LEFT_CONTROL)&&!IsKeyDown(KEY_LEFT_SHIFT))quality.cycle();if(IsKeyPressed(KEY_F10)&&!IsKeyDown(KEY_LEFT_ALT)&&IsKeyDown(KEY_LEFT_SHIFT))quality.toggle();
#ifdef __ANDROID__
 quality.sample(GetFrameTime(),eleeveon::engine::mobileBudget().fps);
#else
 quality.sample(GetFrameTime(),eleeveon::engine::desktopFrameTarget);
#endif
}
namespace { struct GpuLight { Vector3 position; Vector3 direction; float radius; float power; }; std::array<GpuLight,lightCap> gpuLights{}; int gpuCount=0; Vector3 gpuEye{}; bool surfaceFrameDirty=true; }
void resetGpuLights(Vector3 eye){gpuCount=0;gpuEye=eye;surfaceFrameDirty=true;}
void addGpuLight(Vector3 p,Vector3 d,float radius,float power){
 if(radius<=0||power<=0)return;
 auto distance=[&](Vector3 q){return Vector3DistanceSqr(q,gpuEye);};
 int i=gpuCount; if(i==lightCap){i=0;for(int j=1;j<lightCap;++j)if(distance(gpuLights[j].position)>distance(gpuLights[i].position))i=j;if(distance(p)>=distance(gpuLights[i].position))return;}else ++gpuCount;
 gpuLights[i]={p,d,radius,power};surfaceFrameDirty=true;
}
namespace { std::array<Texture2D,6> surfaces{}, normalMaps{}; Shader surfaceShader{}; bool surfaceAttempted=false; int sunLocation=-1,dayLocation=-1,roughLocation=-1,metalLocation=-1,normalLocation=-1,surfaceEyeLocation=-1,countLocation=-1,positionsLocation=-1,directionsLocation=-1; Vector3 surfaceSun{0,1,0}; float surfaceDay=0; }
namespace {
RenderTexture2D shadowTarget{}; Shader depthShader{}, receiverShader{};
Matrix shadowVP{}; bool shadowActive=false,shadowAttempted=false; int shadowSize=0,shadowFailedSize=0; float shadowStrength=0;
}
bool beginShadowMap(Vector3 center,Vector3 sun,float daylight){
 shadowActive=false;
 if(!renderQuality().projectedShadows){
#ifdef __ANDROID__
 if(shadowTarget.id){UnloadRenderTexture(shadowTarget);shadowTarget={};shadowSize=0;}
#endif
 return false;}
 if(sun.y<.18f||daylight<.15f)return false;
 int size=world_shaders::shadowResolution(shaderDialect,renderQuality().actorRange>240);
 if(!shadowAttempted){shadowAttempted=true;depthShader=loadWorldShader(world_shaders::shadowVertex,world_shaders::depthFragment);receiverShader=loadWorldShader(world_shaders::shadowVertex,world_shaders::shadowFragment);
 if(!customShader(depthShader)||!customShader(receiverShader)){disposeShader(depthShader);disposeShader(receiverShader);TraceLog(LOG_WARNING,"ZEVOTU: shadow shaders unavailable; using existing contact/projected shadows");}}
 if(depthShader.id==rlGetShaderIdDefault()||receiverShader.id==rlGetShaderIdDefault()||!depthShader.id||!receiverShader.id)return false;
 if(size==shadowFailedSize)return false;
 if(size!=shadowSize){if(shadowTarget.id)UnloadRenderTexture(shadowTarget);shadowTarget=LoadRenderTexture(size,size);
  if(!shadowTarget.id||!shadowTarget.texture.id||!shadowTarget.depth.id||!rlFramebufferComplete(shadowTarget.id)){
   if(shadowTarget.id)UnloadRenderTexture(shadowTarget);shadowTarget={};shadowSize=0;shadowFailedSize=size;TraceLog(LOG_WARNING,"ZEVOTU: shadow framebuffer unavailable");return false;}
  shadowSize=size;shadowFailedSize=0;SetTextureFilter(shadowTarget.texture,TEXTURE_FILTER_POINT);
#ifdef __ANDROID__
  SetTextureWrap(shadowTarget.texture,TEXTURE_WRAP_CLAMP);
#endif
 }
 if(!shadowTarget.id)return false;
 Camera3D light{};light.target=center;light.position=Vector3Add(center,Vector3Scale(sun,180));light.up=std::abs(sun.y)>.98f?Vector3{0,0,1}:Vector3{0,1,0};light.fovy=160;light.projection=CAMERA_ORTHOGRAPHIC;
 BeginTextureMode(shadowTarget);ClearBackground(WHITE);BeginMode3D(light);shadowVP=MatrixMultiply(rlGetMatrixModelview(),rlGetMatrixProjection());BeginShaderMode(depthShader);shadowStrength=.45f*daylight;return true;
}
void endShadowMap(){EndShaderMode();EndMode3D();EndTextureMode();shadowActive=true;}
bool beginShadowReceiver(){if(!shadowActive)return false;BeginShaderMode(receiverShader);SetShaderValueMatrix(receiverShader,GetShaderLocation(receiverShader,"lightVP"),shadowVP);float texel=1.f/shadowSize;SetShaderValue(receiverShader,GetShaderLocation(receiverShader,"texel"),&texel,SHADER_UNIFORM_FLOAT);SetShaderValue(receiverShader,GetShaderLocation(receiverShader,"strength"),&shadowStrength,SHADER_UNIFORM_FLOAT);SetShaderValueTexture(receiverShader,GetShaderLocation(receiverShader,"shadowMap"),shadowTarget.texture);return true;}
void endShadowReceiver(){EndShaderMode();}
void configureSurfaceSun(Vector3 sun,float daylight){surfaceSun=sun;surfaceDay=daylight;surfaceFrameDirty=true;}
static bool prepareSurfaceShader(){
 if(!surfaceAttempted){surfaceAttempted=true;
 const char* vs=world_shaders::surfaceVertex;
 const char* fs=world_shaders::surfaceFragment;
 surfaceShader=loadWorldShader(vs,fs); if(!customShader(surfaceShader)){TraceLog(LOG_WARNING,"ZEVOTU: material shader unavailable; using textured fallback");return false;}sunLocation=GetShaderLocation(surfaceShader,"sunDirection");dayLocation=GetShaderLocation(surfaceShader,"daylight");roughLocation=GetShaderLocation(surfaceShader,"roughness");metalLocation=GetShaderLocation(surfaceShader,"metallic");normalLocation=GetShaderLocation(surfaceShader,"hasNormal");surfaceEyeLocation=GetShaderLocation(surfaceShader,"eyePosition");countLocation=GetShaderLocation(surfaceShader,"lightCount");positionsLocation=GetShaderLocation(surfaceShader,"lightPos[0]");directionsLocation=GetShaderLocation(surfaceShader,"lightDir[0]");surfaceFrameDirty=true;
 }
 return surfaceShader.id!=0&&surfaceShader.id!=rlGetShaderIdDefault()&&sunLocation>=0&&dayLocation>=0;
}
void drawSurfaceCube(Vector3 p,float w,float h,float d,Color c,eleeveon::engine::SurfaceMaterial m){
 if(!renderQuality().surfaceTextures){DrawCube(p,w,h,d,c);return;}
 auto& tex=surfaces[static_cast<unsigned>(m)];
 if(!tex.id){Image image=GenImageColor(64,64,WHITE); if(image.data){for(unsigned y=0;y<64;++y)for(unsigned x=0;x<64;++x){auto v=static_cast<unsigned char>(eleeveon::engine::surfaceTexel(m,x,y));ImageDrawPixel(&image,x,y,Color{v,v,v,255});}tex=LoadTextureFromImage(image);UnloadImage(image);if(tex.id)SetTextureFilter(tex,TEXTURE_FILTER_BILINEAR);}}
 if(!tex.id){DrawCube(p,w,h,d,c);return;}
 // A reusable mesh supplies real normals, unlike the immediate-mode batch.
 static_cast<void>(tex);
 extern void drawLitMaterialMesh(Vector3,float,float,float,Color,Texture2D,eleeveon::engine::SurfaceMaterial);
 drawLitMaterialMesh(p,w,h,d,c,tex,m);
}
namespace { Model surfaceCube{}; bool cubeReady=false; }
void drawLitMaterialMesh(Vector3 p,float w,float h,float d,Color c,Texture2D tex,eleeveon::engine::SurfaceMaterial m){
 if(!cubeReady){surfaceCube=LoadModelFromMesh(GenMeshCube(1,1,1));cubeReady=surfaceCube.meshCount>0&&surfaceCube.materialCount>0;}
 if(!cubeReady){DrawCube(p,w,h,d,c);return;}
 auto& material=surfaceCube.materials[0];const Shader original=material.shader;const Texture2D originalTexture=material.maps[MATERIAL_MAP_DIFFUSE].texture;
 material.maps[MATERIAL_MAP_DIFFUSE].texture=tex;
 const Texture2D oldNormal=material.maps[MATERIAL_MAP_NORMAL].texture;
 auto& normalTex=normalMaps[static_cast<unsigned>(m)];
 if(world_shaders::normalMaps(shaderDialect)&&!normalTex.id){Image img=GenImageColor(64,64,WHITE);if(img.data){for(unsigned y=0;y<64;++y)for(unsigned x=0;x<64;++x){auto n=eleeveon::engine::surfaceNormal(m,x,y);ImageDrawPixel(&img,x,y,Color{n.r,n.g,n.b,255});}normalTex=LoadTextureFromImage(img);UnloadImage(img);if(normalTex.id)SetTextureFilter(normalTex,TEXTURE_FILTER_BILINEAR);}}
 if(normalTex.id)material.maps[MATERIAL_MAP_NORMAL].texture=normalTex;
 if(prepareSurfaceShader()){
  material.shader=surfaceShader;auto props=eleeveon::engine::surfaceProperties(m);int hasNormal=normalTex.id?1:0;
  SetShaderValue(surfaceShader,roughLocation,&props.roughness,SHADER_UNIFORM_FLOAT);SetShaderValue(surfaceShader,metalLocation,&props.metallic,SHADER_UNIFORM_FLOAT);if(normalLocation>=0)SetShaderValue(surfaceShader,normalLocation,&hasNormal,SHADER_UNIFORM_INT);
  // These uniforms persist on this shader program; update only after scene/light changes.
  if(surfaceFrameDirty){
   SetShaderValue(surfaceShader,surfaceEyeLocation,&gpuEye,SHADER_UNIFORM_VEC3);SetShaderValue(surfaceShader,sunLocation,&surfaceSun,SHADER_UNIFORM_VEC3);SetShaderValue(surfaceShader,dayLocation,&surfaceDay,SHADER_UNIFORM_FLOAT);
   float positions[4*lightCap]{},directions[4*lightCap]{};for(int i=0;i<gpuCount;++i){auto l=gpuLights[i];positions[4*i]=l.position.x;positions[4*i+1]=l.position.y;positions[4*i+2]=l.position.z;positions[4*i+3]=l.radius;directions[4*i]=l.direction.x;directions[4*i+1]=l.direction.y;directions[4*i+2]=l.direction.z;directions[4*i+3]=l.power;}
   SetShaderValue(surfaceShader,countLocation,&gpuCount,SHADER_UNIFORM_INT);if(gpuCount){SetShaderValueV(surfaceShader,positionsLocation,positions,SHADER_UNIFORM_VEC4,gpuCount);SetShaderValueV(surfaceShader,directionsLocation,directions,SHADER_UNIFORM_VEC4,gpuCount);}surfaceFrameDirty=false;
  }
 }
 DrawModelEx(surfaceCube,p,{0,1,0},0,{w,h,d},c);
 material.maps[MATERIAL_MAP_NORMAL].texture=oldNormal;material.shader=original;material.maps[MATERIAL_MAP_DIFFUSE].texture=originalTexture;
}
void releaseGraphics(){releaseEnvironmentInstances();if(shadowTarget.id)UnloadRenderTexture(shadowTarget);shadowTarget={};shadowSize=0;shadowFailedSize=0;shadowActive=false;shadowAttempted=false;for(auto* sh:{&depthShader,&receiverShader}){if(sh->id&&sh->id!=rlGetShaderIdDefault())UnloadShader(*sh);*sh={};}if(cubeReady)UnloadModel(surfaceCube);surfaceCube={};cubeReady=false;if(surfaceShader.id&&surfaceShader.id!=rlGetShaderIdDefault())UnloadShader(surfaceShader);surfaceShader={};surfaceAttempted=false;surfaceFrameDirty=true;for(auto& t:normalMaps){if(t.id)UnloadTexture(t);t={};}for(auto& t:surfaces){if(t.id)UnloadTexture(t);t={};}if(ready){ocean.materials[0].shader=Shader{rlGetShaderIdDefault(),rlGetShaderLocsDefault()};UnloadModel(ocean);}ocean={};disposeShader(water);ready=false;attempted=false;}
void drawOcean(Vector3 center,Vector2 size,Color tint,float time,float wind,Vector3 eye,Color sky){
 if(renderQuality().waterShader&&!attempted){attempted=true;
 const char* fs=world_shaders::waterFragment;
 const char* vs=world_shaders::waterVertex;
 water=loadWorldShader(vs,fs); if(!customShader(water)){TraceLog(LOG_WARNING,"ZEVOTU: water shader unavailable; using plane fallback");water={};DrawPlane(center,size,tint);return;}eyeLoc=GetShaderLocation(water,"eyePosition");timeLoc=GetShaderLocation(water,"waveTime");windLoc=GetShaderLocation(water,"wind");tintLoc=GetShaderLocation(water,"oceanTint");
 if(eyeLoc>=0&&timeLoc>=0&&windLoc>=0&&tintLoc>=0){ocean=LoadModelFromMesh(GenMeshPlane(1,1,1,1));if(ocean.meshCount>0&&ocean.materialCount>0){ocean.materials[0].shader=water;ready=true;}else{UnloadModel(ocean);ocean={};disposeShader(water);}}else if(water.id!=0&&water.id!=rlGetShaderIdDefault()){UnloadShader(water);water={};}
 }
 if(!renderQuality().waterShader||!ready){DrawPlane(center,size,tint);return;}
 SetShaderValue(water,eyeLoc,&eye,SHADER_UNIFORM_VEC3);float color[4]={tint.r/255.f,tint.g/255.f,tint.b/255.f,1};SetShaderValue(water,timeLoc,&time,SHADER_UNIFORM_FLOAT);SetShaderValue(water,windLoc,&wind,SHADER_UNIFORM_FLOAT);SetShaderValue(water,tintLoc,color,SHADER_UNIFORM_VEC4);Vector3 skyColor{sky.r/255.f,sky.g/255.f,sky.b/255.f};int advanced=renderQuality().surfaceTextures?1:0;SetShaderValue(water,GetShaderLocation(water,"skyTint"),&skyColor,SHADER_UNIFORM_VEC3);SetShaderValue(water,GetShaderLocation(water,"sunDirection"),&surfaceSun,SHADER_UNIFORM_VEC3);SetShaderValue(water,GetShaderLocation(water,"daylight"),&surfaceDay,SHADER_UNIFORM_FLOAT);SetShaderValue(water,GetShaderLocation(water,"advancedWater"),&advanced,SHADER_UNIFORM_INT);DrawModelEx(ocean,center,{0,1,0},0,{size.x,1,size.y},WHITE);
}
void projectedShadow(Vector3 p,float radius,float height,Vector3 sun,float daylight){
 if(!renderQuality().projectedShadows||daylight<.15f||sun.y<=.15f)return;
 float horizontal=std::hypot(sun.x,sun.z);if(horizontal<.001f)return;float length=eleeveon::engine::shadowLength(height,sun.y);float dx=-sun.x/horizontal,dz=-sun.z/horizontal;
 Color c{15,20,24,static_cast<unsigned char>(45*daylight)};Vector3 a{p.x-dz*radius,p.y,p.z+dx*radius},b{p.x+dz*radius,p.y,p.z-dx*radius},q{p.x+dx*length,p.y,p.z+dz*length};DrawTriangle3D(a,b,q,c);DrawTriangle3D(b,a,q,c);
}
void contactShadow(Vector3 p,float radius,float daylight){if(!renderQuality().contactShadows||daylight<.1f)return;DrawCircle3D(p,radius,{1,0,0},90,Color{15,20,24,static_cast<unsigned char>(65*daylight)});}
}
