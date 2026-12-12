#pragma once
#include "AircraftPhysics.hpp"
namespace eleeveon::engine {
struct FlightAssist {
 bool active=false; double heading=0, altitude=0, speed=0;
 void adjustSpeed(double delta){speed=std::clamp(speed+delta,32.,65.);}
 bool engage(const AircraftPhysics& a, AircraftAir air){auto t=a.measure(air);active=!a.grounded&&!a.damaged&&!t.stalled&&t.airspeed>=28&&a.position.y-air.groundHeight>30;if(active){heading=a.yaw();altitude=a.position.y;speed=std::clamp(t.airspeed,32.,65.);}return active;}
 AircraftInput update(const AircraftPhysics& a, AircraftAir air, AircraftInput manual,bool engine){auto t=a.measure(air);if(!engine||a.grounded||a.damaged||t.stalled||t.airspeed<24||a.position.y-air.groundHeight<20||std::abs(manual.pitch)+std::abs(manual.roll)+std::abs(manual.yaw)+manual.brake>0){active=false;}if(!active)return manual;
 double error=std::remainder(heading-a.yaw(),6.283185307179586);double bank=std::clamp(error*.65,-.25,.25);double climb=std::clamp((altitude-a.position.y)*.08,-3.,3.);double pitch=std::clamp(.06+(climb-t.verticalSpeed)*.035,-.12,.18);
 manual.roll=std::clamp((bank-a.roll())*2.0,-.65,.65);manual.pitch=std::clamp((pitch-a.pitch())*2.5+t.alpha*1200./2200.,-.65,.65);manual.yaw=std::clamp(error*.25,-.25,.25);manual.throttle=std::clamp(.65+(speed-t.airspeed)*.07,0.,1.);return manual;}
};
}
