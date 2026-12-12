#pragma once
#include <cmath>
namespace eleeveon::engine {
struct VehicleFootprint { float x,z,heading,width,length; };
// Separating axis test, using the actual body width and length, not a length-sized circle.
inline float vehicleContactDepth(VehicleFootprint a, VehicleFootprint b){
 const float as=std::sin(a.heading), ac=std::cos(a.heading), bs=std::sin(b.heading), bc=std::cos(b.heading);
 const float dx=b.x-a.x,dz=b.z-a.z;
 if(std::abs(dx)>(a.length+a.width+b.length+b.width)*.5f || std::abs(dz)>(a.length+a.width+b.length+b.width)*.5f)return -1;
 float depth=1e9f;
 const float axes[4][2]={{ac,-as},{as,ac},{bc,-bs},{bs,bc}};
 for(const auto& axis:axes){float x=axis[0],z=axis[1];float r=.5f*(a.width*std::abs(x*ac-z*as)+a.length*std::abs(x*as+z*ac)+b.width*std::abs(x*bc-z*bs)+b.length*std::abs(x*bs+z*bc));float d=r-std::abs(dx*x+dz*z);if(d<=0)return d;if(d<depth)depth=d;}
 return depth;
}
inline bool vehicleMoveBlocked(VehicleFootprint from,VehicleFootprint to,VehicleFootprint obstacle){
 const float old=vehicleContactDepth(from,obstacle);
 const float next=vehicleContactDepth(to,obstacle);
 return next>0 && (old<=0 || next>=old-0.0001f);
}
}
