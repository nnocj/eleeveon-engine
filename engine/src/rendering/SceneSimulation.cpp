#include "eleeveon/engine/MobilePresentation.hpp"
#include <chrono>
#include "eleeveon/engine/WeatherHazards.hpp"
#include "eleeveon/engine/VehicleContact.hpp"
#include <cstdio>
#include "eleeveon/engine/SimulationBudget.hpp"
#include "eleeveon/engine/RoadTunnel.hpp"
#include "eleeveon/engine/SubseaRoad.hpp"
#include "eleeveon/engine/MaritimeTransit.hpp"
#include "eleeveon/engine/WaterPhysics.hpp"
#include "eleeveon/engine/WorldCoasts.hpp"
#include "eleeveon/engine/FrameTiming.hpp"
#include "SceneRenderInternal.hpp"
#include <algorithm>
#include "eleeveon/engine/SpatialGrid.hpp"
#include <cmath>
#include "labadi/Scene3D.hpp"
#include "labadi/World.hpp"
#include "labadi/Climate.hpp"
#include "labadi/Atlas.hpp"
#include "eleeveon/engine/BuildingGeometry.hpp"
#include "eleeveon/engine/InteriorLayout.hpp"
#include "eleeveon/engine/BuildingServices.hpp"
#include "eleeveon/engine/RoadEngineering.hpp"
#include "eleeveon/engine/RoadEdgeSafety.hpp"
#include "eleeveon/engine/RoadRetaining.hpp"
#include "eleeveon/engine/CharacterGeometry.hpp"
#include "eleeveon/engine/NetworkProfiles.hpp"
#include "eleeveon/engine/FacilityLayout.hpp"
#include "eleeveon/engine/LandmarkSites.hpp"

