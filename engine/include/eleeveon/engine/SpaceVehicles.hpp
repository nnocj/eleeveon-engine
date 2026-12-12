#pragma once
#include <array>
#include "eleeveon/physics/ForceLaws.hpp"
#include <cmath>
namespace eleeveon::engine::space {
enum class RecoveryMode { CapsuleOcean, CapsuleLand, RunwayGlide, RunwayPowered, VerticalPad, TowerCapture };
struct RecoveryProfile { RecoveryMode crew, booster; double dragArea, liftToDrag, touchdownLimit; };
inline constexpr std::array<RecoveryProfile,9> recoveryProfiles{{
{RecoveryMode::CapsuleOcean,RecoveryMode::VerticalPad,12,0,8},
{RecoveryMode::RunwayGlide,RecoveryMode::VerticalPad,45,4.5,100},
{RecoveryMode::CapsuleLand,RecoveryMode::VerticalPad,18,0,8},
{RecoveryMode::VerticalPad,RecoveryMode::TowerCapture,25,0,3},
{RecoveryMode::VerticalPad,RecoveryMode::TowerCapture,35,0,3},
{RecoveryMode::CapsuleOcean,RecoveryMode::TowerCapture,22,0,8},
{RecoveryMode::CapsuleLand,RecoveryMode::VerticalPad,28,0,8},
{RecoveryMode::RunwayPowered,RecoveryMode::VerticalPad,38,6,85},
{RecoveryMode::TowerCapture,RecoveryMode::TowerCapture,25,0,2}}};
inline constexpr const char* recoveryName(RecoveryMode m){switch(m){case RecoveryMode::CapsuleOcean:return "Ocean capsule";case RecoveryMode::CapsuleLand:return "Land capsule";case RecoveryMode::RunwayGlide:return "Unpowered aerospace runway";case RecoveryMode::RunwayPowered:return "Powered aerospace runway";case RecoveryMode::VerticalPad:return "Vertical landing pad";case RecoveryMode::TowerCapture:return "Mechanical recovery tower";}return "Unknown";}
struct VehicleSpec { const char* name; const char* mission; double scale,payload,flowScale; bool recovery; };
inline constexpr std::array<VehicleSpec,9> vehicles{{
{"Orbital capsule","Orbit and parachute recovery",1,600,1,true},
{"Space shuttle","Orbital payload transport",1.8,6000,2.1,false},
{"Lunar lander carrier","Lunar mission planning",1.3,2200,1.5,false},
{"Interplanetary carrier","Planetary transfer planning",2.4,4000,2.7,false},
{"Heavy-lift rocket","Heavy payload launch",4,18000,5,false},
{"Deep-space explorer carrier","Deep-space mission planning",2.8,3000,3.1,false},
{"Cargo spacecraft carrier","Orbital cargo transport",2,10000,2.5,false},
{"Spaceplane carrier","Runway departure and orbital payload transport",1.6,5000,1.9,false},
{"Reusable Starship","Dual tower recovery and orbital transport",2.4,4000,2.7,false}}};
inline constexpr int reusableStarship=8;
inline bool validVehicle(int i){return i>=0&&i<int(vehicles.size());}
inline double burnFuel(double mass,double dv,double exhaust){return ::eleeveon::physics::propellantForDeltaV(mass,dv,exhaust);}
}
