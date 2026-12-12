#pragma once
#include <string>
#include <string_view>
#include <cctype>
namespace eleeveon::engine::world_shaders {
// One shared shader body per effect. Desktop remains GLSL 330; Android uses
// GLSL ES 100 (Raylib's ES2 baseline). Highp is required for world coordinates
// and packed depth; unsupported fragment precision falls back at load time.
enum class Dialect { Desktop330, ES100 };
enum class Stage { Vertex, Fragment };
inline constexpr int lightLimit(Dialect d){return d==Dialect::ES100?2:8;}
inline constexpr int shadowResolution(Dialect d,bool ultra){return d==Dialect::ES100?(ultra?1024:512):(ultra?2048:1024);}
inline constexpr bool instancedTrees(Dialect d){return d==Dialect::Desktop330;}
inline constexpr bool normalMaps(Dialect d){return d==Dialect::Desktop330;}
inline std::string source(std::string_view code,Dialect dialect,Stage stage){
 if(dialect==Dialect::Desktop330)return std::string(code);
 constexpr std::string_view version="#version 330";
 if(code.substr(0,version.size())!=version)return {};
 code.remove_prefix(version.size());
 std::string result="#version 100\n#define ELEEVEON_GLES 1\nprecision highp float;\nprecision mediump int;\n";
 // Convert only whole GLSL identifier tokens, not substrings. Inputs here are
 // the authored shader bodies below, not arbitrary third-party GLSL.
 while(!code.empty()){
  constexpr std::string_view output="out vec4 finalColor;";
  if(stage==Stage::Fragment&&code.substr(0,output.size())==output){code.remove_prefix(output.size());continue;}
  auto ident=[](char c){return std::isalnum(static_cast<unsigned char>(c))||c=='_';};
  if(!ident(code.front())){result+=code.front();code.remove_prefix(1);continue;}
  std::size_t n=1;while(n<code.size()&&ident(code[n]))++n;
  auto word=code.substr(0,n);code.remove_prefix(n);
  if(word=="in")result+=stage==Stage::Vertex?"attribute":"varying";
  else if(word=="out"&&stage==Stage::Vertex)result+="varying";
  else if(word=="texture")result+="texture2D";
  else if(word=="finalColor"&&stage==Stage::Fragment)result+="gl_FragColor";
  else result.append(word.data(),word.size());
 }
 return result;
}
inline constexpr const char* shadowVertex=R"GLSL(#version 330
in vec3 vertexPosition; in vec4 vertexColor; uniform mat4 mvp; out vec4 tint; out vec3 worldPosition;
void main(){tint=vertexColor;worldPosition=vertexPosition;gl_Position=mvp*vec4(vertexPosition,1.0);}
)GLSL";
inline constexpr const char* shadowFragment=R"GLSL(#version 330
in vec4 tint; in vec3 worldPosition; uniform mat4 lightVP; uniform sampler2D shadowMap; uniform float strength; uniform float texel; out vec4 finalColor;
void main(){vec4 q=lightVP*vec4(worldPosition,1.0);vec3 p=q.xyz/q.w*0.5+0.5;float shade=0.0;
#ifdef ELEEVEON_GLES
if(all(greaterThan(p,vec3(0.0)))&&all(lessThan(p,vec3(1.0)))){for(int x=0;x<2;x++)for(int y=0;y<2;y++){vec2 rg=texture(shadowMap,p.xy+(vec2(x,y)-0.5)*texel).rg;float z=dot(rg,vec2(1.0,1.0/255.0));shade+=p.z-0.002>z?1.0:0.0;}}
finalColor=vec4(tint.rgb*(1.0-strength*shade/4.0),tint.a);
#else
if(all(greaterThan(p,vec3(0.0)))&&all(lessThan(p,vec3(1.0)))){for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++){vec3 rgb=texture(shadowMap,p.xy+vec2(x,y)*texel).rgb;float z=dot(rgb,vec3(1.0,1.0/255.0,1.0/65025.0));shade+=p.z-0.0015>z?1.0:0.0;}}
finalColor=vec4(tint.rgb*(1.0-strength*shade/9.0),tint.a);
#endif
}
)GLSL";
inline constexpr const char* depthFragment=R"GLSL(#version 330
out vec4 finalColor; void main(){
#ifdef ELEEVEON_GLES
float z=min(gl_FragCoord.z,0.99998);vec2 e=fract(z*vec2(1.0,255.0));e.x-=e.y/255.0;finalColor=vec4(e,0.0,1.0);
#else
float z=min(gl_FragCoord.z,0.999999);vec3 e=fract(z*vec3(1.0,255.0,65025.0));e.xy-=e.yz/255.0;finalColor=vec4(e,1.0);
#endif
}
)GLSL";
inline constexpr const char* surfaceVertex=R"GLSL(#version 330
 in vec3 vertexPosition; in vec2 vertexTexCoord; in vec3 vertexNormal; in vec4 vertexColor;
 uniform mat4 mvp; uniform mat4 matModel; uniform mat4 matNormal; out vec3 worldPos; out vec2 uv; out vec3 normal; out vec4 tint;
 void main(){uv=vertexTexCoord;worldPos=(matModel*vec4(vertexPosition,1.0)).xyz;normal=mat3(matNormal)*vertexNormal;tint=vertexColor;gl_Position=mvp*vec4(vertexPosition,1.0);}
 )GLSL";
