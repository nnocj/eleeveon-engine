#pragma once
#include "eleeveon/worlds/NativeRegional.hpp"
#include "eleeveon/engine/CivilFlightWorld.hpp"
#include <set>
namespace eleeveon::worlds::native {
struct FlightControls {double power=0,pitch=0,turn=0,brake=0;bool engine=false,parking=false,flaps=false,hold=false,pace=false,destination=false,landing=false,recover=false,camera=false,exit=false,guide=false,descent=false;};
class FlightSession {
 engine::CivilFlightWorld world_;engine::AircraftPhysics plane_;engine::FlightAssist hold_;int destination_=1,camera_=0;double throttle_=0,flaps_=0;bool running_=false,parking_=true;
 engine::planet::chart::Waypoint waypoint_; engine::CivilRunwayTrack::Path path_;
public:
 bool start(int airport,int side=-1);
 bool setDestination(int airport);
 bool restoreParked(p::Geo location,double heading,int destination);
 bool practiceApproach(int airport,int side=-1);
 void step(double dt,FlightControls c);
 const auto& aircraft()const{return plane_;} const auto& world()const{return world_;} const auto& path()const{return path_;}
 p::weather::Snapshot weather()const{return p::weather::at(world_.location,world_.clock);}
 void setClock(double t){if(std::isfinite(t))world_.clock=t;}
 bool engineOn()const{return running_;} bool parking()const{return parking_;} bool holding()const{return hold_.active;} double throttle()const{return throttle_;} double flaps()const{return flaps_;} int destination()const{return destination_;} int camera()const{return camera_;}
 bool canExit()const{return plane_.grounded&&!plane_.damaged&&plane_.velocity.length()<.5&&parking_&&!running_;}
 static p::Geo offset(p::Geo base,double x,double z);
 static double floor(p::Geo g){return engine::CivilFlightWorld::floor(g);}
};
struct FlightButton {const char* key;const char* label;ui::Rect rect;};
std::vector<FlightButton> flightButtons(int w,int h);
class FlightInput {std::set<std::string> keys_;std::map<unsigned,std::string> contacts_;public:FlightControls poll(int w,int h,const std::vector<platform::WindowEvent>& es);};
void drawFlight(const FlightSession&,graphics::DrawList&,int w,int h,bool showMini=true);
}
