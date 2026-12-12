#pragma once
#include <cmath>
namespace eleeveon::engine {
struct CullVec {float x,y,z;};
inline CullVec sub(CullVec a,CullVec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline float dot(CullVec a,CullVec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline CullVec cross(CullVec a,CullVec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline CullVec unit(CullVec a){float n=std::sqrt(dot(a,a));return n>1e-6f?CullVec{a.x/n,a.y/n,a.z/n}:CullVec{};}
struct ViewCulling {
 CullVec origin,forward,right,up; float halfY,halfX; bool ortho,valid;
 ViewCulling(CullVec eye,CullVec target,CullVec vertical,float fovy,float aspect,bool orthographic):origin(eye),forward(unit(sub(target,eye))),right(unit(cross(forward,vertical))),up(cross(right,forward)),halfY(orthographic?fovy*.5f:std::tan(fovy*.00872664626f)),halfX(halfY*aspect),ortho(orthographic),valid(dot(right,right)>.5f&&halfY>0&&aspect>0){}
 bool visible(CullVec center,float radius)const{if(!valid)return true;auto d=sub(center,origin);float z=dot(d,forward),x=std::abs(dot(d,right)),y=std::abs(dot(d,up));if(z < -radius)return false;if(ortho)return x<=halfX+radius&&y<=halfY+radius;return x<=z*halfX+radius*std::sqrt(1+halfX*halfX)&&y<=z*halfY+radius*std::sqrt(1+halfY*halfY);}
};
}