inline constexpr const char* surfaceFragment=R"GLSL(#version 330
 in vec3 worldPos; in vec2 uv; in vec3 normal; in vec4 tint;
 uniform int lightCount;
#ifdef ELEEVEON_GLES
 #define LIGHT_CAP 2
#else
 #define LIGHT_CAP 8
#endif
 uniform vec4 lightPos[LIGHT_CAP]; uniform vec4 lightDir[LIGHT_CAP];
 uniform sampler2D texture0; uniform sampler2D texture2; uniform vec4 colDiffuse;
 uniform vec3 sunDirection; uniform float daylight; uniform vec3 eyePosition;
 uniform float roughness; uniform float metallic; uniform int hasNormal; out vec4 finalColor;
 const float PI=3.14159265;
 vec3 brdf(vec3 base,vec3 N,vec3 V,vec3 L){
 float nl=max(dot(N,L),0.0),nv=max(dot(N,V),0.001); if(nl<=0.0)return vec3(0.0);
 vec3 H=normalize(V+L+vec3(0.00001)); float nh=max(dot(N,H),0.0),vh=max(dot(V,H),0.0);
 float a=roughness*roughness,a2=a*a; float den=nh*nh*(a2-1.0)+1.0;
 float D=a2/max(PI*den*den,0.00001); float k=(roughness+1.0)*(roughness+1.0)/8.0;
 float G=nv/(nv*(1.0-k)+k)*nl/(nl*(1.0-k)+k);
 vec3 F0=mix(vec3(0.04),base,metallic); vec3 F=F0+(1.0-F0)*pow(1.0-vh,5.0);
 return ((1.0-F)*(1.0-metallic)*base/PI+D*G*F/max(4.0*nv*nl,0.001))*nl;
 }
 void main(){
 vec4 sampleColor=texture(texture0,uv)*colDiffuse; vec3 base=pow(max(sampleColor.rgb,vec3(0.0)),vec3(2.2));
 vec3 N=normalize(normal);
#ifndef ELEEVEON_GLES
 vec3 dp1=dFdx(worldPos),dp2=dFdy(worldPos); vec2 du1=dFdx(uv),du2=dFdy(uv);
 float det=du1.x*du2.y-du1.y*du2.x;
 if(hasNormal!=0 && abs(det)>0.00000001){vec3 T=(dp1*du2.y-dp2*du1.y)/det; T-=N*dot(N,T); if(length(T)>0.00001){T=normalize(T);vec3 B=normalize(cross(N,T))*sign(det);vec3 bump=texture(texture2,uv).xyz*2.0-1.0;N=normalize(mat3(T,B,N)*bump);}}
#endif
 vec3 V=normalize(eyePosition-worldPos+vec3(0.00001));
 vec3 result=base*(0.65-0.15*metallic)+brdf(base,N,V,normalize(sunDirection))*daylight*1.4;
 #ifdef ELEEVEON_GLES
 for(int i=0;i<LIGHT_CAP;i++){if(i>=lightCount)break;
#else
 for(int i=0;i<lightCount;i++){
#endif
 vec3 delta=worldPos-lightPos[i].xyz;float dist2=dot(delta,delta);float radius2=lightPos[i].w*lightPos[i].w;if(dist2>=radius2)continue;float dist=sqrt(dist2);float a=max(0.0,1.0-dist2/radius2);vec3 ray=delta/max(dist,0.001);float cone=length(lightDir[i].xyz)>0.5?smoothstep(0.82,0.97,dot(ray,lightDir[i].xyz)):1.0;if(cone<=0.0)continue;result+=brdf(base,N,V,-ray)*vec3(1.0,0.85,0.62)*a*a*cone*lightDir[i].w*2.0;}
 finalColor=vec4(pow(clamp(result,0.0,1.0),vec3(1.0/2.2)),sampleColor.a);
 }

 )GLSL";
