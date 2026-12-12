#include "labadi/Physics.hpp"
#include <algorithm>
#include <cmath>
namespace labadi::physics {
float pointSegmentDistance(Vec2 p,Vec2 a,Vec2 b){
 const float dx=b.x-a.x,dy=b.y-a.y,den=dx*dx+dy*dy;
 float t=den>0?std::clamp(((p.x-a.x)*dx+(p.y-a.y)*dy)/den,0.f,1.f):0.f;
 return distance(p,{a.x+t*dx,a.y+t*dy});
}
bool circleBox(Vec2 p,float r,const Box& b){
 const float x=std::clamp(p.x,b.center.x-b.halfWidth,b.center.x+b.halfWidth);
 const float y=std::clamp(p.y,b.center.y-b.halfHeight,b.center.y+b.halfHeight);
 return distance(p,{x,y})<r;
}
bool overlaps(const Box&a,const Box&b,float margin){
 return std::abs(a.center.x-b.center.x)<a.halfWidth+b.halfWidth+margin&&
        std::abs(a.center.y-b.center.y)<a.halfHeight+b.halfHeight+margin;
}
Vec2 slide(Vec2 origin,Vec2 desired,float radius,const std::vector<Box>& walls){
 auto blocked=[&](Vec2 p){for(const auto&box:walls)if(circleBox(p,radius,box))return true;return false;};
 if(!blocked(desired))return desired;
 Vec2 x{desired.x,origin.y};if(!blocked(x))return x;
 Vec2 y{origin.x,desired.y};if(!blocked(y))return y;
 return origin;
}
}
