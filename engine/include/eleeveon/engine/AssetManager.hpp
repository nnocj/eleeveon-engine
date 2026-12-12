#pragma once
#include "raylib.h"
#include "RaylibModels.hpp"
namespace eleeveon::engine {
// Compatibility facade: existing gameplay still uses Raylib types here, while
// resource resolution, residency, placement and drawing protocol are native.
class AssetManager {
 backends::raylib::ModelBackend backend_;
 graphics::ModelCache cache_{backend_,assets::Resolver({"assets"})};
public:
 AssetManager()=default;AssetManager(const AssetManager&)=delete;AssetManager& operator=(const AssetManager&)=delete;
 bool draw(const std::string& path,Vector3 p,float h,float yaw,::Color c){const std::string prefix="assets/";if(path.compare(0,prefix.size(),prefix)!=0)return false;return cache_.draw(path.substr(prefix.size()),{p.x,p.y,p.z},h,yaw*math::pi/180,{c.r,c.g,c.b,c.a});}
 void endFrame(unsigned idle=1800,std::size_t limit=64){cache_.endFrame(idle,limit);}
 std::size_t count()const{return cache_.count();}
 void clear(){cache_.clear();}
};
inline AssetManager& worldAssets(){static AssetManager cache;return cache;}
}
