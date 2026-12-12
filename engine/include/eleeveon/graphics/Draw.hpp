#pragma once
#include "eleeveon/graphics/Surface.hpp"
#include <array>
#include <vector>
#include <cstdint>
#include <initializer_list>
#include <cstddef>
namespace eleeveon::graphics {
using math::Vec3;
using Matrix=std::array<double,16>; // column major, OpenGL clip space
Matrix identity();
Matrix multiply(const Matrix&,const Matrix&);
Matrix perspective(double verticalFovRadians,double aspect,double nearPlane,double farPlane);
Matrix lookAt(Vec3 eye,Vec3 target,Vec3 up);
Matrix screenProjection(int width,int height);
struct Vertex {float x,y,z,r,g,b,a;float nx=0,ny=1,nz=0,u=0,v=0;};
enum class Primitive {Triangles, Lines};
struct Batch {Primitive primitive;bool depth;Matrix transform;std::vector<Vertex> vertices;bool surface=false;Material material{};DirectionalLight light{};};
class DrawList {
 std::vector<Batch> batches_;
 std::vector<std::vector<Vertex>> spare_;
 static constexpr std::size_t retainedLimit_=8*1024*1024;
 void add(Primitive,bool,const Matrix&,std::initializer_list<Vec3>,Color);
 Batch& append(Primitive,bool,const Matrix&);
public:
 const auto& batches()const{return batches_;}
 void clear();
 std::size_t retainedVertexBytes()const;
 void environmentTint(double light,Color fog,double fogAmount);
 void insertWorldOverlay(const DrawList& overlay);
 void triangle(Vec3 a,Vec3 b,Vec3 c,Color color,const Matrix& transform,bool depth=true);
 void line(Vec3 a,Vec3 b,Color color,const Matrix& transform,bool depth=true);
 void rectangle(double x,double y,double w,double h,Color color,const Matrix& screen);
 void mesh(const Mesh&,const math::Transform&,double scale,const Material&,const DirectionalLight&,const Matrix& viewProjection);
 void box(Vec3 center,Vec3 dimensions,Color color,const Matrix& viewProjection);
};
struct RenderStats { std::size_t drawCalls=0, vertexUploads=0, vertexBytes=0, textureUploads=0, textureHits=0, textureEvictions=0, cachedTextureBytes=0; };
class Renderer {
public:
 virtual ~Renderer()=default;
 virtual void begin(int width,int height,Color clear)=0;
 virtual void draw(const DrawList&)=0;
 virtual Color readPixel(int x,int y)=0; // top-left pixel origin; before present
 virtual std::string version()const=0;
 virtual RenderStats stats()const{return {};}
};
}
