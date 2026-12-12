#pragma once
#include "AirportOperations.hpp"
namespace eleeveon::engine {
inline constexpr int airportPassengerCount=12;
enum class PassengerPhase { Arrival, CheckIn, Waiting, Departure, Boarding, Onboard, Disembarking };
struct AirportPassenger {float x,z,heading; bool walking; PassengerPhase phase=PassengerPhase::Arrival; bool visible=true;};
// Three independent exterior service lanes, four staggered passengers per lane.
inline AirportPassenger airportPassenger(double seconds,int index){
 const int lane=index%3, rank=index/3;
 const float x=runwayX-126.f-float(lane)*2.4f;
 const float start=runwayZ-65.f, desk=runwayZ-5.f, wait=runwayZ+35.f;
 const int aircraft=rank%2;
 // Begin check-in 330 seconds before the assigned departure slot.
 double t=std::fmod(seconds-aircraft*450.0+330.0,900.0); if(t<0)t+=900;
 const double delay=(rank/2)*4.0+lane*2.0;
 t-=delay;
 if(t<0)return {x,start,0,false};
 if(t<45) return {x,start+float(t/45)*(desk-start),0,true};
 if(t<65) return {x,desk,0,false,PassengerPhase::CheckIn};
 if(t<95) return {x,desk+float((t-65)/30)*(wait-desk),0,true,PassengerPhase::Waiting};
 if(t<145) return {x,wait,0,false,PassengerPhase::Waiting};
 // Exterior route around the north end of the terminal, avoiding its solid shell.
 // Boarding at the shared gate is synchronized with the assigned aircraft slot.
 const float gateX=runwayX-78.f, gateZ=runwayZ-64.f;
 const float bypassZ=runwayZ-85.f-float(lane)*2.f;
 const float bypassX=x-1.1f;
 auto walk=[&](double a,double b,float ax,float az,float bx,float bz,PassengerPhase phase){
  float u=float((t-a)/(b-a)); return AirportPassenger{ax+(bx-ax)*u,az+(bz-az)*u,std::atan2(bx-ax,bz-az),true,phase};};
 if(t<150)return walk(145,150,x,wait,bypassX,wait,PassengerPhase::Boarding);
 if(t<245)return walk(150,245,bypassX,wait,bypassX,bypassZ,PassengerPhase::Boarding);
 if(t<295)return walk(245,295,bypassX,bypassZ,gateX,bypassZ,PassengerPhase::Boarding);
 const double gateArrival=315;
 // Shared exterior gate represents transfer to the assigned stand.
 if(t<gateArrival)return walk(295,gateArrival,gateX,bypassZ,gateX,gateZ,PassengerPhase::Boarding);
 if(t<676-delay)return {gateX,gateZ,0,false,PassengerPhase::Onboard,false};
 const double exitStart=676-delay;
 const double exitEnd=exitStart+25;
 if(t<exitEnd)return walk(exitStart,exitEnd,gateX,gateZ,gateX,bypassZ,PassengerPhase::Disembarking);
 if(t<exitEnd+50)return walk(exitEnd,exitEnd+50,gateX,bypassZ,bypassX,bypassZ,PassengerPhase::Disembarking);
 if(t<exitEnd+75)return walk(exitEnd+50,exitEnd+75,bypassX,bypassZ,bypassX,start,PassengerPhase::Departure);
 if(t<exitEnd+80)return walk(exitEnd+75,exitEnd+80,bypassX,start,x,start,PassengerPhase::Departure);
 return {x,start,0,false,PassengerPhase::Departure};
}
}
