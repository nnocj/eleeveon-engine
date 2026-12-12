#include "eleeveon/engine/TerrainPalette.hpp"
#include "eleeveon/worlds/NativeAveron.hpp"
#include "eleeveon/engine/WorldCoasts.hpp"
#include "eleeveon/engine/RoadEngineering.hpp"
#include "eleeveon/engine/SurfaceSafety.hpp"
#include "eleeveon/engine/ArchitectureCache.hpp"
#include "eleeveon/engine/BuildingGeometry.hpp"
#include "eleeveon/engine/SubseaRoad.hpp"
#include "eleeveon/engine/RoadTunnel.hpp"
#include "labadi/RoadNetwork.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iomanip>
namespace eleeveon::worlds::native {
using namespace engine;using namespace graphics;using math::Vec3;
namespace {
std::vector<std::string> split(const std::string& s,char delimiter){std::istringstream in(s);std::vector<std::string> v;std::string a;while(std::getline(in,a,delimiter))v.push_back(a);return v;}
float num(const std::string& s){std::size_t n=0;float f=std::stof(s,&n);if(n!=s.size()||!std::isfinite(f)||std::abs(f)>1000000)throw std::runtime_error("invalid atlas number");return f;}
template<class F> void csv(const std::filesystem::path& p,F fn){std::ifstream in(p);if(!in)throw std::runtime_error("missing atlas: "+p.string());std::string s;std::getline(in,s);while(std::getline(in,s)){if(!s.empty()&&s.back()=='\r')s.pop_back();if(s.empty()||s[0]=='#')continue;fn(split(s,','));}}
Point2 atlas(float x,float z){return {x*10,z*10};}
void quad(DrawList& l,Vec3 a,Vec3 b,Vec3 c,Vec3 d,Color k,const Matrix& m){l.triangle(a,b,c,k,m);l.triangle(a,c,d,k,m);}
}
AveronSession::AveronSession():terrain_(worldCoasts()){}
void AveronSession::load(const std::filesystem::path& root){school_=SchoolInterior{};renderGrid_.spacing=0;for(auto& grid:outerGrids_)grid.spacing=0;roads_.clear();buildings_.clear();places_.clear();chunks_.clear();plants_.clear();plantX_=plantZ_=-99999;
 csv(root/"roads.csv",[&](auto v){if(v.size()!=6)throw std::runtime_error("invalid road row");if(v[1]=="rail_tunnel")return;std::vector<Point2> path;for(auto s:split(v[5],'|')){auto q=split(s,':');if(q.size()!=2)throw std::runtime_error("invalid road point");path.push_back({num(q[0]),num(q[1])});}int level=int(num(v[4]));if(level<0||path.size()<2)return;auto r=makeRoadSurface(terrain_,path,labadi::roads::widthFor(v[1]),level>0);if(level==0)for(size_t i=0;i<r.heights.size();++i)r.heights[i]=(airportPavement(r.sections[i].center.x*.1f,r.sections[i].center.z*.1f)?3.f:terrain_.height(r.sections[i].center))+.08f;if(v[1]=="road_tunnel")subseaProfile(r);else balanceGrade(r,v[1]=="motorway"?.05f:v[1]=="gravel"?.12f:.08f);r.buildBlocks();roads_.push_back({v[0],v[1],level,std::move(r)});});
 csv(root/"places.csv",[&](auto v){if(v.size()!=4)throw std::runtime_error("invalid place row");places_.push_back({v[0],{num(v[2]),num(v[3])}});});
 csv(root/"buildings.csv",[&](auto v){if(v.size()!=8)throw std::runtime_error("invalid building row");LocalBuilding b{v[0],v[2],{num(v[3]),num(v[4])},num(v[5]),num(v[6]),num(v[7])*3.4f,0,v[1],int(num(v[7]))};if(b.width<=0||b.depth<=0||b.height<=0||b.height>204||!landFootprint(b.center,b.width/2,b.depth/2,worldCoasts()))return;for(auto& r:roads_)if(std::isfinite(r.surface.sampleWithin(b.center,r.surface.width/2+std::hypot(b.width,b.depth)/2+24)))return;for(auto& old:buildings_)if(old.id==b.id||(std::abs(old.center.x-b.center.x)<(old.width+b.width)/2+22&&std::abs(old.center.z-b.center.z)<(old.depth+b.depth)/2+22))return;b.base=groundHeight(b.center.x*.1f,b.center.z*.1f);float low=b.base;for(float dx:{-.5f,0.f,.5f})for(float dz:{-.5f,0.f,.5f})low=std::min(low,groundHeight((b.center.x+dx*b.width)*.1f,(b.center.z+dz*b.depth)*.1f));b.foundation=std::max(.12f,b.base-low+.12f);chunks_.insert(b.center.x,b.center.z,b.width,b.depth,buildings_.size());buildings_.push_back(std::move(b));});
 if(roads_.empty()||places_.empty()||buildings_.empty())throw std::runtime_error("empty Averon atlas");
 if(std::filesystem::exists(root/"school.cfg")){school_.load(root);school_.base=groundHeight(school_.x,school_.z)+.12;for(int dx=-6;dx<=6;dx+=2)for(int dz=-5;dz<=7;dz+=2){float xx=float(school_.x+dx),zz=float(school_.z+dz);if(!land(xx,zz)||airportPavement(xx,zz)||std::abs(groundHeight(xx,zz)-school_.base)>.48)throw std::runtime_error("unsafe school footprint");for(auto& b:buildings_)if(std::abs(xx*10-b.center.x)<b.width/2+10&&std::abs(zz*10-b.center.z)<b.depth/2+10)throw std::runtime_error("school overlaps building");for(auto& r:roads_)if(std::isfinite(r.surface.sampleWithin(atlas(xx,zz),r.surface.width/2+12)))throw std::runtime_error("school overlaps road");}school_.enabled=true;places_.push_back({school_.name,atlas(float(school_.x),float(school_.z+6.5))});}}
bool AveronSession::land(float x,float z)const{if(!std::isfinite(x)||!std::isfinite(z)||!region::inTarget({x,z}))return false;if(airportPavement(x,z))return true;for(auto& c:worldCoasts())if(inside(atlas(x,z),c))return true;return false;}
float AveronSession::groundHeight(float x,float z)const{
 if(airportPavement(x,z))return 3.f;
 auto p=atlas(x,z);float h=terrain_.height(p),best=INFINITY;
 for(auto& r:roads_)if(r.level==0){float v=r.surface.subsea?subseaFloor(r.surface,p):r.surface.sample(p);if(std::isfinite(v)&&(!r.surface.subsea||!preserveSubseaCover(h,v)))best=std::min(best,v-.14f);}
 return std::isfinite(best)?std::min(h,best):h;
}
float AveronSession::tunnelFloor(float x,float z)const{auto p=atlas(x,z);for(auto& r:roads_)if(r.surface.subsea){auto floor=subseaFloor(r.surface,p);if(std::isfinite(floor))return floor;}return -INFINITY;}
bool AveronSession::inTunnel(float x,float z,float feet)const{float floor=tunnelFloor(x,z);return std::isfinite(floor)&&std::abs(feet-floor)<.8f;}
bool AveronSession::tunnelCovered(const LocalRoad& road,std::size_t section)const{return road.surface.subsea&&coveredRoadSection(road.surface,terrain_,section);}
float AveronSession::surface(float x,float z,float previous)const{if(school_.near(x,z)&&std::abs(previous-school_.base)<.65)return float(school_.base);auto p=atlas(x,z);float floor=tunnelFloor(x,z);if(std::isfinite(floor)&&std::abs(floor-previous)<=.65f)return floor;float h=land(x,z)?groundHeight(x,z):-INFINITY;for(auto& r:roads_){if(r.surface.subsea)continue;float v=r.surface.sample(p);if(!std::isfinite(v))continue;if(v<=previous+.65f)h=std::max(h,v);}return h;}
const std::vector<LocalPlant>& AveronSession::vegetation()const{
 int cx=int(std::floor(x_/36)),cz=int(std::floor(z_/36));if(cx==plantX_&&cz==plantZ_)return plants_;plantX_=cx;plantZ_=cz;plants_.clear();constexpr int step=180;const auto& coasts=worldCoasts();
 for(int z=(cz-4)*360;z<=(cz+5)*360;z+=step)for(int x=(cx-4)*360;x<=(cx+5)*360;x+=step){unsigned seed=plantHash(unsigned(x)*73856093u^unsigned(z)*19349663u);Point2 q{float(x)+plantRandom(seed)*120-60,float(z)+plantRandom(seed+1)*120-60};float mx=q.x*.1f,mz=q.z*.1f;if(!land(mx,mz)||airportPavement(mx,mz)||school_.near(mx,mz,4))continue;float coast=1e9f;for(auto& c:coasts)if(inside(q,c))for(size_t i=0;i<c.size();++i)coast=std::min(coast,segmentDistance(q,c[i],c[(i+1)%c.size()]));if(coast<35||coast>1e8f)continue;bool clear=true;for(auto& r:roads_)if(std::isfinite(r.surface.sampleWithin(q,r.surface.width*.5f+65))){clear=false;break;}if(!clear)continue;for(auto i:chunks_.nearby(q.x,q.z,65)){auto& b=buildings_[i];if(std::abs(q.x-b.center.x)<b.width*.5f+65&&std::abs(q.z-b.center.z)<b.depth*.5f+65){clear=false;break;}}if(!clear)continue;float y=groundHeight(mx,mz);plants_.push_back({q,y,makePlant(plantKind(coast,y,seed),seed)});}return plants_;
}
bool AveronSession::clear(float x,float z,float previous,float radius,float& h)const{if(!region::inTarget({x,z})||school_.collision(x,z,radius))return false;h=surface(x,z,previous);if(!std::isfinite(h)||std::abs(h-previous)>.65f)return false;auto p=atlas(x,z);if(inTunnel(x,z,h)&&h<groundHeight(x,z)-1)return true;for(auto i:chunks_.nearby(p.x,p.z,radius*10)){auto& b=buildings_[i];if(std::abs(p.x-b.center.x)<b.width/2+radius*10&&std::abs(p.z-b.center.z)<b.depth/2+radius*10)return false;}return true;}
bool AveronSession::footprint(const VehiclePhysics& m,const VehicleDesign& d,float prev,float& h)const{if(school_.near(m.x,m.z,std::hypot(d.width,d.length)/2+.2)||!clear(m.x,m.z,prev,.2f,h))return false;for(float a:{-d.width/2,d.width/2})for(float b:{-d.length/2,d.length/2}){float q; if(!clear(m.x+a*std::cos(m.heading)+b*std::sin(m.heading),m.z-a*std::sin(m.heading)+b*std::cos(m.heading),h,.1f,q))return false;}return true;}
bool AveronSession::start(std::string_view name){auto p=std::find_if(places_.begin(),places_.end(),[&](auto& v){return v.name==name;});if(p==places_.end())return false;float best=INFINITY;bool found=false;for(auto& r:roads_)if(r.level==0&&!r.surface.subsea)for(size_t i=0;i<r.surface.sections.size();++i){auto s=r.surface.sections[i];float d=std::hypot(s.center.x-p->center.x,s.center.z-p->center.z),h;if(d>=best||!clear(s.center.x*.1f,s.center.z*.1f,r.surface.heights[i],.5f,h))continue;best=d;found=true;x_=s.center.x*.1f;z_=s.center.z*.1f;y_=h;yaw_=std::atan2(s.normal.z,-s.normal.x);}if(found){school_.seated=-1;driving_=parked_=false;vehicle_={};status_=std::string(name)+" - nearest surface road";}return found;}
bool AveronSession::startAt(float x,float z,float yaw){float h;if(!std::isfinite(yaw)||!clear(x,z,groundHeight(x,z),.4f,h))return false;school_.seated=-1;x_=x;z_=z;y_=h;yaw_=yaw;driving_=parked_=false;vehicle_={};status_="Disembarked at aircraft";return true;}
bool AveronSession::startSchool(){if(!school_.enabled||!startAt(float(school_.x),float(school_.z+6.5),float(math::pi)))return false;status_="Old City School - E opens entrance";return true;}
bool AveronSession::checkpoint(GroundCheckpoint& c)const{if(school_.inside(x_,z_))return false;if(driving_&&std::abs(vehicle_.motion.speed)>.5f)return false;c={};c.player=p::atlasToGeo(p::Planet{},x_,z_,y_);c.heading=yaw_;c.kind=kind_;c.mode=driving_?2:parked_?1:0;if(c.mode){c.vehicle=p::atlasToGeo(p::Planet{},vehicle_.motion.x,vehicle_.motion.z,vehicle_.height);c.vehicleHeading=vehicle_.motion.heading;}return true;}
bool AveronSession::restoreCheckpoint(const GroundCheckpoint& c){if(!validGroundGeo(c.player)||!std::isfinite(c.heading)||c.kind<0||c.kind>5||c.mode<0||c.mode>2)return false;auto q=p::geoToAtlas(p::Planet{},c.player);float h;if(!clear(float(q.x),float(q.z),float(q.y),.4f,h))return false;DrivenVehicle v{};if(c.mode){if(!validGroundGeo(c.vehicle)||!std::isfinite(c.vehicleHeading))return false;auto at=p::geoToAtlas(p::Planet{},c.vehicle);v.design=vehicleDesign(static_cast<VehicleKind>(c.kind));v.motion.spec=v.design.physics;v.motion.x=float(at.x);v.motion.z=float(at.z);v.motion.heading=float(c.vehicleHeading);if(!footprint(v.motion,v.design,float(at.y),v.height))return false;if(c.mode==2&&std::hypot(q.x-at.x,q.z-at.z)>.5)return false;}
 if(school_.inside(float(q.x),float(q.z)))return false;school_.seated=-1;x_=float(q.x);z_=float(q.z);y_=h;yaw_=float(c.heading);kind_=c.kind;vehicle_=std::move(v);driving_=c.mode==2;parked_=c.mode==1;status_="Checkpoint restored";return true;}
void AveronSession::step(double dt,Controls c){if(!std::isfinite(dt)||dt<=0||!std::isfinite(c.forward)||!std::isfinite(c.steer)||!std::isfinite(c.brake))return;dt=std::min(dt,.05);c.forward=std::clamp(c.forward,-1.,1.);c.steer=std::clamp(c.steer,-1.,1.);c.brake=std::clamp(c.brake,0.,1.);if(c.nextVehicle&&!driving_&&!parked_)kind_=(kind_+1)%6;
 if(!driving_&&c.interact&&school_.interact(x_,z_,yaw_,status_)){if(school_.inside(x_,z_))y_=float(school_.base);return;}if(school_.seated>=0){yaw_=std::remainder(yaw_+float(c.steer*dt*1.8),float(2*math::pi));return;}
 if(c.interact){if(driving_){if(std::abs(vehicle_.motion.speed)<.5f){for(float side:{1.f,-1.f}){float dist=vehicle_.design.width/2+1,xx=x_+side*dist*std::cos(yaw_),zz=z_-side*dist*std::sin(yaw_),h;bool blocked=false;for(auto& r:roads_)if((r.level>0||r.surface.subsea)&&r.surface.overlaps(atlas(x_,z_),atlas(xx,zz),r.surface.width)&&barrierCrossing(r.surface,atlas(x_,z_),atlas(xx,zz),y_,1.8f)){blocked=true;break;}if(!blocked&&clear(xx,zz,y_,.4f,h)){x_=xx;z_=zz;y_=h;parked_=true;driving_=false;break;}}}}else if(parked_){if(std::hypot(x_-vehicle_.motion.x,z_-vehicle_.motion.z)<6){driving_=true;parked_=false;x_=vehicle_.motion.x;z_=vehicle_.motion.z;y_=vehicle_.height;yaw_=vehicle_.motion.heading;}}else{auto d=vehicleDesign(static_cast<VehicleKind>(kind_));for(float off:{0.f,5.f,-5.f,9.f,-9.f}){VehiclePhysics m;m.spec=d.physics;m.heading=yaw_;m.x=x_+std::sin(yaw_)*off;m.z=z_+std::cos(yaw_)*off;float h;if(!footprint(m,d,y_,h))continue;vehicle_={d,m,h,false};driving_=true;x_=m.x;z_=m.z;y_=h;break;}}}
 if(driving_){VehicleInput in{float(std::abs(c.forward)),float(c.brake),float(c.steer),c.forward<0};float ahead=surface(x_+4*std::sin(yaw_),z_+4*std::cos(yaw_),y_);float grade=std::isfinite(ahead)?std::clamp((ahead-y_)/4,-.6f,.6f):0;bool ok=driveStep(vehicle_,float(dt),in,grade,[&](auto& m){float q;if(!footprint(m,vehicle_.design,y_,q))return false;for(auto& r:roads_)if((r.level>0||r.surface.subsea)&&r.surface.overlaps(atlas(x_,z_),atlas(m.x,m.z),r.surface.width)&&barrierCrossing(r.surface,atlas(x_,z_),atlas(m.x,m.z),y_,vehicle_.design.height))return false;return true;});x_=vehicle_.motion.x;z_=vehicle_.motion.z;yaw_=vehicle_.motion.heading;float actual=surface(x_,z_,y_);if(std::isfinite(actual))y_=vehicle_.height=actual;status_=ok?"Driving":"Obstacle / steep edge - reverse to clear";}
 else{yaw_=std::remainder(yaw_+float(c.steer*dt*1.8),float(2*math::pi));float xx=x_+std::sin(yaw_)*float(c.forward*dt*4),zz=z_+std::cos(yaw_)*float(c.forward*dt*4),h;bool blocked=false;for(auto& r:roads_)if((r.level>0||r.surface.subsea)&&r.surface.overlaps(atlas(x_,z_),atlas(xx,zz),r.surface.width)&&barrierCrossing(r.surface,atlas(x_,z_),atlas(xx,zz),y_,1.8f)){blocked=true;break;}if(!blocked&&clear(xx,zz,y_,.4f,h)){x_=xx;z_=zz;y_=h;status_=school_.inside(x_,z_)?"School - E opens doors / sits at chairs":school_.near(x_,z_,2)?"School entrance - E opens door":parked_?"Vehicle parked - ENTER to reboard":"Walking";}else status_="Obstacle / water / steep edge";}}
const TerrainRenderGrid& AveronSession::renderTerrain()const{
 constexpr int n=TerrainRenderGrid::cells,k=TerrainRenderGrid::stride;
 float spacing=std::isfinite(tunnelFloor(x_,z_))?3.f:8.f;
 float ax=std::floor(x_/spacing)*spacing-n/2*spacing,az=std::floor(z_/spacing)*spacing-n/2*spacing;
 auto& old=renderGrid_;if(old.spacing==spacing&&old.ax==ax&&old.az==az){old.refreshed=0;return old;}
 TerrainRenderGrid next;next.spacing=spacing;next.ax=ax;next.az=az;
 bool overlap=old.spacing==spacing;int dx=overlap?int((ax-old.ax)/spacing):0,dz=overlap?int((az-old.az)/spacing):0;
 for(int j=0;j<k;++j)for(int i=0;i<k;++i){auto& out=next.nodes[j*k+i];int oi=i+dx,oj=j+dz;
  if(overlap&&oi>=0&&oi<k&&oj>=0&&oj<k){out=old.at(oi,oj);continue;}
  float xx=ax+i*spacing,zz=az+j*spacing;bool solid=land(xx,zz);float y=groundHeight(xx,zz),floor=tunnelFloor(xx,zz);bool ramp=std::isfinite(floor)&&!preserveSubseaCover(solid?y:0.f,floor);out={solid||ramp?y:-.12f,solid||ramp};++next.refreshed;
 }old=std::move(next);return old;
}
const TerrainOuterGrid& AveronSession::renderOuterTerrain()const{
 const auto& inner=renderTerrain();
 if(inner.spacing!=8)return disabledOuterGrid_;
 auto phase=[](float a){int q=int(a/8);return (q%4+4)%4;};
 auto& old=outerGrids_[phase(inner.az)*4+phase(inner.ax)];
 constexpr float spacing=32;constexpr int n=TerrainOuterGrid::cells,k=TerrainOuterGrid::stride,lo=TerrainOuterGrid::innerBegin,hi=TerrainOuterGrid::innerEnd;
 float ax=inner.ax-lo*spacing,az=inner.az-lo*spacing;
 if(old.spacing==spacing&&old.ax==ax&&old.az==az){old.refreshed=0;return old;}
 TerrainOuterGrid next;next.spacing=spacing;next.ax=ax;next.az=az;
 bool overlap=old.spacing==spacing&&std::fmod(ax-old.ax,spacing)==0&&std::fmod(az-old.az,spacing)==0;
 int dx=overlap?int((ax-old.ax)/spacing):0,dz=overlap?int((az-old.az)/spacing):0;
 for(int j=0;j<k;++j)for(int i=0;i<k;++i){
  if(i>lo&&i<hi&&j>lo&&j<hi)continue;
  auto& out=next.nodes[j*k+i];
  if(i>=lo&&i<=hi&&j>=lo&&j<=hi){out=inner.at((i-lo)*4,(j-lo)*4);continue;}
  int oi=i+dx,oj=j+dz;
  if(overlap&&oi>=0&&oi<=n&&oj>=0&&oj<=n&&!(oi>=lo&&oi<=hi&&oj>=lo&&oj<=hi)){out=old.at(oi,oj);continue;}
  float xx=ax+i*spacing,zz=az+j*spacing;bool solid=land(xx,zz);float y=groundHeight(xx,zz),floor=tunnelFloor(xx,zz);bool ramp=std::isfinite(floor)&&!preserveSubseaCover(solid?y:0.f,floor);out={solid||ramp?y:-.12f,solid||ramp};++next.refreshed;
 }old=std::move(next);return old;
}
void drawAveron(const AveronSession& g,DrawList& l,int w,int h,const AircraftVisual* aircraft,bool showMini,int camera){if(w<=0||h<=0)return;const float x=g.x(),z=g.z(),y=g.y();auto p=[&](float xx,float zz,float yy){return Vec3{xx-x,yy-y,zz-z};};auto pt=[&](Point2 a,float yy){return p(a.x*.1f,a.z*.1f,yy);};Vec3 forward{std::sin(g.yaw()),0,std::cos(g.yaw())};Vec3 eye=-forward*(g.driving()?13:9)+Vec3{0,g.driving()?5.:3.8,0},focus=forward*8+Vec3{0,1.3,0},up{0,1,0};if(g.school().near(x,z,1.8)&&!g.driving()){camera=1;eye=Vec3{0,g.school().seated>=0?1.2:1.65,0};focus=eye+forward*8;}else if(camera==1){eye=forward*(g.driving()?1.5:.3)+Vec3{0,1.8,0};}else if(camera==2){eye=forward*13+Vec3{0,5,0};focus={0,1,0};}else if(camera==3){eye={0,48,0};focus={};up={0,0,-1};}auto vp=multiply(perspective(math::pi/3,double(w)/h,.2,2500),lookAt(eye,focus,up));
 const auto& grid=g.renderTerrain();constexpr int n=TerrainRenderGrid::cells;float ax=grid.ax,az=grid.az,spacing=grid.spacing;
 auto terrainFace=[&](Vec3 a,Vec3 b,Vec3 c,bool solid){
  Color color{52,115,160,255};if(solid){float h=float((a.y+b.y+c.y)/3+y);float slope=float(std::hypot(b.y-a.y,c.y-a.y));auto rgb=terrainPalette(h,slope,float((a.x+b.x+c.x)/3+x)*10,float((a.z+b.z+c.z)/3+z)*10);color={rgb.r,rgb.g,rgb.b,255};}l.triangle(a,b,c,color,vp);
 };
 const auto& outer=g.renderOuterTerrain();
 if(outer.spacing>0){constexpr int lo=TerrainOuterGrid::innerBegin,hi=TerrainOuterGrid::innerEnd;
  struct Corner{Vec3 pos;bool solid;};
  auto coarse=[&](int i,int j){auto a=outer.at(i,j);return Corner{p(outer.ax+i*outer.spacing,outer.az+j*outer.spacing,a.height),a.land};};
  auto fine=[&](int i,int j){auto a=grid.at(i,j);return Corner{p(ax+i*spacing,az+j*spacing,a.height),a.land};};
  auto face=[&](Corner a,Corner b,Corner c){terrainFace(a.pos,b.pos,c.pos,a.solid||b.solid||c.solid);};
  for(int j=0;j<TerrainOuterGrid::cells;++j)for(int i=0;i<TerrainOuterGrid::cells;++i){
   if(i>=lo&&i<hi&&j>=lo&&j<hi)continue;
   auto a=coarse(i,j),b=coarse(i+1,j),c=coarse(i+1,j+1),d=coarse(i,j+1);
   // Split each shared edge into four matching fine segments.
   if(j==lo-1&&i>=lo&&i<hi){face(a,b,c);for(int k=0;k<4;++k)face(a,fine((i-lo)*4+4-k,0),fine((i-lo)*4+3-k,0));}
   else if(j==hi&&i>=lo&&i<hi){face(d,b,c);for(int k=0;k<4;++k)face(d,fine((i-lo)*4+k,48),fine((i-lo)*4+k+1,48));}
   else if(i==lo-1&&j>=lo&&j<hi){face(a,c,d);for(int k=0;k<4;++k)face(a,fine(0,(j-lo)*4+k),fine(0,(j-lo)*4+k+1));}
   else if(i==hi&&j>=lo&&j<hi){face(b,c,d);for(int k=0;k<4;++k)face(b,fine(48,(j-lo)*4+4-k),fine(48,(j-lo)*4+3-k));}
   else{face(a,b,c);face(a,c,d);}
  }
 }
 for(int j=0;j<n;j++)for(int i=0;i<n;i++){auto a=grid.at(i,j),b=grid.at(i+1,j),c=grid.at(i+1,j+1),d=grid.at(i,j+1);float xx=ax+i*spacing,zz=az+j*spacing;auto A=p(xx,zz,a.height),B=p(xx+spacing,zz,b.height),C=p(xx+spacing,zz+spacing,c.height),D=p(xx,zz+spacing,d.height);terrainFace(A,B,C,a.land||b.land||c.land);terrainFace(A,C,D,a.land||c.land||d.land);}

 const auto center=atlas(x,z);for(auto& r:g.roads()){auto& s=r.surface;Point2 lo{center.x-2200,center.z-2200},hi{center.x+2200,center.z+2200};s.visitSegments(lo,hi,s.width,[&](size_t i){auto a=s.sections[i-1],b=s.sections[i];float ya=s.heights[i-1]+.035f,yb=s.heights[i]+.035f;auto aa=pt(roadEdge(a,-s.width/2),ya),ab=pt(roadEdge(a,s.width/2),ya),ba=pt(roadEdge(b,-s.width/2),yb),bb=pt(roadEdge(b,s.width/2),yb);quad(l,aa,ab,bb,ba,r.kind=="gravel"?Color{153,128,92,255}:Color{77,82,87,255},vp);if(r.kind!="gravel"&&i%3!=0)l.line(pt(a.center,ya+.04f),pt(b.center,yb+.04f),{235,220,160,255},vp);if(s.subsea){auto al=pt(roadEdge(a,-s.width/2-5),ya),ar=pt(roadEdge(a,s.width/2+5),ya),bl=pt(roadEdge(b,-s.width/2-5),yb),br=pt(roadEdge(b,s.width/2+5),yb);float cover=g.tunnelCovered(r,i)?5.5f:1.3f;Vec3 lift{0,cover,0};quad(l,al,bl,bl+lift,al+lift,{157,158,151,255},vp);quad(l,ar,br,br+lift,ar+lift,{157,158,151,255},vp);if(cover>5){quad(l,al+lift,ar+lift,br+lift,bl+lift,{111,119,123,255},vp);if(i%5==0){auto mid=(al+ar)*.5;l.box(mid+Vec3{0,5.37,0},{1.1,.12,.35},{240,217,151,255},vp);}}}if(r.level>0){l.line(aa+Vec3{0,.7,0},ba+Vec3{0,.7,0},{198,199,192,255},vp);l.line(ab+Vec3{0,.7,0},bb+Vec3{0,.7,0},{198,199,192,255},vp);}});}
 auto pavement=[&](const auto& surfaces){for(auto s:surfaces){if(std::abs(s.x-x)>220+s.width/2||std::abs(s.z-z)>220+s.length/2)continue;float ya=3.08f;quad(l,p(s.x-s.width/2,s.z-s.length/2,ya),p(s.x+s.width/2,s.z-s.length/2,ya),p(s.x+s.width/2,s.z+s.length/2,ya),p(s.x-s.width/2,s.z+s.length/2,ya),{89,94,100,255},vp);}};pavement(airportSurfaces);pavement(aerospaceSurfaces);
 static eleeveon::architecture::MeshCache cache(64);int detailed=0;
 std::vector<const LocalBuilding*> visible;for(auto i:g.visibleBuildings(420)){auto& b=g.buildings()[i];if(std::hypot(b.center.x*.1f-x,b.center.z*.1f-z)<420+std::hypot(b.width,b.depth)*.05f)visible.push_back(&b);}
 std::sort(visible.begin(),visible.end(),[&](auto a,auto b){return std::hypot(a->center.x*.1f-x,a->center.z*.1f-z)<std::hypot(b->center.x*.1f-x,b->center.z*.1f-z);});
 for(auto b:visible){auto base=pt(b->center,b->base);Color col=b->kind=="commercial"?Color{166,179,187,255}:b->kind=="landmark"?Color{191,182,157,255}:Color{196,174,147,255};float dist=std::hypot(base.x,base.z);if(dist<200)l.box(base+Vec3{0,-b->foundation/2,0},{b->width*.1,b->foundation,b->depth*.1},{123,118,108,255},vp);if(detailed<16&&dist<125){++detailed;if(auto a=eleeveon::architecture::atlasArchetype(b->visual)){const auto& mesh=cache.get(*a,b->width*.1f,b->depth*.1f,b->height,unsigned(b->floors),eleeveon::architecture::stablePalette(b->id),dist<60);for(auto t:mesh){auto at=[&](auto q){return base+Vec3{q.x,q.y,q.z};};l.triangle(at(t.a),at(t.b),at(t.c),{t.color.r,t.color.g,t.color.b,t.color.a},vp);}continue;}auto design=designBuilding(b->width*.1f,b->depth*.1f,b->height,b->floors,b->visual,true);for(auto q:design.boxes){Color c=q.part==BuildingPart::Glass?Color{69,103,121,255}:q.part==BuildingPart::Door?Color{115,86,65,255}:q.part==BuildingPart::Wall?col:Color{143,135,125,255};l.box(base+Vec3{q.x,q.y,q.z},{q.w,q.h,q.d},c,vp);}continue;}l.box(base+Vec3{0,b->height/2,0},{b->width*.1,b->height,b->depth*.1},col,vp);}
 g.school().draw(l,x,y,z,vp);
 auto branch=[&](Vec3 a,Vec3 b,double radius,Color color){auto axis=b-a;if(axis.norm()<1e-6||radius<=0)return;auto n=axis.normalized();auto u=n.cross(std::abs(n.y)>.9?Vec3{1,0,0}:Vec3{0,1,0}).normalized(),v=n.cross(u);for(int k=0;k<5;++k){double t=k*2*math::pi/5,q=(k+1)*2*math::pi/5;auto e=(u*std::cos(t)+v*std::sin(t))*radius,f=(u*std::cos(q)+v*std::sin(q))*radius;quad(l,a+e,a+f,b+f*.55,b+e*.55,color,vp);}};
 auto crown=[&](Vec3 q,double r,Color color,int sides){for(int k=0;k<sides;++k){double a=k*2*math::pi/sides,b=(k+1)*2*math::pi/sides;auto u=Vec3{r*std::cos(a),0,r*std::sin(a)},v=Vec3{r*std::cos(b),0,r*std::sin(b)};l.triangle(q+Vec3{0,r,0},q+u,q+v,color,vp);Color shade{static_cast<unsigned char>(color.r*.76),static_cast<unsigned char>(color.g*.76),static_cast<unsigned char>(color.b*.76),255};l.triangle(q-Vec3{0,r,0},q+v,q+u,shade,vp);}};
 std::vector<const LocalPlant*> plants;for(auto& site:g.vegetation())if(std::hypot(site.center.x*.1f-x,site.center.z*.1f-z)<175)plants.push_back(&site);
 std::sort(plants.begin(),plants.end(),[&](auto a,auto b){return std::hypot(a->center.x*.1f-x,a->center.z*.1f-z)<std::hypot(b->center.x*.1f-x,b->center.z*.1f-z);});
 int count=0;for(auto site:plants){if(count++>=220)break;auto base=pt(site->center,site->base);double dist=std::hypot(base.x,base.z);auto& plant=site->plant;auto rgb=foliageColor(plantHash(unsigned(int(site->center.x))*73856093u^unsigned(int(site->center.z))*19349663u));Color leaf{rgb.r,rgb.g,rgb.b,255},wood{111,82,51,255};auto at=[&](auto q){return base+Vec3{q.x,q.y,q.z};};
  if(dist>65){if(plant.height>2){branch(base,base+Vec3{0,plant.height*.85,0},.12,wood);crown(base+Vec3{0,plant.height*.9,0},plant.height*.28,leaf,4);}continue;}
  for(auto b:plant.branches)branch(at(b.a),at(b.b),b.radius,plant.height<2?leaf:wood);
  for(auto c:plant.crowns)crown(at(c.center),c.radius,leaf,6);
 }

 if(g.driving()||g.parked()){auto& v=g.vehicle();auto base=p(v.motion.x,v.motion.z,v.height);float a=v.motion.heading;for(auto b:v.design.boxes){Color c=b.part==VehiclePart::Glass||b.part==VehiclePart::DoorGlass?Color{64,92,111,255}:Color{58,130,200,255};orientedBox(l,base+Vec3{b.x*std::cos(a)+b.z*std::sin(a),b.y,-b.x*std::sin(a)+b.z*std::cos(a)},{b.w,b.h,b.d},a,c,vp);}for(auto t:v.design.wheels)orientedBox(l,base+Vec3{t.x*std::cos(a)+t.z*std::sin(a),t.y,-t.x*std::sin(a)+t.z*std::cos(a)},{t.width,t.radius*2,t.radius*2},a,{25,28,31,255},vp);}
 if(!g.driving()&&camera!=1){l.box({0,.85,0},{.55,1.5,.35},{55,130,205,255},vp);l.box({0,1.72,0},{.32,.32,.32},{190,145,110,255},vp);}
 if(aircraft){auto v=engine::planet::geoToAtlas(engine::planet::Planet{},aircraft->location);if(std::hypot(v.x-x,v.z-z)<400)drawAirframe(l,p(float(v.x),float(v.z),float(v.y)),aircraft->front,aircraft->right,aircraft->up,vp);}
 auto screen=screenProjection(w,h);auto text=[&](double xx,double yy,std::string_view t,double scale=1.5){ui::text(l,screen,xx,yy,t,{240,245,250,255},scale);};l.rectangle(0,0,w,65,{19,34,48,230},screen);auto nearest=std::min_element(g.places().begin(),g.places().end(),[&](auto& a,auto& b){return std::hypot(a.center.x-center.x,a.center.z-center.z)<std::hypot(b.center.x-center.x,b.center.z-center.z);});text(8,8,"AVERON / "+nearest->name);std::ostringstream status;status<<std::fixed<<std::setprecision(0)<<(g.driving()?"DRIVING ":"WALKING ")<<(g.driving()?g.vehicle().motion.kmh():0)<<" KM/H ALT "<<y<<" M";text(8,24,status.str());text(8,42,g.status(),1.3);
 if(showMini&&w>=640&&h>=360){double size=150,mx=w-size-8,my=74,scale=size/region::sideAtlasUnits();l.rectangle(mx,my,size,size,{49,98,139,255},screen);for(auto& coast:worldCoasts())for(size_t i=0;i<coast.size();i++){auto a=coast[i],b=coast[(i+1)%coast.size()];l.line({mx+a.x*scale,my+a.z*scale,0},{mx+b.x*scale,my+b.z*scale,0},{155,195,133,255},screen,false);}for(auto& r:g.roads()){auto& s=r.surface;for(size_t i=1;i<s.sections.size();i++){auto a=s.sections[i-1].center,b=s.sections[i].center;l.line({mx+a.x*scale,my+a.z*scale,0},{mx+b.x*scale,my+b.z*scale,0},{194,197,194,255},screen,false);}}for(auto& t:g.places())l.rectangle(mx+t.center.x*scale-1,my+t.center.z*scale-1,2,2,{221,174,79,255},screen);l.rectangle(mx+center.x*scale-3,my+center.z*scale-3,6,6,{255,225,50,255},screen);text(mx+4,my+4,"N",1.3);}
 auto layout=controlsLayout(w,h);auto button=[&](ui::Rect r,const char* t){l.rectangle(r.x,r.y,r.w,r.h,{38,70,94,230},screen);text(r.x+4,r.y+r.h/2-5,t,std::min(1.3,(r.w-8)/(6.*std::char_traits<char>::length(t))));};button(layout.left,"LEFT");button(layout.right,"RIGHT");button(layout.forward,"GO");button(layout.reverse,"BACK");button(layout.brake,"BRAKE");button(layout.interact,"ENTER");button(layout.airport,"NEXT REGION");const char* names[]={"SEDAN","SUV","TROTRO","BUS","TRUCK","MOTORCYCLE"};button(layout.vehicle,names[g.vehicleKind()]);}
}
