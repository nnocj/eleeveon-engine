// Shared atlas implementation, independent of rendering and Raylib.
#include "eleeveon/engine/RecoveryDestination.hpp"
#include "eleeveon/engine/BoosterWorld.hpp"
#include "eleeveon/engine/InlandTransportRoute.hpp"
#include "eleeveon/engine/UrbanDistricts.hpp"
#include "eleeveon/engine/RegionalSettlements.hpp"
#include "eleeveon/engine/HighwayAlignment.hpp"
#include "eleeveon/engine/SurfaceSafety.hpp"
#include "eleeveon/engine/MapCartography.hpp"
#include "eleeveon/engine/WorldCoasts.hpp"
#include "eleeveon/engine/CoastTriangulation.hpp"
#include "eleeveon/engine/MaritimeTransit.hpp"
#include "labadi/AtlasData.hpp"
#include "eleeveon/engine/RoadRouting.hpp"
#include "labadi/RoadNetwork.hpp"
#include "labadi/Physics.hpp"
#include "eleeveon/engine/Terrain.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <cstdint>

namespace labadi {
namespace atlas_detail {
inline float sq(float x){return x*x;}
template<class Point> bool inside(Point p,const std::vector<Point>& polygon){
 bool hit=false;int n=int(polygon.size());
 for(int i=0,j=n-1;i<n;j=i++){
  const auto&a=polygon[i],&b=polygon[j];
  if(((a.y>p.y)!=(b.y>p.y))&&(p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x))hit=!hit;
 }
 return hit;
}
template<class Point> float lineDistance(Point p,Point a,Point b){
 float dx=b.x-a.x,dy=b.y-a.y,len=dx*dx+dy*dy;
 if(len<1.f)return std::sqrt(sq(p.x-a.x)+sq(p.y-a.y));
 float t=std::clamp(((p.x-a.x)*dx+(p.y-a.y)*dy)/len,0.f,1.f);
 return std::sqrt(sq(p.x-a.x-t*dx)+sq(p.y-a.y-t*dy));
}
}
template<class Point> AtlasData<Point>::AtlasData(){
 for(const auto& coast:eleeveon::engine::worldCoasts()){
  std::vector<Point> polygon;for(auto p:coast)polygon.push_back({p.x,p.z});islands_.push_back(std::move(polygon));
 }
}
template<class Point> bool AtlasData<Point>::load(const std::string&root){
 routeValid_=false; cachedRoute_.clear(); roads_.clear();places_.clear();buildings_.clear();buildingChunks_.clear();
 std::ifstream in(root+"/roads.csv");if(!in)return false;
 std::string line;
 while(std::getline(in,line)){
  if(line.empty()||line[0]=='#'||line.rfind("id,",0)==0)continue;
  std::stringstream ss(line);std::string id,kind,forward,backward,level,coords;
  if(!std::getline(ss,id,',')||!std::getline(ss,kind,',')||!std::getline(ss,forward,',')||!std::getline(ss,backward,',')||!std::getline(ss,level,',')||!std::getline(ss,coords))continue;
  Road r;r.id=id;r.kind=kind;
  try{r.forward=std::stoi(forward);r.backward=std::stoi(backward);r.level=std::stoi(level);
   std::stringstream lineCoords(coords);std::string point;
   while(std::getline(lineCoords,point,'|')){auto sem=point.find(':');if(sem==std::string::npos)continue;r.path.push_back({std::stof(point.substr(0,sem)),std::stof(point.substr(sem+1))});}
  }catch(...){continue;}
  if(r.path.size()>1)roads_.push_back(std::move(r));
 }
 { using namespace eleeveon::engine; Terrain terrain(worldCoasts());
 std::vector<Point2> nodes; for(const auto& r:roads_)if(r.level==0&&r.kind!="rail_tunnel"&&r.kind!="road_tunnel")for(auto p:r.path)nodes.push_back({p.x,p.y});
 std::vector<std::vector<RegionalStreet>> districts;
 for(const auto& site:developmentSites){districts.push_back(regionalStreets(terrain,site));for(const auto& street:districts.back()){
 Road r; r.id=street.id;r.kind="arterial";r.path={{street.a.x,street.a.z},{street.b.x,street.b.z}};roads_.push_back(std::move(r));
 }}
 for(const auto& link:regionalConnections(terrain,nodes,districts)){Road r;r.id=link.id;r.kind=link.bridge?"bridge":"arterial";r.level=link.bridge?2:0;r.forward=r.backward=2;for(auto p:highwayAlignment(terrain,link))r.path.push_back({p.x,p.z});roads_.push_back(std::move(r));}
 }
 // Terminal service road stays west of the active runway and connects to the regional road network.
 { Road service;service.id="aerospace-terminal-service";service.kind="arterial";service.path={{55150.f,29000.f},{55150.f,33500.f}};roads_.push_back(service);
  float best=1e30f;Point anchor{};bool found=false;
  for(const auto& road:roads_)if(road.id!=service.id&&road.level==0&&road.kind!="road_tunnel"&&road.kind!="rail_tunnel")for(auto pt:road.path){if(pt.x>=55000.f)continue;float d=std::hypot(pt.x-55150.f,pt.y-33500.f);if(d<best){best=d;anchor=pt;found=true;}}
  if(found){Road link;link.id="aerospace-terminal-access";link.kind="bridge";link.level=2;link.path={anchor,{55150.f,33500.f}};roads_.push_back(link);}
 }
 // Oversized recovery transport deck, independent of ordinary road traffic.
 { using namespace eleeveon::engine::space; Road heavy;heavy.id=inlandTransportRoadId;heavy.kind="bridge";heavy.level=2;
  for(auto pt:inlandRoadPath())heavy.path.push_back({pt.x,pt.z});roads_.push_back(std::move(heavy)); }
 std::ifstream landmarks(root+"/places.csv");
 while(std::getline(landmarks,line)){
  if(line.empty()||line[0]=='#'||line.rfind("name,",0)==0)continue;
  std::stringstream ss(line);std::string name,kind,x,y;
  if(!std::getline(ss,name,',')||!std::getline(ss,kind,',')||!std::getline(ss,x,',')||!std::getline(ss,y))continue;
  try{places_.push_back({name,kind,{std::stof(x),std::stof(y)}});}catch(...){}
 }
 places_.push_back({"Aerospace Terminal","spaceport",{55300.f,28280.f}});
 places_.push_back({"Aerospace Assembly Staging","spaceport",{55150.f,32000.f}});
 places_.push_back({"East Coastal Aerospace Receiving Bay","spaceport",{float(eleeveon::engine::region::metresToAtlas(eleeveon::engine::space::inlandReceivingX)),float(eleeveon::engine::region::metresToAtlas(eleeveon::engine::space::inlandReceivingZ))}});
 places_.push_back({"Marine Recovery Pier","spaceport",{15500.f,16500.f}});
 places_.push_back({"Aerospace Recovery Runway","spaceport",{55700.f,28280.f}});
 for(auto d:{eleeveon::engine::space::verticalCrewPad,eleeveon::engine::space::capsuleLandField,eleeveon::engine::space::capsuleOceanZone,eleeveon::engine::space::crewCaptureTower,eleeveon::engine::space::boosterLandingSite})places_.push_back({d.name,"spaceport",{float(d.x*10),float(d.z*10)}});
 // Authored district footprints take precedence over procedural infill.
 std::ifstream authored(root+"/buildings.csv");
 while(std::getline(authored,line)){
  if(line.empty()||line[0]=='#'||line.rfind("id,",0)==0)continue;
  std::stringstream ss(line);std::string id,visual,kind,x,y,w,d,f;
  if(!std::getline(ss,id,',')||!std::getline(ss,visual,',')||!std::getline(ss,kind,',')||!std::getline(ss,x,',')||!std::getline(ss,y,',')||!std::getline(ss,w,',')||!std::getline(ss,d,',')||!std::getline(ss,f,','))continue;
  try{Building b;b.id=id;b.visual=visual;b.kind=kind;b.position={std::stof(x),std::stof(y)};b.width=std::stof(w);b.depth=std::stof(d);b.floors=std::stoi(f);b.heightMeters=b.floors*3.4f;
   if(!(b.width>0&&b.depth>0&&b.floors>0&&b.floors<=60))continue;
   bool safe=eleeveon::engine::landFootprint({b.position.x,b.position.y},b.width/2,b.depth/2,eleeveon::engine::worldCoasts());
   for(const auto& road:roads_){if(road.kind=="rail_tunnel")continue;labadi::roads::Road r;r.kind=road.kind;r.level=road.level;for(auto pt:road.path)r.path.push_back({pt.x,pt.y});if(labadi::roads::pathNearBox(r,{b.position.x,b.position.y},b.width/2,b.depth/2,24.f))safe=false;}
   for(const auto& old:buildings_)if(old.id==b.id||(std::abs(old.position.x-b.position.x)<(old.width+b.width)/2+22&&std::abs(old.position.y-b.position.y)<(old.depth+b.depth)/2+22))safe=false;
   if(safe)buildings_.push_back(std::move(b));
  }catch(...){}
 }
 // Dedicated urban plans use the same clearance rules as authored footprints.
 for(const auto& place:places_)for(const auto& lot:eleeveon::engine::plannedSettlement(place.name,place.position.x,place.position.y)){
  Building b; b.id=lot.id;b.visual=lot.visual;b.kind=lot.kind;b.position={lot.x,lot.y};b.width=lot.width;b.depth=lot.depth;b.floors=lot.floors;b.heightMeters=b.floors*3.4f;
  bool safe=!eleeveon::engine::space::recoveryFacilityClearance(lot.x*.1,lot.y*.1,std::hypot(lot.width,lot.depth)*.05+20.)&&eleeveon::engine::landFootprint({lot.x,lot.y},lot.width/2,lot.depth/2,eleeveon::engine::worldCoasts());
  for(const auto& road:roads_){if(!safe)break;if(road.kind=="rail_tunnel")continue;labadi::roads::Road r;r.kind=road.kind;r.level=road.level;for(auto pt:road.path)r.path.push_back({pt.x,pt.y});if(labadi::roads::pathNearBox(r,{lot.x,lot.y},lot.width/2,lot.depth/2,24.f))safe=false;}
  for(const auto& old:buildings_)if(old.id==b.id||(std::abs(old.position.x-lot.x)<(old.width+lot.width)/2+22&&std::abs(old.position.y-lot.y)<(old.depth+lot.depth)/2+22)){safe=false;break;}
  if(safe)buildings_.push_back(std::move(b));
 }
 // Stable buildings are generated once, not independently during every draw.
 // All footprints are kept off road surfaces and avoid neighbouring buildings.
 unsigned buildingIndex=0;
 for(const auto& place:places_){
  if(place.kind=="district"||place.kind=="landmark"||place.kind=="mountain"||place.kind=="station"||place.kind=="airport"||place.kind=="spaceport")continue;
  const bool cbd=place.name=="Old Site CBD"||place.name=="New Site City";
  const bool coastal=place.name=="Labadi Beach";
  const int count=cbd?51:(coastal?34:25);
  for(int k=0;k<count;k++){
   float angle=(k*2.39996323f)+(cbd?.2f:0.f);
   float radial=150+(k%9)*86.f;
   Point at{place.position.x+std::cos(angle)*radial,place.position.y+std::sin(angle)*radial};
   const bool tall=cbd&&(k%4==0||k%7==0);
   const bool high=coastal&&(k%11==0);
   const float w=tall?86.f:high?75.f:47.f+(k%4)*8.f;
   const float d=tall?77.f:high?67.f:43.f+(k%3)*10.f;
   float extent=std::hypot(w,d)*.55f+14.f;
   if(eleeveon::engine::space::recoveryFacilityClearance(at.x*.1,at.y*.1,extent*.1+20.))continue;
   if(!eleeveon::engine::landFootprint({at.x,at.y},w/2,d/2,eleeveon::engine::worldCoasts()))continue;
   bool safe=true;
   for(const auto&road:roads_){
    if(road.kind=="rail_tunnel")continue;
    labadi::roads::Road r; r.kind=road.kind;r.level=road.level;
    for(auto pt:road.path)r.path.push_back({pt.x,pt.y});
    // Visual overhead ramps still need ground clearance below them.
    if(labadi::roads::pathNearBox(r,{at.x,at.y},w*.5f,d*.5f,24.f)){safe=false;break;}
   }
   if(!safe)continue;
   for(const auto&b:buildings_){
    if(std::abs(b.position.x-at.x)<(b.width+w)*.5f+22.f&&std::abs(b.position.y-at.y)<(b.depth+d)*.5f+22.f){safe=false;break;}
   }
   if(!safe)continue;
   Building b;b.id="building_"+std::to_string(buildingIndex++);
   b.position=at;b.width=w;b.depth=d;
   b.floors=tall?16+(k%9)*6:high?12+(k%5)*4:1+k%5;
   b.heightMeters=b.floors*3.4f;
   b.kind=place.kind;
   if(tall)b.visual="tower";
   else if(high)b.visual="apartment";
   else if(place.kind=="industrial")b.visual=k%3==0?"factory":"warehouse";
   else if(place.kind=="port")b.visual="warehouse";
   else if(place.kind=="city")b.visual=k%3==0?"apartment":k%4==0?"shops":"bungalow";
   else b.visual=k%6==0?"school":k%4==0?"market":k%3==0?"village_house":"house";
   buildings_.push_back(std::move(b));
  }
 }
 for(std::size_t i=0;i<buildings_.size();++i){const auto& b=buildings_[i];buildingChunks_.insert(b.position.x,b.position.y,b.width,b.depth,i);}
 return roads_.size()>=10&&places_.size()>=5;
}
template<class Point> bool AtlasData<Point>::onLandOrBridge(Point p)const{
 if(!eleeveon::engine::validSavedPosition({p.x,p.y}))return false;
 if(eleeveon::engine::aerospacePavement(p.x*.1f,p.y*.1f))return true;
 for(const auto&land:islands_)if(atlas_detail::inside(p,land))return true;
 for(const auto&r:roads_){
  if(r.kind!="bridge"&&r.kind!="road_tunnel")continue;
  for(size_t i=1;i<r.path.size();i++)if(atlas_detail::lineDistance(p,r.path[i-1],r.path[i])<(r.id==eleeveon::engine::space::inlandTransportRoadId?120.f:r.kind=="road_tunnel"?80.f:78.f))return true;
 }
 return false;
}
template<class Point> bool AtlasData<Point>::walkable(Point pos,float radius)const{
 if(eleeveon::engine::space::boosterGroundObstacle(pos.x*.1,pos.y*.1,radius*.1))return false;
 if(!onLandOrBridge(pos))return false;
 for(auto i:nearbyBuildings(pos,radius)){const auto& b=buildings_[i];
  if(labadi::physics::circleBox({pos.x,pos.y},radius,{{b.position.x,b.position.y},b.width*.5f,b.depth*.5f}))return false;
 }
 return true;
}
template<class Point> const std::vector<eleeveon::engine::RoutePoint>& AtlasData<Point>::navigationRoute(Point start,Point end) const {
 using namespace eleeveon::engine; RoutePoint a{start.x,start.y},b{end.x,end.y};
 if(!routeValid_||routeDistance(a,routeStart_)>80.f||routeDistance(b,routeEnd_)>.01f){
 std::vector<RouteRoad> network;for(const auto& r:roads_)if(r.kind!="rail_tunnel"){RouteRoad road{r.level,r.forward,r.backward,{}};for(auto p:r.path)road.path.push_back({p.x,p.y});network.push_back(std::move(road));}cachedRoute_=roadRoute(network,a,b);routeStart_=a;routeEnd_=b;routeValid_=true;}
 return cachedRoute_;
}
}
