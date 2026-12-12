#pragma once
#include "RecoveryTerrain.hpp"
#include "SpaceVehicles.hpp"
#include "FacilityLayout.hpp"
namespace eleeveon::engine::space {
struct RecoveryDestination { const char* name; double x,z,radius; };
inline constexpr RecoveryDestination verticalCrewPad{"Crew spacecraft landing pad",3100,2000,24};
inline constexpr RecoveryDestination capsuleLandField{"Capsule recovery field",3000,2000,65};
inline constexpr RecoveryDestination capsuleOceanZone{"Coastal splashdown zone",1850,2000,180};
inline constexpr RecoveryDestination boosterLandingSite{"Booster landing / capture complex",3100,1600,8};
inline constexpr RecoveryDestination crewCaptureTower{"Starship crew capture tower",3220,2000,2};
inline constexpr double crewCaptureHeight=25.;
inline constexpr RecoveryDestination recoveryDestination(RecoveryMode mode){
 switch(mode){case RecoveryMode::CapsuleOcean:return capsuleOceanZone;case RecoveryMode::CapsuleLand:return capsuleLandField;case RecoveryMode::VerticalPad:return verticalCrewPad;case RecoveryMode::TowerCapture:return crewCaptureTower;default:return {"Aerospace recovery runway",aerospaceRunwayX,aerospaceTouchdownZ,aerospaceRunwayWidth/2};}
}
inline bool recoveryFacilityClearance(double x,double z,double extra=0){return std::hypot(x-crewCaptureTower.x,z-crewCaptureTower.z)<30+extra||std::hypot(x-verticalCrewPad.x,z-verticalCrewPad.z)<verticalCrewPad.radius+extra||std::hypot(x-capsuleLandField.x,z-capsuleLandField.z)<capsuleLandField.radius+extra||std::hypot(x-boosterLandingSite.x,z-boosterLandingSite.z)<22+extra;}
inline double recoveryRange(planet::Planet b,planet::Vec p,double time,RecoveryDestination dest){auto q=surfaceFlightPosition(b,p,time);return std::hypot(q.x-dest.x,q.z-dest.z);}
inline bool recoverySiteContact(planet::Planet b,planet::Vec p,double time,RecoveryMode mode){auto q=surfaceFlightPosition(b,p,time);auto dest=recoveryDestination(mode);if(!region::inTarget({q.x,q.z})||std::hypot(q.x-dest.x,q.z-dest.z)>dest.radius)return false;return mode==RecoveryMode::CapsuleOcean?!recoveryLand(q.x,q.z):recoveryLand(q.x,q.z);}
// Powered terminal guidance uses the same rotating site, ground height, engine limits and air-relative velocity as flight physics.
inline planet::Vec poweredLandingDemand(planet::Planet b,planet::Vec p,planet::Vec v,double time,double maxAccel,RecoveryDestination dest){using namespace planet;auto up=p*(1/norm(p)),air=v-rotatingAirVelocity(b,p);double vertical=dot(air,up);auto horizontal=air-up*vertical;auto q=surfaceFlightPosition(b,p,time);const bool tower=dest.x==crewCaptureTower.x&&dest.z==crewCaptureTower.z;double height=std::max(0.,q.y-(tower?recoveryGround(dest.x,dest.z)+crewCaptureHeight:recoveryGround(q.x,q.z)));auto target=rotateToInertial(b,position(b,atlasToGeo(b,dest.x,dest.z,recoveryGround(dest.x,dest.z))),-time);auto error=target-p;error=error-up*dot(error,up);double distance=norm(error);double braking=std::max(1.,maxAccel-b.surfaceGravity);double sink=-std::min({100.,std::sqrt(height*braking*.7)+.6,height*.12+.6});if(height<120&&distance>dest.radius*.45)sink=std::clamp(((tower?8.:30.)-height)*.4,-6.,4.);auto desired=error*std::min(.12,std::min(110.,std::sqrt(std::max(0.,distance)*braking*.5))/std::max(1.,distance));// Drag is handled by the integrator; the controller closes velocity error.
 
 auto demand=up*(b.surfaceGravity+(sink-vertical)*.8)+(desired-horizontal)*.65;double mag=norm(demand);return mag>maxAccel?demand*(maxAccel/mag):demand;}
}
