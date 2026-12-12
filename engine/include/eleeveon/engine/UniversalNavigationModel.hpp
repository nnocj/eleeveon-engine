#pragma once
#include "TransferExecution.hpp"
namespace eleeveon::engine::space {
// Navigation display is explicitly schematic, while the trajectory itself is SI.
// A separate Earth-moon inset scale keeps the small satellite clear of its planet.
inline double bodyAngularRate(int body){return orbitalAngularRate(body);}
inline Vec circularPoint(double radius,double angle){return {radius*std::cos(angle),0,radius*std::sin(angle)};}
inline Vec stellarMapPoint(Vec p){double r=norm(p);return r>0?p*(18.*std::log1p(r/AU)/r):Vec{};}
inline Vec systemPlanetPosition(int body,double days){return stellarMapPoint(circularPoint(celestial[body].orbit,orbitalLongitude(body,days*86400.)));}
inline bool lunarTransfer(const Transfer& t,const TransferExecution& e){return (t.active||t.arrived)&&e.trajectory.centre==2;}
inline double lunarMapAngle(double days,const Transfer& t,const TransferExecution& e){
 if(!lunarTransfer(t,e))return orbitalLongitude(7,days*86400.);
 double elapsed=e.parking.valid&&!e.homeward?std::max(e.trajectory.elapsed,e.parking.epoch-e.trajectory.epoch):e.trajectory.elapsed;
 return std::remainder(e.trajectory.longitude+(e.homeward?0.:pi)+bodyAngularRate(7)*(elapsed-(e.homeward?0.:t.duration)),2*pi);
}
inline Vec systemMoonPosition(double days,const Transfer& t,const TransferExecution& e){return systemPlanetPosition(2,days)+circularPoint(2.8,lunarMapAngle(days,t,e));}
inline Vec moonMapPosition(double days,const Transfer& t,const TransferExecution& e){return circularPoint(24.,lunarMapAngle(days,t,e));}
inline Vec lunarMapCraft(const Flight& f,double days,const Transfer& t,const TransferExecution& e,double separation){
 Vec p=f.p;
 if(lunarTransfer(t,e)){
  if(e.parking.valid&&!e.homeward)p=circularPoint(celestial[7].orbit,lunarMapAngle(days,t,e))+e.parking.p;
  else if(e.departed)p=e.trajectory.position;
 }
 return p*(separation/celestial[7].orbit);
}
inline Vec systemCraftPosition(const Flight& f,double days,const Transfer& t,const TransferExecution& e){
 if(lunarTransfer(t,e))return systemPlanetPosition(2,days)+lunarMapCraft(f,days,t,e,2.8);
 if((t.active||t.arrived)&&e.trajectory.centre==-1){
  if(e.parking.valid&&!e.homeward)return systemPlanetPosition(t.destination,days);
  if(!e.departed)return systemPlanetPosition(e.homeward?e.origin:2,days);
  return stellarMapPoint(e.trajectory.position);
 }
 return systemPlanetPosition(2,days);
}
inline Vec mapPathPoint(const Transfer& t,const TransferExecution& e,double days,double progress,bool moonOverview){
 MissionTrajectory sample=e.trajectory;if(!sample.sample(t,t.duration*std::clamp(progress,0.,1.)))return {};
 if(e.trajectory.centre==2)return sample.position*((moonOverview?24.:2.8)/celestial[7].orbit)+(moonOverview?Vec{}:systemPlanetPosition(2,days));
 return stellarMapPoint(sample.position);
}
}
