#pragma once
#include "eleeveon/engine/RegionalGroundPlay.hpp"
#include "eleeveon/graphics/Draw.hpp"
#include "eleeveon/input/Actions.hpp"
#include "eleeveon/platform/Window.hpp"
#include "eleeveon/ui/UI.hpp"
namespace eleeveon::worlds::native {
namespace p=engine::planet;
struct Controls {double forward=0,steer=0,brake=0;bool interact=false,nextAirport=false,nextVehicle=false;};
struct GroundCheckpoint {p::Geo player{},vehicle{};double heading=0,vehicleHeading=0;int kind=0,mode=0;}; // 0 walking, 1 parked, 2 seated/stopped
inline bool validGroundGeo(p::Geo q){return std::isfinite(q.lat)&&std::isfinite(q.lon)&&std::isfinite(q.alt)&&std::abs(q.lat)<=p::pi/2&&std::abs(q.lon)<=p::pi&&std::abs(q.alt)<=10000;}
// Same geographic coordinates, tile contact and vehicle controller as the legacy regional mode.
class RegionalSession {
 p::stream::Survey survey_; p::stream::RegionalGroundPlay ground_; int airport_=0,vehicle_=0;
public:
 bool start(int airport);
 bool startAt(int airport,p::Geo location,double heading);
 void step(double seconds,Controls controls);
 bool checkpoint(GroundCheckpoint&)const;bool restoreCheckpoint(int airport,const GroundCheckpoint&);
 const auto& survey()const{return survey_;}
 const auto& ground()const{return ground_;}
 int airport()const{return airport_;} int vehicleKind()const{return vehicle_;}
};
struct TouchLayout {ui::Rect left,right,forward,reverse,brake,interact,airport,vehicle;};
TouchLayout controlsLayout(int width,int height);
class Input {
 input::Actions actions_; std::map<unsigned,std::string> contacts_;
public:
 Input();
 Controls poll(int width,int height,const std::vector<platform::WindowEvent>& events);
};
void orientedBox(graphics::DrawList&,math::Vec3,math::Vec3,double,graphics::Color,const graphics::Matrix&);
struct AircraftVisual {p::Geo location; math::Vec3 front,right,up;};
void drawAirframe(graphics::DrawList&,math::Vec3 origin,math::Vec3 front,math::Vec3 right,math::Vec3 up,const graphics::Matrix&);
void drawRegion(const RegionalSession&,graphics::DrawList&,int width,int height,const AircraftVisual* aircraft=nullptr,bool showMini=true,int camera=0);
}
