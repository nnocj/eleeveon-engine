#pragma once
#include <cmath>
namespace eleeveon::engine {
// Local scene metres relative to airport reserve. Compact prototype runway.
inline constexpr float runwayX=3363.636, runwayZ=2600, runwayLength=1200, runwayWidth=36;
inline constexpr float runwayNorth=1600, runwaySouth=2800, runwayCenter=(runwayNorth+runwaySouth)/2, taxiX=runwayX-35, northExit=runwayNorth+20, southExit=runwaySouth-20, touchdownZ=runwayNorth+180;
struct AirportSurface {float x,z,width,length;};
inline constexpr AirportSurface airportSurfaces[]={
 {runwayX,runwayCenter,runwayWidth,runwayLength}, {taxiX,runwayCenter,14,runwayLength},
 {runwayX-17.5f,northExit,49,14}, {runwayX-17.5f,runwayZ,49,14},
 {runwayX-17.5f,southExit,49,14}, {runwayX-62,runwayZ,54,180},
 {runwayX-92,runwayZ,18,180}};
// Offshore aerospace runway: independent of the civilian airport.
inline constexpr float aerospaceRunwayX=5570, aerospaceRunwayNorth=328, aerospaceRunwaySouth=5328,
 aerospaceRunwayLength=5000, aerospaceRunwayWidth=100, aerospaceRunwayCenter=2828,
 aerospaceOverrun=300, aerospaceTaxiX=5635, aerospaceTouchdownZ=828, aerospaceRunwayElevation=3;
inline constexpr float aerospaceTerminalX=5530, aerospaceTerminalZ=2828, aerospaceStandX=5530, aerospaceStandZ=2900;
inline constexpr float aerospaceStagingX=5515, aerospaceStagingZ=3200;
inline constexpr AirportSurface aerospaceSurfaces[]={
 {aerospaceRunwayX,aerospaceRunwayCenter,100,5000},
 {aerospaceRunwayX,178,100,300},{aerospaceRunwayX,5478,100,300},
 {aerospaceTaxiX,aerospaceRunwayCenter,30,5000},
 {5602.5f,2828,95,30}, {5582.5f,2900,135,30}, {5530,2864,30,102}, {5518,2910,20,64}, {5515,3050,16,330}};
inline bool aerospacePavement(float x,float z){for(auto r:aerospaceSurfaces)if(std::abs(x-r.x)<=r.width/2&&std::abs(z-r.z)<=r.length/2)return true;return false;}
inline bool airportPavement(float x,float z){if(aerospacePavement(x,z))return true;for(auto r:airportSurfaces)if(std::abs(x-r.x)<=r.width/2&&std::abs(z-r.z)<=r.length/2)return true;return false;}

inline constexpr float canopyStart=-36, canopyEnd=36, canopyHalfWidth=1.5f;
inline bool canopyContains(float x,float z){return x>=canopyStart&&x<=canopyEnd&&std::abs(z)<=canopyHalfWidth;}
inline float canopyRise(float x){return 6.f*std::fmax(0.f,std::fmin(1.f,(36.f-std::abs(x))/24.f));}
inline float canopySurface(float x,float left,float center,float right){if(x<-12)return left+(center+6-left)*(x+36)/24; if(x>12)return right+(center+6-right)*(36-x)/24;return center+6;}
inline bool canopyRailBlocks(float ax,float az,float bx,float bz,float feet,float deck){return std::abs(ax)<35.5f&&std::abs(bx)<35.5f&&std::abs(az)<=1.2f&&std::abs(bz)>1.2f&&feet>=deck-.65f&&feet<deck+1.2f;}
inline float canopyDeck(float x,float z,float base){if(std::abs(z)>1.1f||x< -36||x>12)return base;return base+6.f*std::fmin(1.f,(x+36)/24.f);}
}
namespace eleeveon::engine {
struct AirportFlight {float x,z,altitude,heading;};
// Continuous closed circuit, altitude relative to runway reference.
inline AirportFlight airportFlight(float seconds){
 float t=std::fmod(seconds,120.f);if(t<0)t+=120;
 struct Node{float t,x,z,h;};
 constexpr Node n[]={{0,runwayX,runwayNorth+40,0},{12,runwayX,runwayZ+80,0},{20,runwayX,runwaySouth-40,65},{40,runwayX+500,runwayZ+600,150},{65,runwayX+500,runwayZ-700,150},{85,runwayX,runwayZ-700,85},{100,runwayX,runwayNorth+40,0},{120,runwayX,runwayNorth+40,0}};
 for(int i=1;i<8;++i)if(t<n[i].t){auto a=n[i-1],b=n[i];float u=(t-a.t)/(b.t-a.t);return {a.x+(b.x-a.x)*u,a.z+(b.z-a.z)*u,a.h+(b.h-a.h)*u,std::atan2(b.x-a.x,b.z-a.z)};}return {runwayX,runwayNorth+40,0,0};
}
}

namespace eleeveon::engine {
inline constexpr float playerStandX=runwayX-62, playerStandZ=runwayZ;
inline bool aircraftBoardingRange(float x,float z,float ax,float az){return std::hypot(x-ax,z-az)<=8.f;}
inline bool aircraftCanExit(bool grounded,double speed,bool engine,bool brake){return grounded&&speed<.5&&!engine&&brake;}
}

namespace eleeveon::engine {
struct SupportVehiclePose {float x,z,heading;};
// Low-speed patrol confined to the service apron, away from the runway.
inline SupportVehiclePose supportVehiclePose(float seconds,int index){
 float t=std::fmod(seconds+index*7.f,40.f); if(t<0)t+=40.f;
 float x=5514.f+index*4.f;
 if(t<4.f)return {x,2912.f,0.f};
 if(t<20.f)return {x,2912.f-(t-4.f)*1.5f,3.14159265f};
 if(t<24.f)return {x,2888.f,3.14159265f};
 return {x,2888.f+(t-24.f)*1.5f,0.f};
}
}
