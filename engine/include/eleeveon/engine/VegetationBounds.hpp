#pragma once
#include "VegetationGeometry.hpp"
namespace eleeveon::engine {
inline float vegetationRadius(const Plant& p){
 auto length=[](PlantPoint v){return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z);};
 float r=p.height;
 for(const auto& b:p.branches)r=std::max(r,std::max(length(b.a),length(b.b))+b.radius);
 for(const auto& c:p.crowns)r=std::max(r,length(c.center)+c.radius);
 return r;
}
}