namespace labadi {
static eleeveon::engine::VehicleFootprint contactFootprint(const eleeveon::engine::DrivenVehicle& v,const eleeveon::engine::VehiclePhysics& m){return {m.x,m.z,m.heading,v.design.width,v.design.length};}

static bool nearRoadProfile(const eleeveon::engine::RoadSurface& r, Vector2 a, Vector2 b){
 return r.overlaps(xy(a),xy(b),r.width+150.f);
}
bool insideDryRoad(const Atlas& atlas,Vector2 p,float feet){const auto& profiles=roadProfiles(atlas);for(size_t i=0;i<profiles.size();++i)if(atlas.roads()[i].kind=="road_tunnel"&&nearRoadProfile(profiles[i],p,p)&&eleeveon::engine::dryRoadBore(profiles[i],xy(p),feet))return true;return false;}
bool Scene3D::onDryTunnel(const Atlas& atlas,Vector2 p)const{return insideDryRoad(atlas,p,body_.height);}
static float roadAndTunnelCeiling(const Atlas& atlas,Vector2 p,float feet,float head){
 using namespace eleeveon::engine;
 const auto& profiles=roadProfiles(atlas);
 float result=ceilingHeight(feet,head,profiles,xy(p));
 for(size_t k=0;k<profiles.size();++k)if(atlas.roads()[k].level==0&&nearRoadProfile(profiles[k],p,p))
 result=std::min(result,tunnelCeiling(profiles[k],terrainFor(atlas),xy(p),feet));
 return result;
}

float Scene3D::ground(const Atlas& atlas,Vector2 p,bool global,float /*cinematic*/)const{if(!global)return 0;const auto& t=terrainFor(atlas);float h=t.height(xy(p));if(driver_<0){using namespace eleeveon::engine;for(int i=0;i<2;++i){auto d=ferryDock(i);if(dockContains(d,xy(p)))h=std::max(h,dockDeckHeight(t.height(d.shore)));auto pose=resortFerryPose(float(GetTime()));if(ferryTerminal(pose)==i){auto g=ferryGangway(i,pose);if(gangwayContains(g,xy(p))){float a=dockDeckHeight(t.height(d.shore)),b=seaLevel+waterWave(pose.p.x*S,pose.p.z*S,float(GetTime()))+vesselHeave(float(GetTime()),2)+.75f;h=std::max(h,a+(b-a)*gangwayFraction(g,xy(p)));}}}}for(auto i:atlas.nearbyBuildings(p,0)){const auto& b=atlas.buildings()[i];if(std::abs(p.x-b.position.x)>b.width/2||std::abs(p.y-b.position.y)>b.depth/2)continue;auto site=buildingSite(t,b);if(accessible(b,site.second-site.first))h=std::max(h,site.second);}if(driver_<0){using namespace eleeveon::engine;for(auto site:landmarkSites)if(site.kind==LandmarkKind::Canopy){float x=(p.x-site.p.x)*S,z=(p.y-site.p.z)*S;if(canopyContains(x,z)){float deck=canopySurface(x,t.height({site.p.x-36/S,site.p.z}),t.height(site.p),t.height({site.p.x+36/S,site.p.z}));if(deck<=body_.height+.65f||!initialized_)h=std::max(h,deck);}}}// The natural seabed must not override the floor of an occupied dry bore.
 if(initialized_&&global_){for(const auto& r:roadProfiles(atlas))if(r.subsea&&nearRoadProfile(r,p,p)&&eleeveon::engine::dryRoadBore(r,xy(p),body_.height))return eleeveon::engine::subseaFloor(r,xy(p));}
 const float feet=initialized_&&global_?body_.height:h;
 for(const auto& r:roadProfiles(atlas)){if(!nearRoadProfile(r,p,p))continue;const float y=r.sample(xy(p));if(y<=feet+.65f)h=std::max(h,y);}return h;}
bool Scene3D::allowsMove(const Atlas& atlas,Vector2 a,Vector2 b)const{
 if(!enabled_)return true;
 if(gateVisible_){using namespace eleeveon::engine;using namespace planet::aviation_global;auto test=[&](Vector2 p){return parkedObstacle(gatePlane_,planet::atlasToGeo(planet::Planet{},p.x*S,p.y*S,gatePlane_.location.alt),driver_>=0?2.:.5);};if(test(b)&&!test(a))return false;}
 if(eleeveon::engine::space::boosterGroundObstacle(b.x*S,b.y*S,driver_>=0?2.:.5)&&!eleeveon::engine::space::boosterGroundObstacle(a.x*S,a.y*S,driver_>=0?2.:.5))return false;
 if(driver_<0){using namespace eleeveon::engine;for(int i=0;i<2;++i){auto d=ferryDock(i);if(dockRailBlocks(d,xy(a),xy(b),body_.height,dockDeckHeight(terrainFor(atlas).height(d.shore))))return false;}}
 if(eleeveon::engine::onFerryDock(xy(b))){if(driver_>=0)return false;return ground(atlas,b,true)<=body_.height+.65f;}
 if(!atlas.onLandOrBridge(b) && !insideDryRoad(atlas,b,body_.height))return driver_<0 && !insideDryRoad(atlas,a,body_.height) && eleeveon::engine::openWater(xy(b),eleeveon::engine::worldCoasts());
 if(driver_<0 && !insideDryRoad(atlas,a,body_.height) && eleeveon::engine::openWater(xy(a),eleeveon::engine::worldCoasts()) && body_.height<0 && !eleeveon::engine::openWater(xy(b),eleeveon::engine::worldCoasts())) { if(ground(atlas,b,true)>1.f)return false; return true; }
 {using namespace eleeveon::engine;const auto& t=terrainFor(atlas);for(auto site:landmarkSites)if(site.kind==LandmarkKind::Canopy){float ax=(a.x-site.p.x)*S,az=(a.y-site.p.z)*S,bx=(b.x-site.p.x)*S,bz=(b.y-site.p.z)*S;float deck=canopySurface(ax,t.height({site.p.x-36/S,site.p.z}),t.height(site.p),t.height({site.p.x+36/S,site.p.z}));if(driver_>=0&&canopyContains(bx,bz))return false;if(canopyRailBlocks(ax,az,bx,bz,body_.height,deck))return false;}}
 for(auto i:atlas.nearbyBuildings(a,std::hypot(b.x-a.x,b.y-a.y)+8/S)){const auto& building=atlas.buildings()[i];
 float ax=(a.x-building.position.x)*S,az=(a.y-building.position.y)*S,bx=(b.x-building.position.x)*S,bz=(b.y-building.position.y)*S,w=building.width*S,d=building.depth*S;
 if(std::min(std::abs(ax),std::abs(bx))>w/2+8||std::min(std::abs(az),std::abs(bz))>d/2+8)continue;
 auto site=buildingSite(terrainFor(atlas),building);float feet=body_.height-site.second;float height=driver_>=0?4.2f:eleeveon::engine::humanCollisionHeight(crouchBlend_);
 if(accessible(building,site.second-site.first)){for(auto f:eleeveon::engine::fixtures(w,d,building.heightMeters,building.visual))if(f.solid&&eleeveon::engine::wallBlocks(f.box,ax,az,bx,bz,feet,.85f,height))return false;for(auto wall:eleeveon::engine::interiorWalls(w,d,building.heightMeters))if(eleeveon::engine::wallBlocks(wall,ax,az,bx,bz,feet,.85f,height))return false;}
 else {eleeveon::engine::BuildingBox solid{0,building.heightMeters/2,0,w,building.heightMeters,d,eleeveon::engine::BuildingPart::Wall};if(eleeveon::engine::wallBlocks(solid,ax,az,bx,bz,feet,.85f,height))return false;}
 }
 float fromGround=ground(atlas,a,true),toGround=ground(atlas,b,true);
 if(!eleeveon::engine::CharacterPhysics::allowsSlope(fromGround,toGround,std::hypot(b.x-a.x,b.y-a.y)*S) && !(driver_<0 && !body_.grounded && toGround<=body_.height+.15f))return false;
 const auto& profiles=roadProfiles(atlas);float feet=body_.height;float clearance=driver_>=0?4.2f:eleeveon::engine::humanCollisionHeight(crouchBlend_);
 for(size_t k=0;k<profiles.size();++k){const auto& r=profiles[k];if(!nearRoadProfile(r,a,b))continue;if(atlas.roads()[k].level>0 && atlas.roads()[k].kind!="gravel" && eleeveon::engine::barrierCrossing(r,xy(a),xy(b),feet,clearance))return false;if(atlas.roads()[k].level==0 && !r.subsea && atlas.roads()[k].kind!="gravel" && eleeveon::engine::hazardousEdgeCrossing(r,terrainFor(atlas),xy(a),xy(b),feet,clearance,&profiles,k))return false;if(atlas.roads()[k].level==0 && eleeveon::engine::tunnelWallCrossing(r,terrainFor(atlas),xy(a),xy(b),feet,clearance))return false;if(atlas.roads()[k].level==0 && !r.subsea && eleeveon::engine::retainingCrossing(r,terrainFor(atlas),xy(a),xy(b),feet,clearance,profiles,k))return false;if(eleeveon::engine::deckSideBlocks(r,xy(a),xy(b),feet,clearance))return false;
 bool supportBlocked=false;r.visitSegments(xy(b),xy(b),12.f,[&](size_t i){if(supportBlocked||i%4!=0)return;auto p=r.sections[i].center;if(std::abs(b.x-p.x)>=12||std::abs(b.y-p.z)>=12)return;float base=terrainFor(atlas).height(p),top=r.heights[i]-.5f;if(eleeveon::engine::roadSupportAllowed(profiles,k,i,base) && feet<top && feet+clearance>base && !(std::abs(a.x-p.x)<12 && std::abs(a.y-p.z)<12))supportBlocked=true;});if(supportBlocked)return false;}
 return true;
}
bool Scene3D::recoverToRoad(const Atlas& atlas,Vector2& p,float maxDistance){
 const auto& profiles=roadProfiles(atlas);const auto& terrain=terrainFor(atlas);
 float best=std::numeric_limits<float>::infinity(),height=0;Vector2 target=p;
 for(size_t k=0;k<profiles.size();++k){if(atlas.roads()[k].level!=0||atlas.roads()[k].kind=="road_tunnel"||atlas.roads()[k].kind=="rail_tunnel"||atlas.roads()[k].kind=="bridge")continue;
 const auto& r=profiles[k];for(size_t i=0;i<r.sections.size();++i){auto q=r.sections[i].center;Vector2 v{q.x,q.z};float d=std::hypot(v.x-p.x,v.y-p.y);if(d>=best||!atlas.walkable(v,15.f))continue;
 float y=r.heights[i];if(std::abs(terrain.height(q)-y)>1.f)continue;
 if(i==0||i+1==r.sections.size())continue;
 if(eleeveon::engine::hazardousRoadEdge(r,terrain,i,-1.f)||eleeveon::engine::hazardousRoadEdge(r,terrain,i,1.f))continue;
 float run=(r.sections[i+1].distance-r.sections[i-1].distance)*S;
 if(run<=0||std::abs(r.heights[i+1]-r.heights[i-1])>run*.08f)continue;
 if(eleeveon::engine::ceilingHeight(y,y+2.f,profiles,q)<y+2.f)continue;
 best=d;target=v;height=y;}}
 if(!std::isfinite(best)||best>maxDistance)return false;p=target;resetPhysics();body_.reset(height);initialized_=true;global_=true;return true;
}
bool Scene3D::quickBoat(Vector2& p,int kind){
 using namespace eleeveon::engine;
 if(!enabled_||driving()||kind<0||kind>=8)return false;
 // Cruise-only test launch in the central shipping channel.
 Point2 q=shippingPath.front();auto spec=vesselSpecs[kind];
 if(kind<=1 && inlandWater(p.x,p.y).depth>0 && navigableWater({p.x,p.y},spec,worldCoasts()))q={p.x,p.y};
 if(!navigableWater(q,spec,worldCoasts()))return false;
 resetPhysics();boatKind_=kind;boat_={q,0,0};p={q.x,q.z};body_.reset(vesselSurface(q,float(GetTime()))+.65f);initialized_=global_=true;return true;
}
bool Scene3D::quickVehicle(const Atlas& atlas,Vector2& p,int kind){
 using namespace eleeveon::engine;
 if(kind<0||kind>5||!enabled_||driving())return false;
 Vector2 target=p;if(!recoverToRoad(atlas,target))return false;
 initFleet(atlas);DrivenVehicle v;v.design=vehicleDesign(static_cast<VehicleKind>(kind));v.motion.spec=v.design.physics;
 v.motion.x=target.x*S;v.motion.z=target.y*S;v.height=ground(atlas,target,true);
 for(const auto& other:fleet_)if(std::abs(v.height-other.height)<2 && vehicleContactDepth(contactFootprint(v,v.motion),contactFootprint(other,other.motion))>0)return false;
 for(const auto& a:traffic_)if(std::abs(v.height-a.vehicle.height)<2 && vehicleContactDepth(contactFootprint(v,v.motion),contactFootprint(a.vehicle,a.vehicle.motion))>0)return false;
 fleet_.push_back(v);driver_=int(fleet_.size())-1;p=target;body_.reset(v.height);return true;
}
void Scene3D::initFleet(const Atlas& atlas){
 if(!fleet_.empty())return;const auto& profiles=roadProfiles(atlas);if(profiles.empty())return;const auto& r=profiles.front();
 for(int i=0;i<6;++i){size_t k=8+i*5;if(k>=r.sections.size())break;auto q=eleeveon::engine::roadEdge(r.sections[k],r.width*.25f);auto a=r.sections[k-1].center,b=r.sections[k].center;eleeveon::engine::DrivenVehicle v;v.design=eleeveon::engine::vehicleDesign(static_cast<eleeveon::engine::VehicleKind>(i));v.motion.spec=v.design.physics;v.motion.x=q.x*S;v.motion.z=q.z*S;v.motion.heading=std::atan2(b.x-a.x,b.z-a.z);v.height=r.heights[k];fleet_.push_back(v);}
}
void Scene3D::updateTraffic(const Atlas& atlas,Vector2 player,float dt){
 using namespace eleeveon::engine;const auto& roads=roadProfiles(atlas);
 if(!trafficReady_){trafficReady_=true;for(size_t k=0;k<roads.size();++k){const auto& r=roads[k];float len=trafficLength(r);if(r.serviceOnly||len<100||atlas.roads()[k].kind=="gravel"||atlas.roads()[k].kind=="rail_tunnel")continue;for(int dir:{-1,1}){TrafficAgent a;a.road=k;a.direction=dir;a.distance=len*(dir>0?.25f:.75f);a.vehicle.design=vehicleDesign(static_cast<VehicleKind>(k%5));a.vehicle.motion.spec=a.vehicle.design.physics;trafficPose(a,r);traffic_.push_back(a);}}}
 static const auto signals=[&]{std::vector<Point2> out;for(size_t i=0;i<atlas.roads().size();++i)for(size_t j=i+1;j<atlas.roads().size();++j){auto& a=atlas.roads()[i];auto& b=atlas.roads()[j];if(a.level!=0||b.level!=0||a.kind=="gravel"||b.kind=="gravel")continue;for(size_t k=1;k<a.path.size();++k)for(size_t l=1;l<b.path.size();++l){Point2 p;if(crossing(xy(a.path[k-1]),xy(a.path[k]),xy(b.path[l-1]),xy(b.path[l]),p)&&std::none_of(out.begin(),out.end(),[&](Point2 q){return std::hypot(p.x-q.x,p.z-q.z)<100;}))out.push_back(p);}}return out;}();
 SpatialGrid trafficIndex(32);for(size_t i=0;i<traffic_.size();++i)trafficIndex.insert(traffic_[i].vehicle.motion.x,traffic_[i].vehicle.motion.z,i);
 static const auto signalIndex=[&]{SpatialGrid grid(64);for(size_t i=0;i<signals.size();++i)grid.insert(signals[i].x*S,signals[i].z*S,i);return grid;}();
 const double signalTime=GetTime();
 trafficPending_.resize(traffic_.size(),0.f); ++trafficTick_;
 for(size_t ai=0;ai<traffic_.size();++ai){auto& a=traffic_[ai]; auto& pending=trafficPending_[ai]; pending+=trafficFrameTime(dt); const unsigned stride=trafficStride(a.vehicle.motion.x-player.x*S,a.vehicle.motion.z-player.y*S); if(!scheduledTraffic(ai,trafficTick_,stride))continue; const float elapsed=std::min(pending,.4f); pending=std::min(.4f,pending-elapsed); if(a.finished){trafficRecover(a,roads,traffic_,std::min(elapsed,.1f));continue;}auto& v=a.vehicle;float gap=1000;const float sn=std::sin(v.motion.heading),cs=std::cos(v.motion.heading);auto obstacle=[&](const DrivenVehicle& b){if(std::abs(b.height-v.height)>2)return;float dx=b.motion.x-v.motion.x,dz=b.motion.z-v.motion.z,forward=dx*sn+dz*cs,side=dx*cs-dz*sn;if(forward>0&&std::abs(side)<(v.design.width+b.design.width)*.5f+.5f)gap=std::min(gap,forward-(v.design.length+b.design.length)*.5f);};for(auto& b:fleet_)obstacle(b);for(auto i:trafficIndex.candidates(v.motion.x,v.motion.z,64.f)){auto& b=traffic_[i];if(&a!=&b)obstacle(b.vehicle);}
 if(atlas.roads()[a.road].level==0&&!trafficGreen(v.motion.heading,signalTime))for(auto i:signalIndex.candidates(v.motion.x,v.motion.z,64.f)){auto j=signals[i];float dx=j.x*S-v.motion.x,dz=j.z*S-v.motion.z,f=dx*sn+dz*cs,side=dx*cs-dz*sn;if(f>8&&std::abs(side)<roads[a.road].width*S*.6f)gap=std::min(gap,f-8);}
 // Substep distant motion, reducing the available gap after each move.
 for(float left=elapsed;left>0.00001f&&!a.finished;){float step=std::min(left,.1f);float before=a.distance;trafficAdvance(a,roads[a.road],step,gap);gap=std::max(0.f,gap-std::abs(a.distance-before));left-=step;}}
}
bool Scene3D::savePopulation() const {
 auto records=population_;for(const auto& p:pedestrians_)records[p.id]={p.distance,dialogue_.relationship(p.id)};
 return eleeveon::engine::writePopulation("labadi-population-v1.save",records);
}
bool Scene3D::loadPopulation(){
 eleeveon::engine::PopulationRecords records;
 if(!eleeveon::engine::readPopulation("labadi-population-v1.save",records))return false;
 population_=std::move(records);dialogue_.clear();pedestrians_.clear();pedestriansReady_=false;talking_=-1;return true;
}
void Scene3D::updatePedestrians(const Atlas& atlas,Vector2 player,float dt,int minute){
 using namespace eleeveon::engine;const auto& roads=roadProfiles(atlas);const auto& terrain=terrainFor(atlas);
 auto safe=[&](const Pedestrian& p){Vector2 q{p.position.x,p.position.z};if(!atlas.onLandOrBridge(q))return false;for(auto i:atlas.nearbyBuildings(q,12.f)){const auto& b=atlas.buildings()[i];if(std::abs(q.x-b.position.x)<b.width/2+8&&std::abs(q.y-b.position.y)<b.depth/2+8)return false;}return true;};
 backgroundClock_+=trafficFrameTime(dt);float backgroundDt=0;if(backgroundClock_>=1){backgroundDt=backgroundClock_;backgroundClock_=0;}
 if(!pedestriansReady_){pedestriansReady_=true;for(size_t k=0;k<roads.size();++k){if(roads[k].serviceOnly||atlas.roads()[k].level!=0||atlas.roads()[k].kind=="motorway")continue;float len=pedestrianLength(roads[k]);if(len<40)continue;for(int i=0;i<4;++i){Pedestrian p;p.road=k;p.id=unsigned(k*4+i+100);p.side=i%2?1:-1;p.direction=i<2?1:-1;p.identity=npcIdentity(p.id,len);p.activity=npcActivity(p.identity,minute);p.distance=npcDestination(p.identity,p.activity);pedestrianPose(p,roads[k]);auto saved=population_.find(p.id);if(saved!=population_.end()){auto candidate=p;candidate.distance=std::clamp(saved->second.distance,0.f,len);pedestrianPose(candidate,roads[k]);if(safe(candidate))p=candidate;dialogue_.restore(p.id,saved->second.relationship);}if(safe(p)){p.height=terrain.height(p.position);pedestrians_.push_back(p);}}}}
 SpatialGrid pedestrianIndex(16),vehicleIndex(16);for(size_t i=0;i<pedestrians_.size();++i)pedestrianIndex.insert(pedestrians_[i].position.x*S,pedestrians_[i].position.z*S,i);for(size_t i=0;i<traffic_.size();++i)vehicleIndex.insert(traffic_[i].vehicle.motion.x,traffic_[i].vehicle.motion.z,i);
 for(auto& p:pedestrians_){if(talking_>=0&& &p==&pedestrians_[talking_]){p.motion=0;continue;}p.activity=npcActivity(p.identity,minute);float target=npcDestination(p.identity,p.activity);if(std::abs(target-p.distance)<.15f){p.motion=0;continue;}p.direction=target>p.distance?1:-1;if(std::hypot(p.position.x-player.x,p.position.z-player.y)*S>300){p.motion=0;if(backgroundDt>0){auto q=p;q.distance=populationAdvance(p.distance,target,backgroundDt);pedestrianPose(q,roads[p.road]);if(safe(q)){q.height=terrain.height(q.position);p=q;}}continue;}pedestrianStep(p,roads[p.road],dt,[&](const Pedestrian& q){if(!safe(q))return false;if(std::abs(terrain.height(q.position)-p.height)>.4f)return false;for(auto i:pedestrianIndex.candidates(q.position.x*S,q.position.z*S,8.f)){const auto& other=pedestrians_[i];if(&other!=&p&&std::hypot(q.position.x-other.position.x,q.position.z-other.position.z)*S<1.2f&&std::hypot(q.position.x-other.position.x,q.position.z-other.position.z)<std::hypot(p.position.x-other.position.x,p.position.z-other.position.z))return false;}for(auto i:vehicleIndex.candidates(q.position.x*S,q.position.z*S,16.f)){const auto& a=traffic_[i];if(std::hypot(q.position.x*S-a.vehicle.motion.x,q.position.z*S-a.vehicle.motion.z)<a.vehicle.design.length*.5f+1)return false;}return true;});p.height=terrain.height(p.position);}
}
eleeveon::engine::AircraftInput Scene3D::civilControls(float dt,eleeveon::engine::AircraftAir air,bool& manual){
 using namespace eleeveon::engine;
 auto axis=[](int positive,int negative){return double(IsKeyDown(positive))-double(IsKeyDown(negative));};
 if(IsKeyPressed(KEY_H))civil_.toggleLandingGuide();
 if(IsKeyPressed(KEY_Y)){engineOn_=!engineOn_;if(!engineOn_)throttle_=0;}
 if(IsKeyPressed(KEY_U))flapSetting_=(flapSetting_+1)%3;
 if(IsKeyPressed(KEY_O)&&aircraft_.grounded)parkingBrake_=!parkingBrake_;
 if(!aircraft_.grounded)parkingBrake_=false;
 auto longitudinal=CivilFlightWorld::throttleAxis(IsKeyDown(KEY_W),IsKeyDown(KEY_S));
 throttle_=std::clamp(throttle_+longitudinal*std::min(double(dt),.25)*.45,0.,1.);
 if(!engineOn_)throttle_=0;
 AircraftInput in{engineOn_?throttle_:0.,axis(KEY_UP,KEY_DOWN),aircraft_.grounded?0.:axis(KEY_A,KEY_D),double(IsKeyDown(KEY_LEFT)||(aircraft_.grounded&&IsKeyDown(KEY_A)))-double(IsKeyDown(KEY_RIGHT)||(aircraft_.grounded&&IsKeyDown(KEY_D))),double(IsKeyDown(KEY_SPACE)||parkingBrake_),flapSetting_*.5};
 // Tilt only in direct piloting, never override automatic landing or return.
 if(eleeveon::mobile::active&&!civil_.autoLand.active()&&!autoReturn_.active()&&!flightAssist_.active&&!civil_.fastDescent){
  if(aircraft_.grounded)in.yaw=eleeveon::mobile::tiltSteer(float(in.yaw),IsKeyDown(KEY_A)||IsKeyDown(KEY_D)||IsKeyDown(KEY_LEFT)||IsKeyDown(KEY_RIGHT));
  else in.roll=eleeveon::mobile::tiltSteer(float(in.roll),IsKeyDown(KEY_A)||IsKeyDown(KEY_D));
 }
 in.turnScale=flightTurnScale_;
 if(aircraft_.grounded&&longitudinal<0){if(aircraft_.velocity.dot(aircraft_.forward)>.3){in.brake=1;in.throttle=0;}else if(engineOn_&&!parkingBrake_){in.reverse=true;in.throttle=.35;throttle_=0;}}
 const bool pilotMotion=in.pitch||in.roll||in.yaw||longitudinal||IsKeyDown(KEY_SPACE);
 manual=pilotMotion||IsKeyPressed(KEY_J)||IsKeyPressed(KEY_Y)||IsKeyPressed(KEY_U);
 if(civil_.fastDescent&&manual)civil_.stopDescent(aircraft_,flightAssist_);
 if(!engineOn_||(aircraft_.grounded&&!civil_.autoLand.active()&&!autoReturn_.active())||aircraft_.damaged||IsKeyPressed(KEY_J))civil_.cancel();
 if(manual&&(!IsKeyPressed(KEY_J)||pilotMotion))flightAssist_.active=false;
 if(IsKeyPressed(KEY_J)&&!pilotMotion&&!civil_.manualArrival){if(flightAssist_.active)flightAssist_.active=false;else if(engineOn_)flightAssist_.engage(aircraft_,air);}
 if(IsKeyPressed(KEY_T)){
  if(IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT)){if(!civil_.autoLand.active()&&!autoReturn_.active())civil_.toggleDescent(aircraft_,flightAssist_,air,manual,engineOn_);}
  else {if(civil_.fastDescent)civil_.cycleDescentPace();else civil_.selectPace(aircraft_,engineOn_,civil_.autoLand.active()||autoReturn_.active());}
 }
 if(!civil_.manualArrival&&civil_.pace>=2&&!manual&&!civil_.autoLand.active()&&!autoReturn_.active()&&!flightAssist_.active&&!aircraft_.grounded&&engineOn_&&CivilFlightWorld::canHold(aircraft_,air))flightAssist_.engage(aircraft_,air);
 if(flightAssist_.active)flightAssist_.adjustSpeed(axis(KEY_W,KEY_S)*std::min(double(dt),.25)*8.);
 in=flightAssist_.update(aircraft_,air,in,engineOn_);
 if(flightAssist_.active)throttle_=in.throttle;
 in.assisted=true;in.climbTarget=engineOn_?(!civil_.manualArrival&&throttle_>.85?3.:0.):-3.;
 if(flightAssist_.active){in.pitch=0;in.roll=0;in.yaw=0;in.climbTarget=std::clamp((flightAssist_.altitude-aircraft_.position.y)*.08,-3.,3.);in.bankTarget=std::clamp(std::remainder(flightAssist_.heading-aircraft_.yaw(),6.283185307179586)*.65,-.25,.25);}
 if(!flightAssist_.active)CivilFlightWorld::manualVertical(aircraft_,in,air);
 if(engineOn_&&!aircraft_.grounded){auto t=aircraft_.measure(air);if(t.stalled||t.airspeed<30){civil_.stopDescent(aircraft_,flightAssist_);civil_.limit=CivilFlightWorld::Limit::Stall;}}
 return in;
}
void Scene3D::boardCivil(const Atlas& atlas,Vector2& p,double x,double z,double heading){
 using namespace eleeveon::engine; const bool reuse=aircraftParked_&&!aircraft_.damaged&&std::hypot(aircraft_.position.x-x,aircraft_.position.z-z)<10; civil_.reset();civilLandscape_.clear();if(reuse){x=aircraft_.position.x;z=aircraft_.position.z;heading=aircraft_.yaw();}else aircraft_={};
 aircraft_.position={x,terrainFor(atlas).height({float(x/S),float(z/S)})+1.2,z};aircraft_.forward={std::sin(heading),0,std::cos(heading)};aircraft_.right={std::cos(heading),0,-std::sin(heading)};
 autoReturn_={};flightNav_.reset(float(x),float(z));flightAssist_={};throttle_=0;engineOn_=false;parkingBrake_=true;flapSetting_=0;flying_=true;aircraftParked_=false;mode_=1;enabled_=true;p={float(x/S),float(z/S)};body_.reset(float(aircraft_.position.y));initialized_=global_=true;
}
bool Scene3D::boardRegional(eleeveon::engine::planet::Geo player,bool debug){
 using namespace eleeveon::engine;using namespace planet;
 if(civil_.remote&&civil_.parked&&global::distance(player,civil_.location)<12&&!aircraft_.damaged){flying_=true;civil_.parked=false;civil_.wasAirborne=false;civil_.landing={};civil_.clearLandingGuide();civil_.landingGuideVisible=true;civil_.autoLand={};civil_.cancel();mode_=1;return true;}
 
 auto site=infrastructure::nearby(player);if(!site)return false;
 auto p=infrastructure::local(*site,player);
 if(!debug&&std::hypot(p.x+620,p.z)>10)return false;
 civil_.reset();civil_.remote=true;civil_.location=debug?infrastructure::at(*site,infrastructure::runwayX,-site->runwayLength/2+60):infrastructure::at(*site,-620,0);
 aircraft_={};aircraft_.position.y=civil_.location.alt+1.2;civil_.location.alt=aircraft_.position.y;
 double heading=debug?0:-planet::pi/2;aircraft_.forward={std::sin(heading),0,std::cos(heading)};aircraft_.right={std::cos(heading),0,-std::sin(heading)};
 autoReturn_={};flightAssist_={};throttle_=0;engineOn_=false;parkingBrake_=true;flapSetting_=0;flying_=true;aircraftParked_=false;enabled_=true;mode_=1;civilLandscape_.clear();return true;
}
bool Scene3D::stepRegional(const Atlas& atlas,Vector2& p,float dt,double epoch,eleeveon::engine::planet::Geo& exit){
 using namespace eleeveon::engine;using namespace planet;
 if(!remoteFlight())return false;
 if(IsKeyPressed(KEY_R)&&aircraft_.damaged){
  const int airport=CivilFlightWorld::recoveryAirport(civil_.location);
  if(airport==0){boardCivil(atlas,p,aerospaceRunwayX,aerospaceRunwayNorth+60,0.);}
  else{const auto& site=infrastructure::sites[airport-1];auto start=infrastructure::at(site,infrastructure::runwayX,-site.runwayLength/2+60);civil_.parked=false;boardRegional(start,true);}
  return false;
 }
 if(IsKeyPressed(KEY_E)&&aircraftCanExit(aircraft_.grounded,aircraft_.velocity.length(),engineOn_,parkingBrake_)&&!aircraft_.damaged){
  for(int side:{-1,1}){auto q=aviation_global::advance(civil_.location,civilHeading()+side*pi/2,7);auto g=geography(q);if(!(g.land||g.ice)||g.river||g.lake||infrastructure::blocked(q)||infrastructure::aircraftBlocked(q))continue;q.alt=CivilFlightWorld::floor(q);if(std::abs(q.alt-(aircraft_.position.y-1.2))>1.5)continue;exit=q;civil_.parked=true;flying_=false;flightAssist_={};civil_.cancel();return true;}
 }
 civil_.protection.tick(dt);
 const double startEpoch=epoch+civil_.clock;
 auto flightFloor=[&](planet::Geo g){if(!CivilFlightWorld::inside(g))return CivilFlightWorld::floor(g);auto q=planet::geoToAtlas(planet::Planet{},g);return double(terrainFor(atlas).height({float(q.x/S),float(q.z/S)}));};
 double ground=flightFloor(civil_.location);auto climate=weather::at(civil_.location,startEpoch);AircraftAir air{{climate.windEast,0,-climate.windNorth},ground};
 civil_.updateArrivalAuthority(flightAssist_,aircraft_,civil_.location,3.,false);
 bool manual=false;auto in=civilControls(dt,air,manual);
 using Limit=CivilFlightWorld::Limit;
 int rate=civil_.rate(aircraft_,ground,flightAssist_.active,manual,engineOn_);
 civil_.limit=civil_.restriction(aircraft_,ground,flightAssist_.active,manual,engineOn_);
 civil_.wasAirborne=civil_.wasAirborne||!aircraft_.grounded;
 civil_.landing=CivilLandingGuidance::evaluate(aircraft_,civil_.location,air,3.,climate.visibility,CivilFlightWorld::weatherGuard(climate),civil_.wasAirborne,nullptr,civil_.gpsRunway.selected,civil_.gpsRunway.side);
 civil_.landing.screenTerrain(civil_.location,aircraft_,flightFloor);
 civil_.updateLandingGuide(aircraft_,civil_.location,air,3.,climate.visibility,CivilFlightWorld::weatherGuard(climate),flightFloor);
  if(IsKeyPressed(KEY_L)&&(IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT))){if(civil_.autoLand.active()){civil_.autoLand={};civil_.cancel();}else if(engineOn_&&!manual){autoReturn_={};civil_.beginAutomatic();flightAssist_.active=false;const char* preferred=civil_.displayedLanding.stage!=CivilLandingGuidance::None?civil_.displayedLanding.airport:nullptr;civil_.autoLand.start(aircraft_,civil_.location,air,3.,preferred);}}
  if(manual||!engineOn_||aircraft_.damaged){if(civil_.autoLand.active()){civil_.autoLand.phase=CivilAutoLanding::Abort;civil_.cancel();}}
  if(civil_.autoLand.active())flightAssist_.active=false;

 double aheadGround=ground;
 if((civil_.pace>=2||civil_.fastDescent)&&!manual&&!aircraft_.grounded&&(civil_.fastDescent||civil_.landing.stage==CivilLandingGuidance::None))aheadGround=civil_.fastDescent?CivilFlightWorld::descentTerrainAhead(civil_.location,aircraft_,ground,flightFloor):CivilFlightWorld::terrainAhead(civil_.location,aircraft_,ground,flightFloor);
 civil_.planDescent(aircraft_,flightAssist_,air,aheadGround,manual||civil_.autoLand.active(),engineOn_);
 civil_.protectCruise(aircraft_,flightAssist_,air,aheadGround,manual||civil_.autoLand.active(),engineOn_,CivilFlightWorld::weatherGuard(climate));
 rate=civil_.rate(aircraft_,ground,flightAssist_.active,manual,engineOn_);
 civil_.limit=civil_.restriction(aircraft_,ground,flightAssist_.active,manual,engineOn_);
 if(!civil_.fastDescent&&rate<CivilFlightWorld::rates[civil_.pace]&&civil_.limit==Limit::None)civil_.limit=Limit::Clearance;
 if(civil_.terrainClimb&&rate>8){rate=civil_.terrainRate(rate);civil_.limit=Limit::Clearance;}

 if(rate>CivilFlightWorld::weatherRate(rate,CivilFlightWorld::weatherGuard(climate))){rate=CivilFlightWorld::weatherRate(rate,true);civil_.limit=Limit::Weather;}
 const bool automatic=civil_.autoLand.active();
 auto autoCap=[&](){return civil_.automaticRate(aircraft_,air,civil_.autoLand.phase==CivilAutoLanding::Intercept,false,CivilFlightWorld::weatherGuard(climate));};
 if(automatic){rate=autoCap();civil_.limit=Limit::AutoLanding;}
 auto protect=[&](AircraftInput& command){
  auto t=aircraft_.measure(air);double high=air.groundHeight;
  if(!aircraft_.grounded&&aircraft_.position.y-air.groundHeight<1500.){double hd=std::atan2(aircraft_.velocity.x,-aircraft_.velocity.z);for(double sec:{3.,6.,12.,20.,30.})high=std::max(high,flightFloor(aviation_global::advance(civil_.location,hd,t.groundSpeed*sec)));}
  civil_.aheadAltitude=std::max(civil_.aheadAltitude,high);
  using G=CivilLandingGuidance;bool final=(civil_.landing.stage==G::Final||civil_.landing.stage==G::Flare)&&!civil_.landing.terrainCaution;
  return civil_.protection.guard(aircraft_,command,air,high,final,engineOn_);
 };
 if(!automatic&&protect(in)&&rate>1&&civil_.protection.reason==CivilFlightProtection::LowEnergy){rate=1;civil_.limit=civil_.protection.reason==CivilFlightProtection::Terrain?Limit::Clearance:Limit::Stall;}
 const bool takeoffBoost=!automatic&&CivilFlightWorld::boostTakeoff(aircraft_,in,engineOn_,CivilFlightWorld::regionalTakeoffRunway(aircraft_,civil_.location),CivilFlightWorld::weatherGuard(climate));
 if(takeoffBoost){rate=CivilFlightWorld::takeoffPace;civil_.limit=Limit::None;}
 const double frameSeconds=std::clamp(double(dt),0.,.05);
 const double wallSeconds=std::max(frameSeconds,double(GetFrameTime()));
 double remaining=(rate>1||automatic)?CivilFlightWorld::requestedSeconds(wallSeconds,rate):((manual||aircraft_.grounded)?std::clamp(wallSeconds,0.,.25):frameSeconds),elapsed=0.,lastWeather=0.,lastDescentScan=0.;
 // A weather transition may occur partway through a frame. Report elapsed
 // simulation honestly even if a new, lower cap is applied mid-frame.
 const int frameRate=rate;
 auto limitWeather=[&](bool hazardous){if(!CivilFlightWorld::applyWeatherCap(rate,remaining,elapsed,wallSeconds,hazardous))return false;civil_.limit=Limit::Weather;return true;};
 const auto workStart=std::chrono::steady_clock::now();
 while(remaining>1e-8&&!aircraft_.damaged){
  if(rate>1&&elapsed>0&&std::chrono::duration<double>(std::chrono::steady_clock::now()-workStart).count()>=CivilFlightWorld::frameBudget(wallSeconds)){civil_.limit=Limit::Work;break;}
  if(elapsed-lastWeather>=8.){climate=weather::at(civil_.location,startEpoch+elapsed);air.wind={climate.windEast,0,-climate.windNorth};lastWeather=elapsed;limitWeather(CivilFlightWorld::weatherGuard(climate));if(remaining<=1e-8)break;}
  if(automatic){
   CivilFlightWorld::restrictFrameRate(autoCap(),rate,remaining,elapsed,wallSeconds);if(remaining<=1e-8)break;
   in=civil_.autoLand.update(aircraft_,civil_.location,air,flightFloor,CivilFlightWorld::weatherGuard(climate));throttle_=in.throttle;flapSetting_=int(in.flaps*2);
   if(!civil_.autoLand.active()){if(civil_.autoLand.phase==CivilAutoLanding::Stopped){engineOn_=false;parkingBrake_=true;}civil_.cancel();break;}
   CivilFlightWorld::restrictFrameRate(autoCap(),rate,remaining,elapsed,wallSeconds);if(remaining<=1e-8)break;
   protect(in); // warning only; the explicitly selected autopilot handles recovery.
  }
  double h=automatic?CivilFlightWorld::automaticStep(remaining,aircraft_,air):std::min(remaining,aircraft_.position.y-air.groundHeight<100?.025:.1);
  bool fast=!automatic&&!civil_.fastDescent&&rate>=64&&CivilFlightWorld::steady(aircraft_,flightAssist_,air);
  if(fast){
   double span=CivilFlightWorld::cruiseSpan(aircraft_,remaining);if(aircraft_.position.y-air.groundHeight<CivilFlightWorld::cruiseClearance)span=std::min(span,120./std::max(1.,std::hypot(aircraft_.velocity.x,aircraft_.velocity.z)));
   auto mid=aviation_global::advance(civil_.location,std::atan2(aircraft_.velocity.x,-aircraft_.velocity.z),std::hypot(aircraft_.velocity.x,aircraft_.velocity.z)*span*.5);
   auto end=aviation_global::advance(civil_.location,std::atan2(aircraft_.velocity.x,-aircraft_.velocity.z),std::hypot(aircraft_.velocity.x,aircraft_.velocity.z)*span);
   auto near=aviation_global::advance(civil_.location,std::atan2(aircraft_.velocity.x,-aircraft_.velocity.z),std::hypot(aircraft_.velocity.x,aircraft_.velocity.z)*span*.25);
   auto threeQuarter=aviation_global::advance(civil_.location,std::atan2(aircraft_.velocity.x,-aircraft_.velocity.z),std::hypot(aircraft_.velocity.x,aircraft_.velocity.z)*span*.75);
   double high=std::max({air.groundHeight,flightFloor(near),flightFloor(mid),flightFloor(threeQuarter),flightFloor(end)});
   bool handoff=CivilFlightWorld::inside(near)||CivilFlightWorld::inside(mid)||CivilFlightWorld::inside(end);
   bool approach=CivilFlightWorld::approachGuard(mid,aircraft_.position.y-high)||CivilFlightWorld::approachGuard(end,aircraft_.position.y-high);
   if(aircraft_.position.y-high<CivilFlightWorld::lowCruiseClearance){fast=false;civil_.limit=Limit::Clearance;}
   else if(handoff){fast=false;civil_.limit=Limit::Local;}
   else if(approach){fast=false;civil_.limit=Limit::Airport;}
   else {auto ahead=weather::at(end,startEpoch+elapsed+span);if(limitWeather(CivilFlightWorld::weatherGuard(ahead)))continue;h=span;}
  }
  double surfaceEnvelope=air.groundHeight;
  auto regionalSurface=[&](AirVector q){return flightFloor(aviation_global::advance(civil_.location,std::atan2(q.x,-q.z),std::hypot(q.x,q.z)));};
  if(!fast)surfaceEnvelope=std::max(surfaceEnvelope,regionalSurface(aircraft_.position+aircraft_.velocity*h));
  if(flightAssist_.active){AircraftInput neutral{};neutral.assisted=true;neutral.flaps=flapSetting_*.5;in=flightAssist_.update(aircraft_,air,neutral,engineOn_);in.assisted=true;if(flightAssist_.active){in.pitch=in.roll=in.yaw=0;in.climbTarget=std::clamp((flightAssist_.altitude-aircraft_.position.y)*.08,-3.,3.);in.bankTarget=std::clamp(std::remainder(flightAssist_.heading-aircraft_.yaw(),2*pi)*.65,-.25,.25);throttle_=in.throttle;}else{civil_.limit=Limit::Hold;break;}}
  
  if(!automatic&&rate>1&&civil_.protection.guard(aircraft_,in,air,air.groundHeight,false,engineOn_)&&civil_.protection.reason==CivilFlightProtection::LowEnergy){civil_.limit=civil_.protection.reason==CivilFlightProtection::Terrain?CivilFlightWorld::Limit::Clearance:CivilFlightWorld::Limit::Stall;if(!civil_.fastDescent)break;rate=1;remaining=std::min(remaining,std::max(0.,wallSeconds-elapsed));if(remaining<=1e-8)break;h=std::min(h,remaining);}
  if(fast)h=CivilFlightWorld::advanceHeldCruise(aircraft_,flightAssist_,in,air,h);else aircraft_.stepTerrain(h,in,air,surfaceEnvelope,regionalSurface);
  remaining-=h;civil_.clock+=h;elapsed+=h;civil_.rebase(aircraft_,flightAssist_);
  air.groundHeight=flightFloor(civil_.location);civil_.groundAltitude=air.groundHeight;
  if(aircraft_.grounded&&!CivilFlightWorld::solidGround(civil_.location))aircraft_.impact(AircraftPhysics::Damage::Water,air.groundHeight);
  if(auto site=infrastructure::nearby(civil_.location)){auto xy=infrastructure::local(*site,civil_.location);for(auto b:infrastructure::structures())if(b.contains(xy,5.5)&&aircraft_.position.y-1.2<=site->centre.alt+b.h){aircraft_.impact(AircraftPhysics::Damage::Structure,site->centre.alt+b.h);break;}if(aircraft_.position.y<site->centre.alt+8&&infrastructure::aircraftBlocked(civil_.location,4))aircraft_.impact(AircraftPhysics::Damage::ParkedAircraft,site->centre.alt+8);}

  if(CivilFlightWorld::inside(civil_.location,1.)&&!aircraft_.damaged){auto q=geoToAtlas(Planet{},civil_.location);auto height=terrainFor(atlas).height({float(q.x/S),float(q.z/S)});if(aircraft_.position.y>=height+1.1){civil_.exit(aircraft_);civil_.activeRate=CivilFlightWorld::deliveredRate(elapsed,wallSeconds,frameRate);civilLandscape_.clear();p={float(q.x/S),float(q.z/S)};body_.reset(float(aircraft_.position.y));initialized_=global_=true;flightNav_.reset(float(q.x),float(q.z));return false;}}
  if(automatic){if(aircraft_.damaged)break;CivilFlightWorld::restrictFrameRate(autoCap(),rate,remaining,elapsed,wallSeconds);continue;}
  if(takeoffBoost){if(!CivilFlightWorld::boostTakeoff(aircraft_,in,engineOn_,CivilFlightWorld::regionalTakeoffRunway(aircraft_,civil_.location),CivilFlightWorld::weatherGuard(climate)))break;continue;}
  if(CivilFlightWorld::arrivalHandoff(aircraft_,rate,civil_.fastDescent,civil_.manualArrival,CivilFlightWorld::arrivalZone(civil_.location,aircraft_.position.y)))break;
  if(aircraft_.grounded){civil_.cancel();if(rate>1)break;}
  if(aircraft_.telemetry.stalled){civil_.stopDescent(aircraft_,flightAssist_);civil_.limit=Limit::Stall;if(rate>1)break;}
  if(civil_.fastDescent&&elapsed-lastDescentScan>=4.){lastDescentScan=elapsed;double high=CivilFlightWorld::descentTerrainAhead(civil_.location,aircraft_,air.groundHeight,flightFloor);if(!civil_.planDescent(aircraft_,flightAssist_,air,high,false,engineOn_))break;}
  if(civil_.descentReached(aircraft_,flightAssist_))break;
   if(civil_.fastDescent&&CivilFlightWorld::restrictFrameRate(civil_.descentRate(aircraft_,air.groundHeight),rate,remaining,elapsed,wallSeconds)){civil_.limit=CivilFlightWorld::Limit::Clearance;if(remaining<=1e-8)break;}
  if(rate>8&&!flightAssist_.active&&!civil_.manualArrival){civil_.limit=Limit::Hold;break;}
  if(!civil_.fastDescent){int cap=CivilFlightWorld::clearanceRate(aircraft_.position.y-air.groundHeight,rate);if(CivilFlightWorld::restrictFrameRate(cap,rate,remaining,elapsed,wallSeconds)){civil_.limit=Limit::Clearance;if(remaining<=1e-8)break;}}

 }
 if(aircraft_.damaged){throttle_=0;engineOn_=false;civil_.cancel();if(civil_.autoLand.active())civil_.autoLand.phase=CivilAutoLanding::Abort;}
 else {civil_.activeRate=frameRate==1&&!automatic?1:CivilFlightWorld::deliveredRate(elapsed,wallSeconds,frameRate);if(civil_.activeRate<rate&&civil_.limit==Limit::None)civil_.limit=Limit::Settling;}
 return false;
}
bool Scene3D::drive(const Atlas& atlas,Vector2& p,bool global,float dt,int minute,int day){
 using namespace eleeveon::engine;if(!global||!enabled_){autoReturn_={};flightAssist_.active=false;flying_=false;boatKind_=-1;ferryPassenger_=false;driver_=-1;boarding_={};talking_=-1;return false;}using PerfClock=std::chrono::steady_clock;auto t0=PerfClock::now();initFleet(atlas);auto t1=PerfClock::now();updateTraffic(atlas,p,dt);auto t2=PerfClock::now();updatePedestrians(atlas,p,dt,minute);auto t3=PerfClock::now();static double report=0;if(GetTime()>=report){report=GetTime()+5;auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};std::fprintf(stderr,"SIM fleet_ms=%.2f traffic_ms=%.2f pedestrians_ms=%.2f agents=%zu walkers=%zu\n",ms(t0,t1),ms(t1,t2),ms(t2,t3),traffic_.size(),pedestrians_.size());}
 // One persistent aircraft per scene session; board locally, or use the debug launch.
 if(!aircraftParked_&&!flying_){aircraft_={};aircraft_.position={playerStandX,terrainFor(atlas).height({playerStandX/S,playerStandZ/S})+1.2,playerStandZ};aircraftParked_=true;}
 bool debugLaunch=IsKeyPressed(KEY_F10)&&IsKeyDown(KEY_LEFT_ALT)&&!IsKeyDown(KEY_LEFT_CONTROL)&&!IsKeyDown(KEY_LEFT_SHIFT);
 if(!driving()&&talking_<0&&(debugLaunch||(IsKeyPressed(KEY_E)&&aircraftBoardingRange(p.x*S,p.y*S,aircraft_.position.x,aircraft_.position.z)&&std::abs(body_.height-aircraft_.position.y)<3&&!aircraft_.damaged))){
  if(debugLaunch){auto q=CivilLandingGuidance::localStart(CivilLandingGuidance::intercontinentalLocal(p.x*S,p.y*S));boardCivil(atlas,p,q.x,q.z,0.);return true;}
  civil_.reset();civilLandscape_.clear();
  autoReturn_={};flightNav_.reset(float(aircraft_.position.x),float(aircraft_.position.z));flightAssist_.active=false;throttle_=0;engineOn_=false;parkingBrake_=true;flapSetting_=0;flying_=true;aircraftParked_=false;mode_=1;
  p={float(aircraft_.position.x/S),float(aircraft_.position.z/S)};body_.reset(float(aircraft_.position.y));return true;
 }
 if(flying_){
  civil_.protection.tick(dt);
  if(IsKeyPressed(KEY_R)){auto q=CivilLandingGuidance::localStart(CivilLandingGuidance::intercontinentalLocal(aircraft_.position.x,aircraft_.position.z));boardCivil(atlas,p,q.x,q.z,0.);return true;}
  if(IsKeyPressed(KEY_E)&&aircraftCanExit(aircraft_.grounded,aircraft_.velocity.length(),engineOn_,parkingBrake_)){
   for(float side:{-1.f,1.f}){Vector2 q{float((aircraft_.position.x+side*aircraft_.right.x*7)/S),float((aircraft_.position.z+side*aircraft_.right.z*7)/S)};
    if(!atlas.onLandOrBridge(q)||!allowsMove(atlas,p,q))continue;
    flying_=false;aircraftParked_=true;civil_.cancel();throttle_=0;if(mode_==7)mode_=1;p=q;body_.reset(ground(atlas,p,true));return true;}
  }
  auto climate=climateAt(day,minute,0);auto weather=weatherEffects(climate.weather==Weather::Cloudy,climate.weather==Weather::Rain,climate.weather==Weather::Storm);
  auto air=aircraftWeather(weather,.8,terrainFor(atlas).height({float(aircraft_.position.x/S),float(aircraft_.position.z/S)}));
  double runwayHeight=terrainFor(atlas).height({runwayX/S,runwayZ/S});
  if(IsKeyPressed(KEY_L)&&!IsKeyDown(KEY_LEFT_SHIFT)&&!IsKeyDown(KEY_RIGHT_SHIFT)){civil_.autoLand={};if(autoReturn_.active()){autoReturn_={};civil_.cancel();}else if(!aircraft_.grounded&&engineOn_&&!aircraft_.damaged&&!CivilLandingGuidance::intercontinentalLocal(aircraft_.position.x,aircraft_.position.z)){civil_.beginAutomatic();autoReturn_.start(aircraft_,runwayHeight);flightAssist_.active=false;}}
  civil_.updateArrivalAuthority(flightAssist_,aircraft_,planet::atlasToGeo(planet::Planet{},aircraft_.position.x,aircraft_.position.z,aircraft_.position.y),runwayHeight,autoReturn_.active());
  bool manual=false;auto in=civilControls(dt,air,manual);
  if(manual&&autoReturn_.active()){autoReturn_={};civil_.cancel();}
  if(autoReturn_.active()&&!engineOn_)autoReturn_={};
  if(autoReturn_.active())flightAssist_.active=false;
  if(aircraft_.grounded&&parkingBrake_&&aircraft_.velocity.length()<.5&&!aircraft_.damaged){civil_.wasAirborne=false;civil_.landing={};civil_.clearLandingGuide();civil_.activeRate=1;aircraft_.step(std::clamp(double(dt),0.,.05),in,air);civil_.clock+=std::clamp(double(dt),0.,.05);p={float(aircraft_.position.x/S),float(aircraft_.position.z/S)};body_.reset(float(aircraft_.position.y));initialized_=global_=true;return true;}
  // Sample terrain along the actual flight path at bounded intervals.
  // Local terrain retains full collision sampling. The planetary handoff
  // happens on the actual boundary, not at a destination or a timer.
  int requested=civil_.rate(aircraft_,air.groundHeight,flightAssist_.active,manual,engineOn_);
  int rate=requested;
  auto localGeo=[&](){return planet::atlasToGeo(planet::Planet{},aircraft_.position.x,aircraft_.position.z,aircraft_.position.y);};
  civil_.wasAirborne=civil_.wasAirborne||!aircraft_.grounded;
  civil_.landing=CivilLandingGuidance::evaluate(aircraft_,localGeo(),air,runwayHeight,climate.weather==Weather::Storm?1200.:45000.,climate.weather==Weather::Storm,civil_.wasAirborne,nullptr,civil_.gpsRunway.selected,civil_.gpsRunway.side);
  auto flightFloor=[&](planet::Geo g){if(!CivilFlightWorld::inside(g))return CivilFlightWorld::floor(g);auto q=planet::geoToAtlas(planet::Planet{},g);double high=terrainFor(atlas).height({float(q.x/S),float(q.z/S)});for(auto i:atlas.nearbyBuildings({float(q.x/S),float(q.z/S)},50.f/S)){const auto& b=atlas.buildings()[i];high=std::max(high,double(buildingSite(terrainFor(atlas),b).second+b.heightMeters));}return high;};
  civil_.landing.screenTerrain(localGeo(),aircraft_,flightFloor);
  civil_.updateLandingGuide(aircraft_,localGeo(),air,runwayHeight,climate.weather==Weather::Storm?1200.:45000.,climate.weather==Weather::Storm,flightFloor);
  if(IsKeyPressed(KEY_L)&&(IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT))){if(civil_.autoLand.active()){civil_.autoLand={};civil_.cancel();}else if(engineOn_&&!manual){autoReturn_={};civil_.beginAutomatic();flightAssist_.active=false;const char* preferred=civil_.displayedLanding.stage!=CivilLandingGuidance::None?civil_.displayedLanding.airport:nullptr;civil_.autoLand.start(aircraft_,localGeo(),air,runwayHeight,preferred);}}
  if(manual||!engineOn_||aircraft_.damaged){if(civil_.autoLand.active()){civil_.autoLand.phase=CivilAutoLanding::Abort;civil_.cancel();}}
  if(civil_.autoLand.active())flightAssist_.active=false;

  double aheadGround=air.groundHeight;
  if((civil_.pace>=2||civil_.fastDescent)&&!manual&&!aircraft_.grounded&&!autoReturn_.active()&&(civil_.fastDescent||civil_.landing.stage==CivilLandingGuidance::None))aheadGround=civil_.fastDescent?CivilFlightWorld::descentTerrainAhead(localGeo(),aircraft_,air.groundHeight,flightFloor):CivilFlightWorld::terrainAhead(localGeo(),aircraft_,air.groundHeight,flightFloor);
  civil_.planDescent(aircraft_,flightAssist_,air,aheadGround,manual||autoReturn_.active()||civil_.autoLand.active(),engineOn_);
  civil_.protectCruise(aircraft_,flightAssist_,air,aheadGround,manual||autoReturn_.active()||civil_.autoLand.active(),engineOn_,climate.weather==Weather::Storm);
  rate=civil_.rate(aircraft_,air.groundHeight,flightAssist_.active,manual,engineOn_);
  civil_.limit=civil_.restriction(aircraft_,air.groundHeight,flightAssist_.active,manual,engineOn_);
  if(!civil_.fastDescent&&rate<CivilFlightWorld::rates[civil_.pace]&&civil_.limit==CivilFlightWorld::Limit::None)civil_.limit=CivilFlightWorld::Limit::Clearance;
  if(civil_.terrainClimb&&rate>8){rate=civil_.terrainRate(rate);civil_.limit=CivilFlightWorld::Limit::Clearance;}

  if(rate>CivilFlightWorld::weatherRate(rate,climate.weather==Weather::Storm)){rate=CivilFlightWorld::weatherRate(rate,true);civil_.limit=CivilFlightWorld::Limit::Weather;}
  const bool automatic=autoReturn_.active()||civil_.autoLand.active();
  auto autoCap=[&](){return civil_.automaticRate(aircraft_,air,autoReturn_.phase==AutoReturn::Return||civil_.autoLand.phase==CivilAutoLanding::Intercept,autoReturn_.phase==AutoReturn::Taxi,climate.weather==Weather::Storm);};
  if(automatic){rate=autoCap();civil_.limit=CivilFlightWorld::Limit::AutoLanding;}
  auto protect=[&](AircraftInput& command){
   auto t=aircraft_.measure(air);double high=air.groundHeight;
   if(!aircraft_.grounded&&aircraft_.position.y-air.groundHeight<1500.){double hd=std::atan2(aircraft_.velocity.x,-aircraft_.velocity.z);for(double sec:{3.,6.,12.,20.,30.})high=std::max(high,flightFloor(planet::aviation_global::advance(localGeo(),hd,t.groundSpeed*sec)));}
   civil_.aheadAltitude=std::max(civil_.aheadAltitude,high);
  using G=CivilLandingGuidance;bool final=(civil_.landing.stage==G::Final||civil_.landing.stage==G::Flare)&&!civil_.landing.terrainCaution;
   return civil_.protection.guard(aircraft_,command,air,high,final,engineOn_);
  };
  if(!automatic&&protect(in)&&rate>1&&civil_.protection.reason==CivilFlightProtection::LowEnergy){rate=1;civil_.limit=civil_.protection.reason==CivilFlightProtection::Terrain?CivilFlightWorld::Limit::Clearance:CivilFlightWorld::Limit::Stall;}
  const bool takeoffBoost=!automatic&&CivilFlightWorld::boostTakeoff(aircraft_,in,engineOn_,CivilFlightWorld::localTakeoffRunway(aircraft_),climate.weather==Weather::Storm);
  if(takeoffBoost){rate=CivilFlightWorld::takeoffPace;civil_.limit=CivilFlightWorld::Limit::None;}
  double frameSeconds=std::clamp(double(dt),0.,.05),wallSeconds=std::max(frameSeconds,double(GetFrameTime()));
  double remaining=(rate>1||automatic)?CivilFlightWorld::requestedSeconds(wallSeconds,rate):((manual||aircraft_.grounded)?std::clamp(wallSeconds,0.,.25):frameSeconds),elapsed=0.,lastDescentScan=0.;
  const int frameRate=rate;
  auto workStart=std::chrono::steady_clock::now();
  while(remaining>1e-8&&!aircraft_.damaged){
   if(rate>1&&elapsed>0&&std::chrono::duration<double>(std::chrono::steady_clock::now()-workStart).count()>=CivilFlightWorld::frameBudget(wallSeconds)){civil_.limit=CivilFlightWorld::Limit::Work;break;}
   if(automatic){
    CivilFlightWorld::restrictFrameRate(autoCap(),rate,remaining,elapsed,wallSeconds);if(remaining<=1e-8)break;
    if(autoReturn_.active()){
     double clearance=air.groundHeight;for(int k=1;k<=8;++k){auto q=aircraft_.position+aircraft_.velocity*(k*2.);clearance=std::max(clearance,double(terrainFor(atlas).height({float(q.x/S),float(q.z/S)})));}
     in=autoReturn_.update(aircraft_,air,runwayHeight,clearance);
    }else in=civil_.autoLand.update(aircraft_,localGeo(),air,flightFloor,climate.weather==Weather::Storm);
    throttle_=in.throttle;flapSetting_=int(in.flaps*2);
    if(!autoReturn_.active()&&!civil_.autoLand.active()){if(autoReturn_.phase==AutoReturn::Parked||civil_.autoLand.phase==CivilAutoLanding::Stopped){engineOn_=false;parkingBrake_=true;}civil_.cancel();break;}
    CivilFlightWorld::restrictFrameRate(autoCap(),rate,remaining,elapsed,wallSeconds);if(remaining<=1e-8)break;
    protect(in);
   }
   double h=automatic?CivilFlightWorld::automaticStep(remaining,aircraft_,air):std::min(remaining,takeoffBoost?.025:rate>8?.1:1./120.);
   auto old=aircraft_.position;
   bool fast=!automatic&&!civil_.fastDescent&&rate>=64&&CivilFlightWorld::steady(aircraft_,flightAssist_,air);
   if(fast){double span=std::min(CivilFlightWorld::cruiseSpan(aircraft_,remaining),60./std::max(1.,aircraft_.telemetry.groundSpeed));double high=air.groundHeight;
    for(double fraction:{.25,.5,.75,1.}){auto q=old+aircraft_.velocity*(span*fraction);double surface=terrainFor(atlas).height({float(q.x/S),float(q.z/S)});high=std::max(high,surface);for(auto i:atlas.nearbyBuildings({float(q.x/S),float(q.z/S)},35.f/S)){const auto& b=atlas.buildings()[i];high=std::max(high,double(buildingSite(terrainFor(atlas),b).second+b.heightMeters));}}
    if(old.y-high>=CivilFlightWorld::lowCruiseClearance){h=span;}else{fast=false;civil_.limit=CivilFlightWorld::Limit::Clearance;}
   }
   auto localSurface=[&](AirVector q){return double(terrainFor(atlas).height({float(q.x/S),float(q.z/S)}));};
   double surfaceEnvelope=air.groundHeight;
   if(!fast)surfaceEnvelope=std::max(surfaceEnvelope,localSurface(old+aircraft_.velocity*h));
   if(!autoReturn_.active()&&flightAssist_.active){AircraftInput neutral{};neutral.assisted=true;neutral.flaps=flapSetting_*.5;in=flightAssist_.update(aircraft_,air,neutral,engineOn_);if(!flightAssist_.active){civil_.limit=CivilFlightWorld::Limit::Hold;break;}in.assisted=true;in.pitch=in.roll=in.yaw=0;in.climbTarget=std::clamp((flightAssist_.altitude-aircraft_.position.y)*.08,-3.,3.);in.bankTarget=std::clamp(std::remainder(flightAssist_.heading-aircraft_.yaw(),2*eleeveon::engine::planet::pi)*.65,-.25,.25);throttle_=in.throttle;}
   if(!automatic&&rate>1&&civil_.protection.guard(aircraft_,in,air,air.groundHeight,false,engineOn_)&&civil_.protection.reason==CivilFlightProtection::LowEnergy){civil_.limit=civil_.protection.reason==CivilFlightProtection::Terrain?CivilFlightWorld::Limit::Clearance:CivilFlightWorld::Limit::Stall;if(!civil_.fastDescent)break;rate=1;remaining=std::min(remaining,std::max(0.,wallSeconds-elapsed));if(remaining<=1e-8)break;h=std::min(h,remaining);}
   if(fast)h=CivilFlightWorld::advanceHeldCruise(aircraft_,flightAssist_,in,air,h);else aircraft_.stepTerrain(h,in,air,surfaceEnvelope,localSurface);remaining-=h;civil_.clock+=h;elapsed+=h;
   auto q=aircraft_.position;
   if(region::inTarget({q.x,q.z})){air.groundHeight=terrainFor(atlas).height({float(q.x/S),float(q.z/S)});civil_.groundAltitude=air.groundHeight;}
   if(!aircraft_.grounded&&!aircraft_.damaged&&!region::inTarget({q.x,q.z})){civil_.enter(aircraft_);civilLandscape_.clear();autoReturn_={};break;}
   if(eleeveon::engine::space::boosterFacilitySolid(q.x,q.y,q.z,2.)){aircraft_.impact(AircraftPhysics::Damage::Structure,q.y);aircraft_.position=old;}
   for(auto i:atlas.nearbyBuildings({float(q.x/S),float(q.z/S)},5.5f/S)){const auto& b=atlas.buildings()[i];
    if(std::abs(q.x-b.position.x*S)>b.width*S/2+5.5||std::abs(q.z-b.position.y*S)>b.depth*S/2+5.5)continue;
    auto site=buildingSite(terrainFor(atlas),b);
    if(q.y-1.2<=site.second+b.heightMeters&&q.y+1.2>=site.first){aircraft_.impact(AircraftPhysics::Damage::Structure,site.second+b.heightMeters);aircraft_.position=old;break;}
   }

   if(automatic){if(aircraft_.damaged)break;CivilFlightWorld::restrictFrameRate(autoCap(),rate,remaining,elapsed,wallSeconds);continue;}
   if(takeoffBoost){if(!CivilFlightWorld::boostTakeoff(aircraft_,in,engineOn_,CivilFlightWorld::localTakeoffRunway(aircraft_),climate.weather==Weather::Storm))break;continue;}
   if(CivilFlightWorld::arrivalHandoff(aircraft_,rate,civil_.fastDescent,civil_.manualArrival,CivilFlightWorld::arrivalZone(localGeo(),aircraft_.position.y,runwayHeight)))break;
   if(civil_.fastDescent&&elapsed-lastDescentScan>=4.){lastDescentScan=elapsed;double high=CivilFlightWorld::descentTerrainAhead(localGeo(),aircraft_,air.groundHeight,flightFloor);if(!civil_.planDescent(aircraft_,flightAssist_,air,high,false,engineOn_))break;}
  if(civil_.descentReached(aircraft_,flightAssist_))break;
   if(civil_.fastDescent&&CivilFlightWorld::restrictFrameRate(civil_.descentRate(aircraft_,air.groundHeight),rate,remaining,elapsed,wallSeconds)){civil_.limit=CivilFlightWorld::Limit::Clearance;if(remaining<=1e-8)break;}
   if(rate>8&&(aircraft_.grounded||aircraft_.telemetry.stalled)){civil_.limit=aircraft_.grounded?CivilFlightWorld::Limit::Ground:CivilFlightWorld::Limit::Stall;break;}
   if(!civil_.fastDescent){int cap=CivilFlightWorld::clearanceRate(q.y-air.groundHeight,rate);if(CivilFlightWorld::restrictFrameRate(cap,rate,remaining,elapsed,wallSeconds)){civil_.limit=CivilFlightWorld::Limit::Clearance;if(remaining<=1e-8)break;}}

  }
  civil_.activeRate=frameRate==1&&!automatic?1:CivilFlightWorld::deliveredRate(elapsed,wallSeconds,frameRate);
  if(aircraft_.damaged){civil_.cancel();if(civil_.autoLand.active())civil_.autoLand.phase=CivilAutoLanding::Abort;if(autoReturn_.active())autoReturn_.phase=AutoReturn::Abort;throttle_=0;aircraft_.telemetry=aircraft_.measure(air);}

  if(civil_.remote)return true;
  p={float(aircraft_.position.x/S),float(aircraft_.position.z/S)};
  flightNav_.sample(float(aircraft_.position.x),float(aircraft_.position.z),aircraft_.grounded);
  body_.reset(float(aircraft_.position.y)); initialized_=global_=true;return true;
 }
 auto ferry=resortFerryPose(float(GetTime()));
 if(ferryPassenger_){
  int terminal=ferryTerminal(ferry);
  if(terminal>=0&&IsKeyPressed(KEY_E)){auto q=dockEnd(terminal);if(onFerryDock(q)){ferryPassenger_=false;p={q.x,q.z};body_.reset(ground(atlas,p,true));return true;}}
  p={ferry.p.x,ferry.p.z};return true;
 }
 if(boatKind_<0&&driver_<0&&talking_<0&&IsKeyPressed(KEY_E)&&ferryBoardAtPier(xy(p),ferry)&&std::abs(body_.height-ground(atlas,p,true))<2.f){ferryPassenger_=true;p={ferry.p.x,ferry.p.z};return true;}
 if(boatKind_>=0){
  if(IsKeyPressed(KEY_E)&&std::abs(boat_.speed)<.5f){
   auto spec=vesselSpecs[boatKind_];float r=(spec.width*.5f+1.5f)/S;
   Point2 q{boat_.position.x+std::cos(boat_.heading)*r,boat_.position.z-std::sin(boat_.heading)*r};
   if((openWater(q,worldCoasts())&&!atlas.onLandOrBridge({q.x,q.z}))||inlandWater(q.x,q.z).depth>1.2f){boatKind_=-1;p={q.x,q.z};body_.reset(vesselSurface(q,float(GetTime()))-1.15f);return true;}
  }
  WatercraftInput in; if(mode_!=5){in.throttle=float(IsKeyDown(KEY_W)||IsKeyDown(KEY_UP))-float(IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN));if(IsKeyDown(KEY_SPACE))in.throttle=0;in.steering=eleeveon::mobile::tiltSteer(float(IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT))-float(IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT)),IsKeyDown(KEY_A)||IsKeyDown(KEY_D)||IsKeyDown(KEY_LEFT)||IsKeyDown(KEY_RIGHT));}
  auto old=boat_;stepWatercraft(boat_,in,static_cast<VesselKind>(boatKind_),dt,float(GetTime()),worldCoasts());
  auto w=inlandWater(boat_.position.x,boat_.position.z);
  bool blocked=atlas.onLandOrBridge({boat_.position.x,boat_.position.z})&&w.depth<=0;
  if(insideDryRoad(atlas,{boat_.position.x,boat_.position.z},-13.f)&&openWater(boat_.position,worldCoasts()))blocked=false;
  if(w.depth>0){auto q=boat_.position;float surface=w.surface;blocked=terrainFor(atlas).height(q)>surface-vesselSpecs[boatKind_].draft;for(const auto& road:roadProfiles(atlas)){float y=road.sample(q);if(std::isfinite(y)&&y>=surface-.3f&&y<surface+3.f)blocked=true;}}
  if(blocked){boat_=old;boat_.speed=0;}
  p={boat_.position.x,boat_.position.z};return true;
 }
 if(boarding_.active){bool done=boarding_.step(dt);float t=boarding_.progress();p={boardingFrom_.x+(boardingTo_.x-boardingFrom_.x)*t,boardingFrom_.y+(boardingTo_.y-boardingFrom_.y)*t};if(done&&!boarding_.entering)driver_=-1;return true;}
 if(talking_>=0){auto& npc=pedestrians_[talking_];if(IsKeyPressed(KEY_E)||std::hypot(p.x-npc.position.x,p.y-npc.position.z)*S>4){talking_=-1;return true;}if(IsKeyPressed(KEY_ONE))reply_=dialogue_.respond(npc.identity,DialogueChoice::AskWork);if(IsKeyPressed(KEY_TWO))reply_=dialogue_.respond(npc.identity,DialogueChoice::Friendly);if(IsKeyPressed(KEY_THREE))reply_=dialogue_.respond(npc.identity,DialogueChoice::Rude);return true;}
 if(driver_<0&&IsKeyPressed(KEY_T)){float best=3;for(size_t i=0;i<pedestrians_.size();++i){auto& npc=pedestrians_[i];float d=std::hypot(p.x-npc.position.x,p.y-npc.position.z)*S;if(d<best&&std::abs(body_.height-npc.height)<2){best=d;talking_=int(i);}}if(talking_>=0){reply_=dialogue_.respond(pedestrians_[talking_].identity,DialogueChoice::Introduce);return true;}}
 if(driver_<0){if(!IsKeyPressed(KEY_E))return false;float best=5;for(size_t i=0;i<fleet_.size();++i){auto& v=fleet_[i];float d=std::hypot(p.x*S-v.motion.x,p.y*S-v.motion.z);if(d<best&&std::abs(body_.height-v.height)<2){best=d;driver_=int(i);}}if(driver_<0)return false;boardingFrom_=p;boardingTo_={fleet_[driver_].motion.x/S,fleet_[driver_].motion.z/S};boarding_.start(true);return true;}
 auto& v=fleet_[driver_];if(IsKeyPressed(KEY_E)&&std::abs(v.motion.speed)<.5f){for(float side:{1.f,-1.f}){float offset=side*(v.design.width/2+1.8f);Vector2 q{(v.motion.x+std::cos(v.motion.heading)*offset)/S,(v.motion.z-std::sin(v.motion.heading)*offset)/S};if(allowsMove(atlas,p,q)){boardingFrom_=p;boardingTo_=q;boarding_.start(false);return true;}}}
 if(IsKeyPressed(KEY_H))v.lights=!v.lights;if(IsKeyPressed(KEY_Z)){v.motion.indicator=v.motion.indicator==-1?0:-1;v.motion.signalClock=0;}if(IsKeyPressed(KEY_X)){v.motion.indicator=v.motion.indicator==1?0:1;v.motion.signalClock=0;}VehicleInput in;bool back=IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN),forward=IsKeyDown(KEY_W)||IsKeyDown(KEY_UP);in.reverse=back&&v.motion.speed<=.2f;in.throttle=(forward&&v.motion.speed>=-.2f)||(in.reverse);in.brake=IsKeyDown(KEY_SPACE)||(back&&v.motion.speed>.2f)||(forward&&v.motion.speed<-.2f);in.steering=steeringSensitivity_*eleeveon::mobile::tiltSteer(float(IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT))-float(IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT)),IsKeyDown(KEY_A)||IsKeyDown(KEY_D)||IsKeyDown(KEY_LEFT)||IsKeyDown(KEY_RIGHT));
 v.motion.spec.maxForward=v.design.physics.maxForward*drivingScale_;
 Vector2 ahead{p.x+std::sin(v.motion.heading)/S,p.y+std::cos(v.motion.heading)/S};float grade=ground(atlas,ahead,true)-ground(atlas,p,true);auto roadWeather=climateAt(day,minute,0).weather;float roadGrip=float(planet::weather::roadTraction(roadWeather==Weather::Rain,roadWeather==Weather::Storm));if(onDryTunnel(atlas,p))roadGrip=1.f;driveStep(v,dt,in,grade,[&](const VehiclePhysics& n){Vector2 q{n.x/S,n.z/S};if(!allowsMove(atlas,p,q))return false;for(const auto& other:fleet_)if(&other!=&v&&std::abs(other.height-v.height)<2&&vehicleMoveBlocked(contactFootprint(v,v.motion),contactFootprint(v,n),contactFootprint(other,other.motion)))return false;for(const auto& a:traffic_)if(std::abs(a.vehicle.height-v.height)<2&&vehicleMoveBlocked(contactFootprint(v,v.motion),contactFootprint(v,n),contactFootprint(a.vehicle,a.vehicle.motion)))return false;return true;},roadGrip);p={v.motion.x/S,v.motion.z/S};v.height=ground(atlas,p,true);std::array<float,4> contacts{};for(size_t i=0;i<v.design.wheels.size()&&i<contacts.size();++i){const auto& w=v.design.wheels[i];float c=std::cos(v.motion.heading),s=std::sin(v.motion.heading);Vector2 q{p.x+(w.x*c+w.z*s)/S,p.y+(-w.x*s+w.z*c)/S};contacts[i]=ground(atlas,q,true)-v.height;}v.motion.updateSuspension(dt,contacts,int(v.design.wheels.size()));body_.reset(v.height);return true;
}
void Scene3D::updatePhysics(const Atlas& atlas,Vector2 p,bool global,float dt){
 if(flying_&&global){body_.reset(float(aircraft_.position.y));initialized_=global_=true;return;}
 if(ferryPassenger_&&global){body_.reset(eleeveon::engine::vesselSurface({p.x,p.y},float(GetTime()))+.8f);initialized_=global_=true;return;}
 if(boatKind_>=0&&global){body_.reset(eleeveon::engine::vesselSurface({p.x,p.y},float(GetTime()))+.65f);initialized_=global_=true;return;}
 if(driver_>=0&&global){follow_.reset();body_.reset(fleet_[driver_].height);initialized_=true;global_=true;return;}
 float g=ground(atlas,p,global);
 if(enabled_ && global && !insideDryRoad(atlas,p,body_.height)){auto w=eleeveon::engine::inlandWater(p.x,p.y);if(w.depth>1.25f && g<w.surface-1.15f && (!initialized_||body_.height<w.surface-.65f)){
 if(!initialized_||!global_)body_.reset(g);initialized_=global_=true;body_.grounded=false;
 eleeveon::engine::substeps(dt,.025f,[&](float step){eleeveon::engine::swimVertical(body_.height,body_.velocity,step,w.surface,IsKeyDown(KEY_LEFT_CONTROL)&&!IsKeyDown(KEY_SPACE)?1.f:0.f);if(body_.height<g){body_.height=g;body_.velocity=0;}});airPose_.step(false,dt);return;}}
 if(enabled_ && global && !insideDryRoad(atlas,p,body_.height) && !eleeveon::engine::onFerryDock(xy(p)) && !(eleeveon::engine::ferryTerminal(eleeveon::engine::resortFerryPose(float(GetTime())))>=0 && eleeveon::engine::gangwayContains(eleeveon::engine::ferryGangway(eleeveon::engine::ferryTerminal(eleeveon::engine::resortFerryPose(float(GetTime()))),eleeveon::engine::resortFerryPose(float(GetTime()))),xy(p))) && eleeveon::engine::openWater(xy(p),eleeveon::engine::worldCoasts()) && (!atlas.onLandOrBridge(p)||body_.height<0)){
  if(!initialized_||!global_){body_.height=eleeveon::engine::seaLevel-1.15f;body_.velocity=0;}
  initialized_=true;global_=true;body_.grounded=false;
  eleeveon::engine::substeps(dt,.025f,[&](float step){eleeveon::engine::swimVertical(body_.height,body_.velocity,step,eleeveon::engine::vesselSurface({p.x,p.y},float(GetTime())), mode_!=5 && IsKeyDown(KEY_LEFT_CONTROL) && !IsKeyDown(KEY_SPACE)?1.f:0.f);});
  airPose_.step(false,dt);return;
 }
 if(!initialized_||global_!=global||!enabled_){body_.reset(g);initialized_=true;global_=global;follow_.reset();}
 if(enabled_){float blend=1-std::exp(-9.f*std::max(0.f,dt));runBlend_+=(float(IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT))-runBlend_)*blend;crouchBlend_+=(float(mode_!=5&&driver_<0&&IsKeyDown(KEY_LEFT_CONTROL))-crouchBlend_)*blend;if(global){float feet=body_.height;float ceiling=roadAndTunnelCeiling(atlas,p,feet,feet+eleeveon::engine::humanCollisionHeight(1.f));for(auto i:atlas.nearbyBuildings(p,10.f/S)){const auto& b=atlas.buildings()[i];float x=(p.x-b.position.x)*S,z=(p.y-b.position.y)*S,w=b.width*S,d=b.depth*S;if(std::abs(x)>w/2+1||std::abs(z)>d/2+1)continue;auto site=buildingSite(terrainFor(atlas),b);if(!accessible(b,site.second-site.first))continue;auto check=[&](const eleeveon::engine::BuildingBox& box){float bottom=site.second+box.y-box.h/2;if(bottom>=feet+eleeveon::engine::humanCollisionHeight(1.f)&&std::abs(x-box.x)<=box.w/2+.85f&&std::abs(z-box.z)<=box.d/2+.85f)ceiling=std::min(ceiling,bottom);};for(auto f:eleeveon::engine::fixtures(w,d,b.heightMeters,b.visual))if(f.solid)check(f.box);for(auto wall:eleeveon::engine::interiorWalls(w,d,b.heightMeters))check(wall);}crouchBlend_=eleeveon::engine::safeCrouch(crouchBlend_,ceiling-feet);}follow_.step(p.x*S,p.y*S,dt,autoFollow_&&mode_==1&&!IsMouseButtonDown(MOUSE_BUTTON_RIGHT),yaw_);float old=body_.height;float clearance=eleeveon::engine::humanCollisionHeight(crouchBlend_);bool jump=mode_!=5&&IsKeyPressed(KEY_SPACE);eleeveon::engine::substeps(dt,.025f,[&](float step){body_.step(step,g,jump);jump=false;});if(global && body_.height>old){float ceiling=roadAndTunnelCeiling(atlas,p,old,old+clearance);if(body_.height+clearance>ceiling){body_.height=std::max(old,ceiling-clearance);body_.velocity=0;}}airPose_.step(body_.grounded,dt);}
}
void Scene3D::input(float dt,bool mapWheel){
 if(IsKeyPressed(KEY_F8)&&boatKind_<0&&!flying_){enabled_=!enabled_;resetPhysics();}
 if(!enabled_)return;
 if(!flying_&&mode_==7)mode_=1;
 if(IsKeyPressed(KEY_F7)){mode_=(mode_+1)%(flying_?8:7);freeOffset_={};}
 if(IsKeyPressed(KEY_F6)&&!IsKeyDown(KEY_LEFT_CONTROL))autoFollow_=!autoFollow_;
 if(IsMouseButtonDown(MOUSE_BUTTON_RIGHT)){follow_.manual();auto d=GetMouseDelta();yaw_-=d.x*.0035f*cameraSensitivity_;pitch_=std::clamp(pitch_+d.y*.005f*cameraSensitivity_,-.2f,1.35f);}
 zoom_=std::clamp(zoom_*std::pow(.88f,(mapWheel?0.f:GetMouseWheelMove())),.35f,8.f);
 if(mode_==5&&!flying_){float x=float(IsKeyDown(KEY_D))-float(IsKeyDown(KEY_A)),z=float(IsKeyDown(KEY_S))-float(IsKeyDown(KEY_W));freeOffset_.x+=(x*std::cos(yaw_)+z*std::sin(yaw_))*dt*60;freeOffset_.z+=(-x*std::sin(yaw_)+z*std::cos(yaw_))*dt*60;freeOffset_.y+=(float(IsKeyDown(KEY_SPACE))-float(IsKeyDown(KEY_LEFT_CONTROL)))*dt*40;}
}
Vec2 Scene3D::movement(Vec2 v)const{if(mode_==5)return {};if(v.x!=lastMove_.x||v.y!=lastMove_.y||IsMouseButtonDown(MOUSE_BUTTON_RIGHT)||!autoFollow_||mode_!=1)moveYaw_=yaw_;lastMove_=v;return {v.x*std::cos(moveYaw_)+v.y*std::sin(moveYaw_),-v.x*std::sin(moveYaw_)+v.y*std::cos(moveYaw_)};}
const char* Scene3D::label()const{static const char* names[]={"First person","Third person","Overhead","Diagonal","Side","Free camera","Front exterior","Cabin view"};return enabled_?TextFormat(eleeveon::mobile::hint("%s | F6 follow | F7 camera | F8 2D | RMB orbit","%s | Drag to look"),names[std::clamp(mode_,0,7)]):eleeveon::mobile::hint("2D fallback | F8 3D","2D view");}

}
