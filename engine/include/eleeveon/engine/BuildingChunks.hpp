#pragma once
#include "SpatialGrid.hpp"
namespace eleeveon::engine {
// Index immutable building centres; expand queries by largest footprint radius.
class BuildingChunks {
 SpatialGrid grid_{256}; float extent_=0;
public:
 void clear(){grid_.clear();extent_=0;}
 void insert(float x,float z,float w,float d,std::size_t id){grid_.insert(x,z,id);extent_=std::max(extent_,std::hypot(w,d)*.5f);}
 std::vector<std::size_t> nearby(float x,float z,float radius)const{return grid_.candidates(x,z,std::max(0.f,radius)+extent_);}
};
}
