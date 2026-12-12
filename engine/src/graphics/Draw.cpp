#include "eleeveon/graphics/Draw.hpp"
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <limits>
namespace eleeveon::graphics {
Matrix identity(){return {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};}
Matrix multiply(const Matrix&a,const Matrix&b){Matrix r{};for(int c=0;c<4;c++)for(int i=0;i<4;i++)for(int k=0;k<4;k++)r[c*4+i]+=a[k*4+i]*b[c*4+k];return r;}
Matrix perspective(double f,double a,double n,double z){if(!(std::isfinite(f)&&std::isfinite(a)&&std::isfinite(n)&&std::isfinite(z)&&f>0&&f<math::pi&&a>0&&n>0&&z>n))throw std::invalid_argument("invalid perspective");double s=1/std::tan(f/2);return {s/a,0,0,0,0,s,0,0,0,0,-(z+n)/(z-n),-1,0,0,-2*z*n/(z-n),0};}
Matrix lookAt(Vec3 eye,Vec3 target,Vec3 up){if(!eye.finite()||!target.finite()||!up.finite())throw std::invalid_argument("invalid camera");auto f=(target-eye).normalized(),s=f.cross(up).normalized(),u=s.cross(f);return {s.x,u.x,-f.x,0,s.y,u.y,-f.y,0,s.z,u.z,-f.z,0,-s.dot(eye),-u.dot(eye),f.dot(eye),1};}
Matrix screenProjection(int w,int h){if(w<=0||h<=0)throw std::invalid_argument("invalid viewport");return {2./w,0,0,0,0,-2./h,0,0,0,0,1,0,-1,1,0,1};}
std::size_t DrawList::retainedVertexBytes()const{std::size_t bytes=0;for(auto& v:spare_)bytes+=v.capacity()*sizeof(Vertex);return bytes;}
void DrawList::clear(){
 // Preserve draw order and the largest useful sequential allocations across frames.
 // Discard unused storage from older scenes; the idle pool never exceeds 8 MiB.
 spare_.clear();std::size_t bytes=0;for(auto it=batches_.rbegin();it!=batches_.rend();++it){auto& v=it->vertices;auto cap=v.capacity();if(!cap||cap>(retainedLimit_-bytes)/sizeof(Vertex)||spare_.size()>=512)continue;bytes+=cap*sizeof(Vertex);v.clear();spare_.push_back(std::move(v));}batches_.clear();
}
Batch& DrawList::append(Primitive p,bool depth,const Matrix& m){
 for(auto v:m)if(!std::isfinite(v)||std::abs(v)>std::numeric_limits<float>::max())throw std::invalid_argument("invalid transform");
 batches_.push_back({p,depth,m,{}});auto& b=batches_.back();if(!spare_.empty()){b.vertices=std::move(spare_.back());spare_.pop_back();}return b;
}
void DrawList::add(Primitive p,bool depth,const Matrix&m,std::initializer_list<Vec3> pts,Color c){
 for(auto v:pts)if(!v.finite()||std::abs(v.x)>std::numeric_limits<float>::max()||std::abs(v.y)>std::numeric_limits<float>::max()||std::abs(v.z)>std::numeric_limits<float>::max())throw std::invalid_argument("invalid vertex");
 if(batches_.empty()||batches_.back().surface||batches_.back().primitive!=p||batches_.back().depth!=depth||batches_.back().transform!=m)append(p,depth,m);
 auto& out=batches_.back().vertices;const float r=c.r/255.f,g=c.g/255.f,b=c.b/255.f,a=c.a/255.f;for(auto v:pts)out.push_back({float(v.x),float(v.y),float(v.z),r,g,b,a});
}
void DrawList::environmentTint(double light,Color fog,double fogAmount){
 if(!std::isfinite(light)||!std::isfinite(fogAmount))throw std::invalid_argument("invalid environment tint");
 light=std::clamp(light,0.,1.);fogAmount=std::clamp(fogAmount,0.,1.);
 for(auto& b:batches_)if(b.depth){for(auto& v:b.vertices){v.r=float(v.r*light*(1-fogAmount)+fog.r/255.*fogAmount);v.g=float(v.g*light*(1-fogAmount)+fog.g/255.*fogAmount);v.b=float(v.b*light*(1-fogAmount)+fog.b/255.*fogAmount);}}
}
void DrawList::insertWorldOverlay(const DrawList& overlay){auto it=std::find_if(batches_.begin(),batches_.end(),[](const Batch& b){return !b.depth;});batches_.insert(it,overlay.batches_.begin(),overlay.batches_.end());}
void DrawList::triangle(Vec3 a,Vec3 b,Vec3 c,Color color,const Matrix&m,bool d){add(Primitive::Triangles,d,m,{a,b,c},color);}
void DrawList::line(Vec3 a,Vec3 b,Color c,const Matrix&m,bool d){add(Primitive::Lines,d,m,{a,b},c);}
void DrawList::rectangle(double x,double y,double w,double h,Color c,const Matrix&m){if(!(w>=0&&h>=0))throw std::invalid_argument("invalid rectangle");add(Primitive::Triangles,false,m,{{x,y,0},{x+w,y,0},{x+w,y+h,0},{x,y,0},{x+w,y+h,0},{x,y+h,0}},c);}
void DrawList::mesh(const Mesh& mesh,const math::Transform& t,double scale,const Material& mat,const DirectionalLight& light,const Matrix& m){
 mesh.validate();if(mat.texture)mat.texture->validate();if(!std::isfinite(scale)||scale<=0||!t.translation.finite()||!light.towardLight.finite()||!std::isfinite(light.ambient)||!std::isfinite(light.intensity)||light.ambient<0||light.ambient>1||light.intensity<0||light.intensity>1)throw std::invalid_argument("invalid surface settings");
 auto dir=light.towardLight.normalized();auto q=t.rotation.normalized();auto finiteFloat=[](double v){return std::isfinite(v)&&std::abs(v)<=std::numeric_limits<float>::max();};for(auto v:m)if(!finiteFloat(v))throw std::invalid_argument("invalid transform");
 Batch b{Primitive::Triangles,true,m,{}};b.surface=true;b.material=mat;b.light={dir,light.ambient,light.intensity};b.vertices.reserve(mesh.indices.size());auto c=mat.tint;
 for(auto i:mesh.indices){auto& v=mesh.vertices[i];auto p=t.translation+q.rotate(v.position*scale),n=q.rotate(v.normal.normalized());if(!finiteFloat(p.x)||!finiteFloat(p.y)||!finiteFloat(p.z)||!finiteFloat(v.uv.u)||!finiteFloat(v.uv.v))throw std::invalid_argument("surface vertex out of range");b.vertices.push_back({float(p.x),float(p.y),float(p.z),c.r/255.f,c.g/255.f,c.b/255.f,c.a/255.f,float(n.x),float(n.y),float(n.z),float(v.uv.u),float(v.uv.v)});}batches_.push_back(std::move(b));
}
void DrawList::box(Vec3 c,Vec3 d,Color color,const Matrix&m){if(!c.finite()||!d.finite()||d.x<=0||d.y<=0||d.z<=0)throw std::invalid_argument("invalid box");Vec3 v[8];for(int i=0;i<8;i++)v[i]=c+Vec3{(i&1?1:-1)*d.x/2,(i&2?1:-1)*d.y/2,(i&4?1:-1)*d.z/2};const int faces[6][4]={{0,2,3,1},{4,5,7,6},{0,4,6,2},{1,3,7,5},{0,1,5,4},{2,6,7,3}};for(int i=0;i<6;i++){auto f=faces[i];double shade=0.55+0.09*i;Color k{static_cast<unsigned char>(color.r*shade),static_cast<unsigned char>(color.g*shade),static_cast<unsigned char>(color.b*shade),color.a};add(Primitive::Triangles,true,m,{v[f[0]],v[f[1]],v[f[2]],v[f[0]],v[f[2]],v[f[3]]},k);}}
}
