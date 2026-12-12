#pragma once
#include "Terrain.hpp"
#include "VegetationGeometry.hpp"
namespace eleeveon::engine {
enum class Habitat { Beach, Wetland, Grassland, Rocky, Farm };
enum class Crop { Maize, Cassava, Cocoa };
struct FarmPlot { unsigned id; Point2 center; Crop crop; float halfExtent=60; };
inline Habitat habitat(float coast,float height,float slope){if(height>35||slope>.35f)return Habitat::Rocky;if(coast<100&&height<1)return Habitat::Beach;if(coast<260&&height<1.5f)return Habitat::Wetland;return Habitat::Grassland;}
inline bool farmEligible(float coast,float height,float slope){return coast>350&&height>1.5f&&height<15&&slope<.08f;}
inline std::vector<Point2> cropRows(const FarmPlot& f){std::vector<Point2> out;for(float x=-f.halfExtent+10;x<f.halfExtent;x+=20)for(float z=-f.halfExtent+10;z<f.halfExtent;z+=20)out.push_back({f.center.x+x,f.center.z+z});return out;}
inline float coastDistance(Point2 p,const std::vector<Coast>& coasts){float d=1e9f;for(const auto& c:coasts)if(inside(p,c))for(size_t i=0;i<c.size();++i)d=std::min(d,segmentDistance(p,c[i],c[(i+1)%c.size()]));return d;}
}
