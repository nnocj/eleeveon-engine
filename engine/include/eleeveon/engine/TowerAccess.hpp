#pragma once
#include "Aerospace.hpp"
namespace eleeveon::engine::space {
// A captive crew vehicle never moves when passengers use its separate access lift.
struct TowerAccess {
 enum Phase {Idle,Ready,Crossing,Descending,Leaving,Ground,Entering,Ascending,Returning};
 Phase phase=Idle; planet::Vec hatch{},lift{},exit{}; double elapsed=0.;
 static bool secured(const Flight& f){return f.vehicle==reusableStarship&&f.crewCaptured&&f.landed&&f.returning&&!f.failed&&!f.orbit&&f.crewArms>=.95&&f.airSpeed()<.1&&recoverySiteContact(f.planet,f.p,f.time,RecoveryMode::TowerCapture);}
 template<class Walkable> bool prepare(const Flight& f,Walkable walkable){
  if(phase!=Idle||!secured(f))return false;
  const auto q=surfaceFlightPosition(f.planet,f.p,f.time);
  // The access deck meets the +Z side of the hull, separate from the catching arms.
  hatch={q.x,q.y+3.,q.z+1.65};lift={crewCaptureTower.x,hatch.y,crewCaptureTower.z+8.};
  exit={lift.x,recoveryGround(lift.x,crewCaptureTower.z+13.),crewCaptureTower.z+13.};
  if(!recoveryLand(lift.x,lift.z)||!recoveryLand(exit.x,exit.z)||!walkable(lift.x,lift.z)||!walkable(exit.x,exit.z))return false;
  phase=Ready;elapsed=0;return true;
 }
 bool moving()const{return phase==Crossing||phase==Descending||phase==Leaving||phase==Entering||phase==Ascending||phase==Returning;}
 bool beginExit(){if(phase!=Ready)return false;phase=Crossing;elapsed=0;return true;}
 bool beginBoard(){if(phase!=Ground)return false;phase=Entering;elapsed=0;return true;}
 double floor()const{return recoveryGround(lift.x,lift.z)+.1;}
 double duration()const{switch(phase){case Crossing:case Returning:return norm(lift-hatch)/1.4;case Descending:case Ascending:return std::max(.1,(lift.y-floor())/2.);case Leaving:case Entering:return std::max(.1,std::hypot(exit.x-lift.x,exit.z-lift.z)/1.4);default:return 1.;}}
 double progress()const{return std::clamp(elapsed/duration(),0.,1.);}
 static planet::Vec mix(planet::Vec a,planet::Vec b,double t){return a+(b-a)*t;}
 double liftHeight()const{if(phase==Descending)return lift.y+(floor()-lift.y)*progress();if(phase==Ascending)return floor()+(lift.y-floor())*progress();return phase==Leaving||phase==Ground||phase==Entering?floor():lift.y;}
 planet::Vec passenger()const{auto bottom=planet::Vec{lift.x,floor(),lift.z};switch(phase){case Crossing:return mix(hatch,lift,progress());case Returning:return mix(lift,hatch,progress());case Descending:case Ascending:return {lift.x,liftHeight(),lift.z};case Leaving:return mix(bottom,exit,progress());case Entering:return mix(exit,bottom,progress());case Ground:return exit;default:return hatch;}}
 void update(double dt){if(!moving()||!std::isfinite(dt)||dt<=0)return;elapsed+=std::min(dt,.25);if(elapsed+1e-9<duration())return;switch(phase){case Crossing:phase=Descending;break;case Descending:phase=Leaving;break;case Leaving:phase=Ground;break;case Entering:phase=Ascending;break;case Ascending:phase=Returning;break;case Returning:phase=Ready;break;default:break;}elapsed=0;}
 const char* status()const{switch(phase){case Ready:return "Access platform ready - E or Exit spacecraft";case Crossing:return "Crossing crew access bridge";case Descending:return "Crew lift descending to Zevotu";case Leaving:return "Walking to ground exit";case Ground:return "Crew safely on ground";case Entering:return "Entering crew lift";case Ascending:return "Crew lift ascending";case Returning:return "Crossing bridge to spacecraft";default:return "Awaiting tower access clearance";}}
};
}
