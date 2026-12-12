#pragma once
#include "DestinationDescent.hpp"
#include "DestinationAscent.hpp"
namespace eleeveon::engine::space {
// Preflight uses the same integrator and bounded substeps as actual flight.
// No prediction changes the real spacecraft or tank contents.
inline bool planLunarLanding(DestinationDescent& out,const DestinationOrbit& orbit,const Flight& f){
 DestinationDescent start;if(!start.begin(orbit,f))return false;
 auto trial=start;
 for(int i=0;i<150000&&trial.active;++i)trial.step(.05,trial.automaticThrottle());
 if(!trial.landed||trial.fuel<std::max(100.,f.fuel*.02))return false;
 out=start;return true;
}
inline bool planLunarAscent(DestinationAscent& out,const Flight& f,const DestinationOrbit& parked){
 DestinationAscent start;if(!start.begin(parked.body,f,parked))return false;
 auto trial=start;auto orbit=parked;
 for(int i=0;i<200000&&trial.active();++i)trial.step(.05,orbit);
 if(trial.phase!=DestinationAscent::Complete||trial.fuel<100.)return false;
 out=start;return true;
}
// Explicit assisted-exploration depot. Separate supplies for the surface and
// orbit; finite per mission, no additions to a flying vehicle or during burns.
struct LunarMissionService {
 double surfaceStock=200000.,orbitalStock=200000.;
 double refuel(Flight& f,DestinationDescent& d,bool atLumera,bool orbitSafe){
  if(!atLumera||f.stage!=1||f.dry<=0||f.failed||d.active||d.failed)return 0;
  const double capacity=f.stageSpec(1).propellant;
  if(!d.landed&&!orbitSafe)return 0;
  double& stock=d.landed?surfaceStock:orbitalStock;
  double current=d.landed?d.fuel+d.ascentReserve+d.returnReserve:f.fuel;
  const double goal=d.landed?std::min(capacity,f.dry*(15000./3600.)):capacity;
  double amount=std::max(0.,std::min(stock,goal-current));
  if(amount<=0)return 0;
  stock-=amount;f.fuel=current+amount;
  if(d.landed){d.fuel=f.fuel;d.dry=f.dry;d.ascentReserve=d.returnReserve=0;}
  return amount;
 }
};
}
