#pragma once
#include "raylib.h"
#include <functional>
#include "eleeveon/engine/RecoveryCrew.hpp"
#include "eleeveon/engine/ConnectedAirportJourney.hpp"
#include "eleeveon/engine/MarineRecovery.hpp"
#include "eleeveon/engine/BoosterWorld.hpp"
#include "eleeveon/engine/UpperStageHandling.hpp"
#include "eleeveon/engine/TowerAccess.hpp"
#include "eleeveon/engine/TerminalSupport.hpp"
#include "eleeveon/engine/FlightNavigation.hpp"
#include "eleeveon/engine/AutoReturn.hpp"
#include "eleeveon/engine/AircraftPhysics.hpp"
#include "eleeveon/engine/FlightAssist.hpp"
#include "eleeveon/engine/CivilFlightWorld.hpp"
#include "eleeveon/engine/PlayerPreferences.hpp"
#include "eleeveon/engine/WatercraftPhysics.hpp"
#include "eleeveon/engine/SpeedometerModel.hpp"
#include "eleeveon/engine/CharacterGeometry.hpp"
#include "Types.hpp"
#include "eleeveon/engine/FollowCamera.hpp"
#include "eleeveon/engine/CameraClearance.hpp"
#include "eleeveon/engine/CharacterPhysics.hpp"
#include "eleeveon/engine/TrafficAI.hpp"
#include "eleeveon/engine/PedestrianAI.hpp"
#include "eleeveon/engine/PopulationSimulation.hpp"
namespace eleeveon::engine::space { struct Flight; }
namespace eleeveon::engine::planet::chart { struct Waypoint; }
namespace labadi {
class World; class Atlas; class Environment;
class Scene3D {
 bool gateVisible_=false; eleeveon::engine::planet::aviation_global::Flight gatePlane_;
 eleeveon::engine::space::RecoveryCrew recoveryCrew_;
 eleeveon::engine::space::MarineRecovery marineRecovery_;
 eleeveon::engine::space::TowerAccess towerAccess_;
 eleeveon::engine::space::RecoveredBoosterPose recoveredBooster_;
 eleeveon::engine::space::BoosterWorldPose liveBooster_;
 eleeveon::engine::space::TerminalServicePhase terminalServicePhase_=eleeveon::engine::space::TerminalServicePhase::Idle;
 double terminalServiceProgress_=0.;
 eleeveon::engine::space::UpperStageHandling stackGantry_;
 bool upperCarrierVisible_=false; double upperCarrierArms_=0.; float upperCarrierHeight_=25.f;
 bool terminalTowVisible_=false; Vector2 terminalTugPosition_{}; double terminalTugHeading_=0.; float recoveredDeck_=-1.f, terminalTugDeck_=-1.f;
 int recoveredVehicle_=0; double recoveredHeading_=0; bool recoveredCapsule_=false; Vector2 recoveredCapsulePosition_{};
 float drivingScale_=1.f;
 float flightTurnScale_=1.f;
 float steeringSensitivity_=.38f,cameraSensitivity_=.58f;
 eleeveon::engine::LightingMode lightingMode_=eleeveon::engine::LightingMode::Auto;
 int mode_=1; // 0 first person, 1 third, 2 overhead, 3 diagonal, 4 side, 5 free
 bool enabled_=true;
 float yaw_=0, pitch_=0.35f, zoom_=1;
 Vector3 freeOffset_{};
 eleeveon::engine::FollowCamera follow_;
 float runBlend_=0,crouchBlend_=0;
 eleeveon::engine::AirPose airPose_;
 mutable float cameraFraction_=1;
 bool autoFollow_=true;
 mutable Vec2 lastMove_{};
 mutable float moveYaw_=0;
 eleeveon::engine::CharacterPhysics body_;
 bool initialized_=false;
 bool global_=false;
 std::vector<eleeveon::engine::DrivenVehicle> fleet_;
 std::vector<eleeveon::engine::TrafficAgent> traffic_;
 std::vector<eleeveon::engine::Pedestrian> pedestrians_;
 eleeveon::engine::NPCDialogue dialogue_;
 int talking_=-1;
 std::string reply_;
 eleeveon::engine::PopulationRecords population_;
 float backgroundClock_=0;
 bool pedestriansReady_=false;
 void updatePedestrians(const Atlas&,Vector2,float,int);
 bool trafficReady_=false;
 unsigned trafficTick_=0;
 std::vector<float> trafficPending_;
 void updateTraffic(const Atlas&,Vector2,float);
 eleeveon::engine::AircraftPhysics aircraft_;
 eleeveon::engine::FlightAssist flightAssist_;
 eleeveon::engine::AutoReturn autoReturn_;
 eleeveon::engine::FlightNavigation flightNav_;
 eleeveon::engine::CivilFlightWorld civil_;
 mutable eleeveon::engine::planet::aviation_global::FlightLandscape civilLandscape_;
 bool flying_=false, aircraftParked_=false;
 eleeveon::engine::AircraftInput civilControls(float dt,eleeveon::engine::AircraftAir air,bool& manual);
 void drawCivilAircraft(Vector3 location,double time,bool runway,bool night)const;
 void drawCivilHud()const;
 Camera3D civilCamera(Vector3 p)const;
 double throttle_=0;
 bool engineOn_=false, parkingBrake_=true;
 int flapSetting_=0;
 int driver_=-1;
 int boatKind_=-1;
 bool ferryPassenger_=false;
 eleeveon::engine::WatercraftState boat_;
 eleeveon::engine::BoardingTransition boarding_;
 Vector2 boardingFrom_{},boardingTo_{};
 void initFleet(const Atlas&);
public:
 static void prepareWorldData(const Atlas&,Vector2,int stage,const std::function<void(int)>& progress={});
 void setIntercontinentalGate(bool visible,const eleeveon::engine::planet::aviation_global::Flight& f){gateVisible_=visible;gatePlane_=f;}
 void setTowerAccess(const eleeveon::engine::space::TowerAccess& access){towerAccess_=access;if(!stackGantry_.assembled()&&access.phase!=eleeveon::engine::space::TowerAccess::Idle&&recoveredCapsule_&&recoveredVehicle_==eleeveon::engine::space::reusableStarship)recoveredDeck_=float(access.hatch.y-3.);}
 void setUpperCarrier(Vector2 craft,float anchor,double arms,float attachment){upperCarrierVisible_=true;upperCarrierArms_=arms;upperCarrierHeight_=attachment;recoveredCapsulePosition_=craft;recoveredDeck_=anchor;recoveryCrew_.active=false;towerAccess_={};}
 void setStackGantry(const eleeveon::engine::space::UpperStageHandling& h){stackGantry_=h;if(h.assemblyStarted){upperCarrierVisible_=false;upperCarrierHeight_=25.f;}}
 void setMarineRecovery(const eleeveon::engine::space::MarineRecovery& rescue){marineRecovery_=rescue;}
 void setBoosterWorld(const eleeveon::engine::space::BoosterWorldPose& pose){liveBooster_=pose;}
 void rememberBooster(eleeveon::engine::space::RecoveredBoosterPose pose){if(pose.valid)recoveredBooster_=pose;}
 void rememberCapsule(Vector2 p,int vehicle=0,double heading=0){recoveredCapsule_=true;recoveredCapsulePosition_=p;recoveredVehicle_=vehicle;recoveredHeading_=heading;recoveredDeck_=-1.f;terminalTugDeck_=-1.f;recoveryCrew_.start();}
 bool recoveryCrewAt(Vector2 p)const{return recoveredCapsule_&&recoveryCrew_.active&&recoveredCapsulePosition_.x==p.x&&recoveredCapsulePosition_.y==p.y;}
 bool recoveryCrewArrived()const{return recoveryCrew_.arrived();}
 void setTerminalTow(Vector2 craft,double heading,Vector2 tug,double tugHeading,bool visible,float craftDeck=-1.f,float tugDeck=-1.f){recoveredCapsulePosition_=craft;recoveredHeading_=heading;terminalTugPosition_=tug;terminalTugHeading_=tugHeading;terminalTowVisible_=visible;recoveredDeck_=craftDeck;terminalTugDeck_=tugDeck;recoveryCrew_.active=false;}
 bool terminalTowClear(float x,float z)const{
  auto near=[&](float ax,float az,float r){float dx=ax-x,dz=az-z;return dx*dx+dz*dz<r*r;};
  for(const auto& a:traffic_)if(near(a.vehicle.motion.x,a.vehicle.motion.z,18.f))return false;
  for(const auto& a:fleet_)if(near(a.motion.x,a.motion.z,16.f))return false;
  for(const auto& a:pedestrians_)if(near(a.position.x*.1f,a.position.z*.1f,14.f))return false;
  return true;
 }
 void clearRecoveryCrew(){stackGantry_={};upperCarrierVisible_=false;upperCarrierArms_=0.;upperCarrierHeight_=25.f;marineRecovery_={};towerAccess_={};recoveredBooster_={};liveBooster_={};terminalTowVisible_=false;recoveredDeck_=terminalTugDeck_=-1.f;recoveryCrew_={};recoveredCapsule_=false;terminalServicePhase_=eleeveon::engine::space::TerminalServicePhase::Idle;}
 void setTerminalServicePhase(eleeveon::engine::space::TerminalServicePhase phase,double progress=0.){terminalServicePhase_=phase;terminalServiceProgress_=progress;}
 void updateRecoveryCrew(float dt){recoveryCrew_.update(dt);}
 void updateRecoveryWorld(const Atlas& a,Vector2 p,float dt,int minute){initFleet(a);updateTraffic(a,p,dt);updatePedestrians(a,p,dt,minute);}
 void setLightingMode(eleeveon::engine::LightingMode mode){lightingMode_=mode;}
 void setDrivingScale(float v){drivingScale_=v;}
 void setFlightTurnScale(float value){flightTurnScale_=value;}
 void setSensitivity(float steering,float camera){steeringSensitivity_=steering;cameraSensitivity_=camera;}
 bool drive(const Atlas&,Vector2&,bool,float,int,int day=1);
 float navigationBearing() const {return 180.f-(flying_?aircraft_.yaw():boatKind_>=0?boat_.heading:(driver_>=0?fleet_[driver_].motion.heading:follow_.heading))*57.2957795f;}
 float navigationSpeed() const {return flying_?float(aircraft_.telemetry.groundSpeed):boatKind_>=0?boat_.speed:(driver_>=0?fleet_[driver_].motion.speed:0.f);}
 const eleeveon::engine::FlightNavigation& flightNavigation()const{return flightNav_;}
 int autoReturnPhase() const{return int(autoReturn_.phase);}
 eleeveon::engine::SpeedReading speedometerReading()const{
  using namespace eleeveon::engine;
  if(flying_){if(aircraft_.grounded)return {SpeedReference::Surface,aircraft_.telemetry.groundSpeed,200.,false};return {SpeedReference::Air,aircraft_.telemetry.airspeed,500.,false};}
  if(boatKind_>=0)return {SpeedReference::Water,boat_.speed,20.,boat_.speed<-.05f};
  if(driver_>=0&&driver_<int(fleet_.size())){const auto& v=fleet_[driver_].motion;return {SpeedReference::Road,v.speed,std::max(80.,double(v.spec.maxForward)*3.6),v.speed<-.05f};}
  if(ferryPassenger_)return {SpeedReference::Ferry,resortFerryPose(float(GetTime())).stopped?0.:double(vesselSpecs[2].speed),10.,false};
  return {};
 }
 bool flying() const{return flying_;}
 bool remoteFlight()const{return civil_.remote&&flying_;}
 bool remoteParked()const{return civil_.remote&&civil_.parked;}
 eleeveon::engine::planet::Geo civilGeo()const{return civil_.location;}
 double civilHeading()const{return eleeveon::engine::planet::pi-aircraft_.yaw();}
 int civilMinutes(){return civil_.minutes();}
 void boardCivil(const Atlas&,Vector2&,double x,double z,double heading);
 bool boardRegional(eleeveon::engine::planet::Geo player,bool debug);
 bool stepRegional(const Atlas&,Vector2&,float dt,double epoch,eleeveon::engine::planet::Geo& exit);
 eleeveon::engine::CivilRunwayTrack::Path civilRunwayPath(const eleeveon::engine::planet::chart::Waypoint&)const;
 void drawCivilArrival(const eleeveon::engine::planet::chart::Waypoint&,int y)const;
 void drawRegional(double epoch)const;
 void drawParkedRegional(eleeveon::engine::planet::Geo observer,double epoch)const;
 void drawRegionalMini(Rectangle bounds,float rotation,float coverage)const;
 static void drawRegionalMiniAt(Rectangle bounds,float rotation,float coverage,eleeveon::engine::planet::Geo here,double heading,bool ground);
 static void drawRegionalGroundTrack(Rectangle bounds,const eleeveon::engine::planet::chart::Waypoint&,float rotation,float coverage,eleeveon::engine::planet::Geo here);
 void drawCivilMiniTrack(Rectangle bounds,const eleeveon::engine::planet::chart::Waypoint&,float rotation,float coverage)const;
 bool driving() const{return flying_||driver_>=0||boatKind_>=0||ferryPassenger_;}
 bool active() const{return enabled_;}
 void input(float dt,bool mapWheel=false);
 void resetForDisembarkation(){resetPhysics();enabled_=true;mode_=1;autoFollow_=true;freeOffset_={};zoom_=1;pitch_=.35f;}
 void resetPhysics(){civil_.reset();civilLandscape_.clear();autoReturn_={};flightAssist_.active=false;flying_=false;aircraftParked_=false;throttle_=0;initialized_=false;boarding_={};driver_=-1;boatKind_=-1;ferryPassenger_=false;talking_=-1;follow_.reset();runBlend_=crouchBlend_=0;airPose_={};cameraFraction_=1;}
 float ground(const Atlas&,Vector2,bool,float cinematic=-1.f) const;
 bool quickBoat(Vector2&,int);
 bool quickVehicle(const Atlas&,Vector2&,int);
 bool recoverToRoad(const Atlas&,Vector2&,float maxDistance=1e30f);
 bool onDryTunnel(const Atlas&,Vector2)const;
 bool allowsMove(const Atlas&,Vector2,Vector2) const;
 void updatePhysics(const Atlas&,Vector2,bool,float);
 Vec2 movement(Vec2 v) const;
 const char* label() const;
 void draw(const World&,const Atlas&,const Environment&,Vector2,bool,float cinematic=-1.f, const eleeveon::engine::space::Flight* launch=nullptr, float launchYaw=0.f, float launchPitch=.35f, float launchZoom=1.05f, int launchCamera=0,bool trackBooster=false) const;
 bool savePopulation() const;
 bool loadPopulation();
 void unload();
};
}