inline constexpr const char* waterFragment=R"GLSL(#version 330
 in vec2 fragTexCoord; out vec4 finalColor;
 in vec3 fragPosition; uniform vec3 eyePosition; uniform float waveTime; uniform float wind; uniform vec4 oceanTint; uniform vec3 skyTint; uniform vec3 sunDirection; uniform float daylight; uniform int advancedWater;
 void main(){
 vec2 p=fragPosition.xz*0.22; float a=p.x*1.7+p.y*.8-waveTime*1.8; float b=p.y*2.3-p.x*.4+waveTime*1.2;
 float amplitude=.025+.035*clamp(wind,0.0,1.0); float ripple=(sin(a)+sin(b))*amplitude;
 vec3 V=normalize(eyePosition-fragPosition+vec3(0.0,.0001,0.0));
 vec3 N=normalize(vec3(-amplitude*(1.7*cos(a)-.4*cos(b)),1.0,-amplitude*(.8*cos(a)+2.3*cos(b))));
 float facing=clamp(dot(N,V),0.0,1.0); float fresnel=.02+.98*pow(1.0-facing,5.0);
 #ifdef ELEEVEON_GLES
 if(advancedWater==0){finalColor=vec4(clamp(mix(oceanTint.rgb*(1.0+ripple),skyTint,fresnel*.55),0.0,1.0),1.0);return;}
#endif
 vec3 R=reflect(-V,N); vec3 T=refract(-V,N,1.0/1.333);
 vec3 reflected=mix(skyTint*.75,skyTint,clamp(R.y,0.0,1.0));
 float glint=pow(max(dot(R,normalize(sunDirection)),0.0),mix(160.0,32.0,clamp(wind,0.0,1.0)))*daylight;
 float path=1.0/max(.15,abs(T.y)); vec3 transmitted=oceanTint.rgb*exp(-vec3(.18,.08,.035)*path)*(1.0+ripple);
 vec3 result=mix(transmitted,reflected,fresnel)+vec3(1.0,.85,.62)*glint*.55;
 if(advancedWater==0)result=mix(oceanTint.rgb*(1.0+ripple),skyTint,fresnel*.55);
 finalColor=vec4(clamp(result,0.0,1.0),1.0);
 }

 )GLSL";
inline constexpr const char* waterVertex=R"GLSL(#version 330
in vec3 vertexPosition; in vec2 vertexTexCoord; uniform mat4 mvp; uniform mat4 matModel; out vec2 fragTexCoord; out vec3 fragPosition; void main(){fragTexCoord=vertexTexCoord;fragPosition=(matModel*vec4(vertexPosition,1.0)).xyz;gl_Position=mvp*vec4(vertexPosition,1.0);}
)GLSL";
}
