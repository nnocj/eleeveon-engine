#pragma once
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
namespace eleeveon::engine {
enum class SpeedReference { Road, Water, Ferry, Air, Surface, Orbit, Transfer, Destination, Docking };
struct SpeedReading {
 SpeedReference reference=SpeedReference::Road;
 double metresPerSecond=0;
 double nominalMaximum=0; // in displayed units, not a speed limiter
 bool reverse=false;
 bool valid=true;
};
inline bool spaceSpeedUnits(SpeedReference r){return r==SpeedReference::Orbit||r==SpeedReference::Transfer;}
inline const char* speedUnit(SpeedReference r){return spaceSpeedUnits(r)?"km/s":r==SpeedReference::Docking?"m/s":r==SpeedReference::Water||r==SpeedReference::Ferry?"kn":"km/h";}
inline const char* speedReferenceName(SpeedReference r){switch(r){case SpeedReference::Road:return "ROAD SPEED";case SpeedReference::Water:return "WATER SPEED";case SpeedReference::Ferry:return "FERRY SPEED";case SpeedReference::Air:return "TRUE AIRSPEED";case SpeedReference::Surface:return "SURFACE SPEED";case SpeedReference::Orbit:return "ORBITAL SPEED";case SpeedReference::Transfer:return "TRANSFER SPEED";case SpeedReference::Destination:return "BODY-RELATIVE SPEED";case SpeedReference::Docking:return "STATION RELATIVE";}return "SPEED";}
inline double speedValue(SpeedReading s){const double n=s.valid&&std::isfinite(s.metresPerSecond)?std::abs(s.metresPerSecond):0.;return n*(spaceSpeedUnits(s.reference)?.001:s.reference==SpeedReference::Docking?1.:s.reference==SpeedReference::Water||s.reference==SpeedReference::Ferry?3600./1852.:3.6);}
inline double speedDialMaximum(SpeedReading s){const double base=std::isfinite(s.nominalMaximum)?std::max(1.,s.nominalMaximum):1.;const double wanted=std::max(base,speedValue(s));const double scale=std::pow(10.,std::floor(std::log10(wanted)));for(double step:{1.,2.,2.5,4.,5.,8.,10.})if(wanted<=step*scale)return step*scale;return wanted;}
struct SpeedometerLayout {
 float x=.59f,y=.51f; bool visible=true,enabled=true;
 bool load(const std::string& path){std::ifstream f(path);std::string tag;float a,b;int shown,active=1;if(!(f>>tag>>a>>b>>shown)||(tag!="ZEVOTU_SPEEDOMETER_1"&&tag!="ZEVOTU_SPEEDOMETER_2")||!std::isfinite(a)||!std::isfinite(b)||a<0||a>1||b<0||b>1||(shown!=0&&shown!=1))return false;if(tag=="ZEVOTU_SPEEDOMETER_2"&&(!(f>>active)||(active!=0&&active!=1)))return false;x=a;y=b;visible=shown!=0;enabled=active!=0;return true;}
 bool save(const std::string& path)const{std::ofstream f(path);f<<"ZEVOTU_SPEEDOMETER_2 "<<x<<' '<<y<<' '<<int(visible)<<' '<<int(enabled)<<'\n';f.close();return bool(f);}
 void move(float px,float py,float availableX,float availableY){if(availableX>0&&std::isfinite(px))x=std::clamp(px/availableX,0.f,1.f);if(availableY>0&&std::isfinite(py))y=std::clamp(py/availableY,0.f,1.f);}
};
}
