#include "eleeveon/graphics/NativeGL.hpp"
#include <stdexcept>
#include <cstddef>
#include <limits>
#include <algorithm>
#include <vector>
#ifdef _WIN32
#define GLAPI __stdcall
#else
#define GLAPI
#endif
namespace eleeveon::graphics {
namespace {
using E=unsigned; using U=unsigned; using I=int; using S=std::ptrdiff_t; using B=unsigned char;
#define API(ret,name,...) using name##Fn=ret(GLAPI*)(__VA_ARGS__); name##Fn name=nullptr;
struct GL {
API(const B*,GetString,E) API(void,GetIntegerv,E,I*) API(void,Viewport,I,I,I,I) API(void,ClearColor,float,float,float,float) API(void,Clear,E) API(void,Enable,E) API(void,Disable,E) API(void,DepthMask,B) API(void,BlendFunc,E,E)
API(U,CreateShader,E) API(void,ShaderSource,U,I,const char* const*,const I*) API(void,CompileShader,U) API(void,GetShaderiv,U,E,I*) API(void,GetShaderInfoLog,U,I,I*,char*) API(void,DeleteShader,U)
API(U,CreateProgram) API(void,AttachShader,U,U) API(void,LinkProgram,U) API(void,GetProgramiv,U,E,I*) API(void,GetProgramInfoLog,U,I,I*,char*) API(void,DeleteProgram,U) API(void,UseProgram,U) API(I,GetUniformLocation,U,const char*) API(void,UniformMatrix4fv,I,I,B,const float*) API(void,Uniform1i,I,I) API(void,Uniform1f,I,float) API(void,Uniform3f,I,float,float,float)
API(void,GenTextures,I,U*) API(void,DeleteTextures,I,const U*) API(void,BindTexture,E,U) API(void,ActiveTexture,E) API(void,TexParameteri,E,E,I) API(void,TexImage2D,E,I,I,I,I,I,E,E,const void*)
API(void,GenVertexArrays,I,U*) API(void,BindVertexArray,U) API(void,DeleteVertexArrays,I,const U*) API(void,GenBuffers,I,U*) API(void,BindBuffer,E,U) API(void,BufferData,E,S,const void*,E) API(void,DeleteBuffers,I,const U*) API(void,EnableVertexAttribArray,U) API(void,VertexAttribPointer,U,I,E,B,I,const void*) API(void,DrawArrays,E,I,I) API(void,ReadPixels,I,I,I,I,E,E,void*) API(E,GetError)
 explicit GL(platform::Window&w){
#define LOAD(n) n=reinterpret_cast<n##Fn>(w.proc("gl" #n));if(!n)throw std::runtime_error("missing OpenGL symbol gl" #n);
LOAD(GetString) LOAD(GetIntegerv) LOAD(Viewport) LOAD(ClearColor) LOAD(Clear) LOAD(Enable) LOAD(Disable) LOAD(DepthMask) LOAD(BlendFunc) LOAD(CreateShader) LOAD(ShaderSource) LOAD(CompileShader) LOAD(GetShaderiv) LOAD(GetShaderInfoLog) LOAD(DeleteShader) LOAD(CreateProgram) LOAD(AttachShader) LOAD(LinkProgram) LOAD(GetProgramiv) LOAD(GetProgramInfoLog) LOAD(DeleteProgram) LOAD(UseProgram) LOAD(GetUniformLocation) LOAD(UniformMatrix4fv) LOAD(Uniform1i) LOAD(Uniform1f) LOAD(Uniform3f) LOAD(GenTextures) LOAD(DeleteTextures) LOAD(BindTexture) LOAD(ActiveTexture) LOAD(TexParameteri) LOAD(TexImage2D) LOAD(GenVertexArrays) LOAD(BindVertexArray) LOAD(DeleteVertexArrays) LOAD(GenBuffers) LOAD(BindBuffer) LOAD(BufferData) LOAD(DeleteBuffers) LOAD(EnableVertexAttribArray) LOAD(VertexAttribPointer) LOAD(DrawArrays) LOAD(ReadPixels) LOAD(GetError)
#undef LOAD
 }
};
#undef API
class OpenGL final: public Renderer {
 GL g;U program=0,vao=0,vbo=0;I mvp=-1,lit=-1,textured=-1,lightDir=-1,ambient=-1,intensity=-1,sampler=-1;struct CachedTexture {std::shared_ptr<const Image> image;U id;};
 std::vector<CachedTexture> textures;
 static constexpr std::size_t textureBudget=32u*1024u*1024u, textureEntries=64, streamVertices=8u*1024u*1024u/sizeof(Vertex);
 std::size_t textureBytes=0;std::vector<Vertex> stream;RenderStats counters{};
 U bindImage(const std::shared_ptr<const Image>& img){
   g.ActiveTexture(0x84C0);
   auto it=std::find_if(textures.begin(),textures.end(),[&](const CachedTexture& e){return e.image==img;});
   if(it!=textures.end()){U id=it->id;std::rotate(it,it+1,textures.end());g.BindTexture(0x0DE1,id);++counters.textureHits;return 0;}
   img->validate();const auto bytes=img->rgba.size();const bool transient=bytes>textureBudget;
   if(!transient)while(!textures.empty()&&(textureBytes>textureBudget-bytes||textures.size()>=textureEntries)){auto& e=textures.front();g.DeleteTextures(1,&e.id);textureBytes-=e.image->rgba.size();textures.erase(textures.begin());++counters.textureEvictions;}
   U id=0;g.GenTextures(1,&id);if(!id)throw std::runtime_error("cannot allocate texture");
   try{g.BindTexture(0x0DE1,id);g.TexParameteri(0x0DE1,0x2801,0x2600);g.TexParameteri(0x0DE1,0x2800,0x2600);g.TexParameteri(0x0DE1,0x2802,0x2901);g.TexParameteri(0x0DE1,0x2803,0x2901);g.TexImage2D(0x0DE1,0,0x8058,img->width,img->height,0,0x1908,0x1401,img->rgba.data());check();if(!transient){textures.push_back({img,id});textureBytes+=bytes;}}catch(...){g.DeleteTextures(1,&id);throw;}
   ++counters.textureUploads;return transient?id:0;
 }
 void upload(const Vertex* data,std::size_t count){g.BufferData(0x8892,static_cast<S>(count*sizeof(Vertex)),data,0x88E0);++counters.vertexUploads;counters.vertexBytes+=count*sizeof(Vertex);}
 void submit(const Batch& b,I first){
   if(b.vertices.empty())return;
   if(b.depth){g.Enable(0x0B71);g.DepthMask(1);}else{g.Disable(0x0B71);g.DepthMask(0);}
   float m[16];for(int i=0;i<16;i++)m[i]=float(b.transform[i]);g.UniformMatrix4fv(mvp,1,0,m);g.Uniform1i(lit,b.surface&&b.material.lit?1:0);auto img=b.surface?b.material.texture:nullptr;g.Uniform1i(textured,img?1:0);g.Uniform3f(lightDir,float(b.light.towardLight.x),float(b.light.towardLight.y),float(b.light.towardLight.z));g.Uniform1f(ambient,float(b.light.ambient));g.Uniform1f(intensity,float(b.light.intensity));
   U temporary=img?bindImage(img):0;g.DrawArrays(b.primitive==Primitive::Triangles?0x0004:0x0001,first,static_cast<I>(b.vertices.size()));if(temporary)g.DeleteTextures(1,&temporary);++counters.drawCalls;
 }
 int w=0,h=0;std::string ver;
 U shader(E type,const char* src){U s=g.CreateShader(type);if(!s)throw std::runtime_error("cannot create shader");g.ShaderSource(s,1,&src,nullptr);g.CompileShader(s);I ok=0;g.GetShaderiv(s,0x8B81,&ok);if(!ok){char log[2048]{};g.GetShaderInfoLog(s,sizeof(log)-1,nullptr,log);g.DeleteShader(s);throw std::runtime_error(log);}return s;}
 void release(){for(auto& e:textures)g.DeleteTextures(1,&e.id);textures.clear();if(vbo)g.DeleteBuffers(1,&vbo);if(vao)g.DeleteVertexArrays(1,&vao);if(program)g.DeleteProgram(program);}
 void check(){if(auto e=g.GetError())throw std::runtime_error("OpenGL error "+std::to_string(e));}
public:
 explicit OpenGL(platform::Window& win):g(win){I major=0,minor=0;g.GetIntegerv(0x821B,&major);g.GetIntegerv(0x821C,&minor);if(major<3||(major==3&&minor<3))throw std::runtime_error("OpenGL 3.3 required");auto v=g.GetString(0x1F02);ver=v?reinterpret_cast<const char*>(v):"unknown";U vs=0,fs=0;try{vs=shader(0x8B31,"#version 330 core\nlayout(location=0) in vec3 p;layout(location=1) in vec4 c;layout(location=2) in vec3 n;layout(location=3) in vec2 uv;uniform mat4 mvp;out vec4 tint;out vec3 normal;out vec2 texCoord;void main(){gl_Position=mvp*vec4(p,1);tint=c;normal=n;texCoord=vec2(uv.x,1.0-uv.y);}");fs=shader(0x8B30,"#version 330 core\nin vec4 tint;in vec3 normal;in vec2 texCoord;uniform int lit,textured;uniform vec3 lightDir;uniform float ambient,intensity;uniform sampler2D imageTex;out vec4 frag;void main(){vec4 c=tint;if(textured!=0)c*=texture(imageTex,texCoord);float l=lit!=0?clamp(ambient+intensity*max(dot(normalize(normal),lightDir),0.0),0.0,1.0):1.0;frag=vec4(c.rgb*l,c.a);}");program=g.CreateProgram();g.AttachShader(program,vs);g.AttachShader(program,fs);g.LinkProgram(program);I ok=0;g.GetProgramiv(program,0x8B82,&ok);if(!ok){char log[2048]{};g.GetProgramInfoLog(program,sizeof(log)-1,nullptr,log);throw std::runtime_error(log);}g.DeleteShader(vs);vs=0;g.DeleteShader(fs);fs=0;mvp=g.GetUniformLocation(program,"mvp");lit=g.GetUniformLocation(program,"lit");textured=g.GetUniformLocation(program,"textured");lightDir=g.GetUniformLocation(program,"lightDir");ambient=g.GetUniformLocation(program,"ambient");intensity=g.GetUniformLocation(program,"intensity");sampler=g.GetUniformLocation(program,"imageTex");if(mvp<0||lit<0||textured<0||lightDir<0||ambient<0||intensity<0||sampler<0)throw std::runtime_error("missing shader uniform");textures.reserve(textureEntries);g.GenVertexArrays(1,&vao);g.GenBuffers(1,&vbo);g.BindVertexArray(vao);g.BindBuffer(0x8892,vbo);g.VertexAttribPointer(0,3,0x1406,0,sizeof(Vertex),nullptr);g.VertexAttribPointer(1,4,0x1406,0,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,r)));g.VertexAttribPointer(2,3,0x1406,0,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,nx)));g.VertexAttribPointer(3,2,0x1406,0,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,u)));g.EnableVertexAttribArray(0);g.EnableVertexAttribArray(1);g.EnableVertexAttribArray(2);g.EnableVertexAttribArray(3);check();}catch(...){if(vs)g.DeleteShader(vs);if(fs)g.DeleteShader(fs);release();throw;}}
 ~OpenGL()override{release();}
 std::string version()const override{return ver;}
 void begin(int width,int height,Color c)override{if(width<=0||height<=0)throw std::invalid_argument("invalid framebuffer");w=width;h=height;counters={};g.Viewport(0,0,w,h);g.DepthMask(1);g.ClearColor(c.r/255.f,c.g/255.f,c.b/255.f,c.a/255.f);g.Clear(0x4000|0x0100);g.Enable(0x0BE2);g.BlendFunc(0x0302,0x0303);check();}
 RenderStats stats()const override{auto result=counters;result.cachedTextureBytes=textureBytes;return result;}
 void draw(const DrawList& list)override{
   if(!w||!h)throw std::logic_error("begin frame first");g.UseProgram(program);g.BindVertexArray(vao);g.BindBuffer(0x8892,vbo);g.Uniform1i(sampler,0);
   const auto& batches=list.batches();for(const auto& b:batches)if(b.vertices.size()>static_cast<std::size_t>(std::numeric_limits<I>::max())||b.vertices.size()>static_cast<std::size_t>(std::numeric_limits<S>::max()/sizeof(Vertex)))throw std::length_error("vertex limit");
   // Group adjacent batches into bounded uploads, keeping original draw order and state.
   for(std::size_t i=0;i<batches.size();){
     if(batches[i].vertices.empty()){++i;continue;}
     std::size_t end=i+1,count=batches[i].vertices.size();
     while(end<batches.size()&&count<=streamVertices&&batches[end].vertices.size()<=streamVertices-count){count+=batches[end].vertices.size();++end;}
     if(end==i+1){upload(batches[i].vertices.data(),count);}else{if(stream.capacity()<count)stream.reserve(std::min(streamVertices,std::max(count,stream.capacity()*2)));stream.clear();for(auto j=i;j<end;++j)stream.insert(stream.end(),batches[j].vertices.begin(),batches[j].vertices.end());upload(stream.data(),count);}
     I first=0;for(auto j=i;j<end;++j){submit(batches[j],first);if(j+1<end)first+=static_cast<I>(batches[j].vertices.size());}i=end;
   }
   g.DepthMask(1);check();
 }
 Color readPixel(int x,int y)override{if(x<0||y<0||x>=w||y>=h)throw std::out_of_range("pixel");B p[4]{};g.ReadPixels(x,h-1-y,1,1,0x1908,0x1401,p);check();return {p[0],p[1],p[2],p[3]};}
};
}
std::unique_ptr<Renderer> makeOpenGLRenderer(platform::Window&w){return std::make_unique<OpenGL>(w);}
}
