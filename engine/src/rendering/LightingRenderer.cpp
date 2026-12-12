#include "SceneRenderInternal.hpp"
#include "eleeveon/engine/VehicleController.hpp"
#include "eleeveon/engine/WeatherSystem.hpp"
#include "eleeveon/engine/RoadEngineering.hpp"
#include "eleeveon/engine/NetworkProfiles.hpp"
#include <map>
#include "eleeveon/engine/LocalLighting.hpp"
#include <cmath>
#include <algorithm>
namespace labadi {
LightFunction worldLighting(const Atlas& atlas,const Camera3D& cam,float light,bool lamps,Color sky,const eleeveon::engine::WeatherEffects& weather,const std::vector<eleeveon::engine::DrivenVehicle>& fleet){
 const auto& profiles=roadProfiles(atlas);
 static const auto lights=[&]{std::map<std::pair<int,int>,std::vector<eleeveon::engine::Point3>> out;for(size_t k=0;k<profiles.size();++k){if(atlas.roads()[k].kind=="gravel")continue;auto& r=profiles[k];for(size_t i=12;i<r.sections.size();i+=12){auto q=eleeveon::engine::roadEdge(r.sections[i],r.width/2+12);eleeveon::engine::Point3 p{q.x*S,r.heights[i]+7,q.z*S};out[{int(std::floor(p.x/24)),int(std::floor(p.z/24))}].push_back(p);}}return out;}();
 resetGpuLights(cam.position);
 if(renderQuality().surfaceTextures){if(lamps){for(int x=int(std::floor((cam.position.x-100)/24));x<=int(std::floor((cam.position.x+100)/24));++x)for(int z=int(std::floor((cam.position.z-100)/24));z<=int(std::floor((cam.position.z+100)/24));++z){auto cell=lights.find({x,z});if(cell!=lights.end())for(auto l:cell->second)if(std::hypot(l.x-cam.position.x,l.z-cam.position.z)<100.f)addGpuLight({l.x,l.y,l.z},{0,0,0},24.f,.65f);}}for(const auto& v:fleet)if(v.lights)addGpuLight({v.motion.x,v.height+.65f,v.motion.z},{std::sin(v.motion.heading),0,std::cos(v.motion.heading)},35.f,.8f);}
 std::vector<eleeveon::engine::DrivenVehicle> nearbyLit;for(const auto& v:fleet)if(v.lights&&std::hypot(v.motion.x-cam.position.x,v.motion.z-cam.position.z)<eleeveon::engine::skylineRange(renderQuality())+40)nearbyLit.push_back(v);
 return [light,lamps,sky,cam,weather,nearbyLit=std::move(nearbyLit)](Color c,Vector3 p){float intensity=light;if(lamps){int x=int(std::floor(p.x/24)),z=int(std::floor(p.z/24));for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j){auto it=lights.find({x+i,z+j});if(it!=lights.end())for(auto l:it->second)intensity+=1.8f*eleeveon::engine::lampContribution({p.x,p.y,p.z},l,24);}}for(const auto& v:nearbyLit)if(std::abs(p.x-v.motion.x)<40&&std::abs(p.z-v.motion.z)<40)intensity+=1.5f*(renderQuality().contactShadows?eleeveon::engine::spotLight(p.x-v.motion.x,p.y-v.height-.65f,p.z-v.motion.z,v.motion.heading,35.f):eleeveon::engine::headlightContribution(p.x-v.motion.x,p.z-v.motion.z,v.motion.heading)); intensity=std::min(1.f,intensity);float vis=eleeveon::engine::visibility(std::hypot(p.x-cam.position.x,p.z-cam.position.z),weather.fog);return Color{(unsigned char)(c.r*intensity*vis+sky.r*(1-vis)),(unsigned char)(c.g*intensity*vis+sky.g*(1-vis)),(unsigned char)(c.b*intensity*vis+sky.b*(1-vis)),c.a};};
}
}
