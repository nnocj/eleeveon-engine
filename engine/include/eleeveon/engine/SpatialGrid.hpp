#pragma once
#include <map>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstddef>
#include <stdexcept>
namespace eleeveon::engine {
// Immutable point index after construction; coordinates and radius in metres.
class SpatialGrid {
 float cell_; std::map<std::pair<int,int>,std::vector<std::size_t>> cells_;
 int cell(float v) const { return static_cast<int>(std::floor(v/cell_)); }
public:
 explicit SpatialGrid(float size=64):cell_(size){if(!(size>0)||!std::isfinite(size))throw std::invalid_argument("cell size");}
 void clear(){cells_.clear();}
 void insert(float x,float z,std::size_t id){cells_[{cell(x),cell(z)}].push_back(id);}
 std::vector<std::size_t> candidates(float x,float z,float r) const {
  std::vector<std::size_t> out; if(r<0||!std::isfinite(r))return out;
  for(int i=cell(x-r);i<=cell(x+r);++i)for(int j=cell(z-r);j<=cell(z+r);++j){auto it=cells_.find({i,j});if(it!=cells_.end())out.insert(out.end(),it->second.begin(),it->second.end());}
  std::sort(out.begin(),out.end());return out;
 }
};
}
